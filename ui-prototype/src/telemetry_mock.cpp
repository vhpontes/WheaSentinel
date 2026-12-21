#include "telemetry_mock.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>

namespace ws {

static uint64_t splitmix(uint64_t& x) {
  uint64_t z = (x += 0x9E3779B97F4A7C15ull);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  return z ^ (z >> 31);
}

float TelemetryMock::rnd() { return (splitmix(rng_) >> 40) / float(1ull << 24); }

std::string TelemetryMock::fakeSha256(uint64_t seed) {
  static const char* hex = "0123456789abcdef";
  std::string out;
  uint64_t s = seed * 0x2545F4914F6CDD1Dull + 7;
  for (int i = 0; i < 4; ++i) {
    uint64_t v = splitmix(s);
    for (int b = 60; b >= 0; b -= 4) out.push_back(hex[(v >> b) & 0xF]);
  }
  return out;
}

static std::string fmtTime(int64_t epoch) {
  std::time_t t = static_cast<std::time_t>(epoch);
  std::tm tmv{};
#ifdef _WIN32
  localtime_s(&tmv, &t);
#else
  localtime_r(&t, &tmv);
#endif
  char buf[32];
  std::strftime(buf, sizeof buf, "%m-%d %H:%M:%S", &tmv);
  return buf;
}

// Gerador sintético: duas senoides + picos periódicos + ruído.
float TelemetryMock::sample(const Sensor& s, double t) {
  const double w = 6.283185307 / (s.periodMin * 60.0);
  double v = s.base + s.amp * std::sin(t * w + s.phase) + s.amp * 0.35 * std::sin(t * w * 3.7 + s.phase * 2.0);
  const double sp = std::sin(t * w * 0.21 + s.phase * 3.0);
  if (s.spike > 0 && sp > 0.93) v += s.spike * (sp - 0.93) / 0.07;
  v += s.noise * (rnd() - 0.5) * 2.0;
  return static_cast<float>(std::clamp(v, 0.0, static_cast<double>(s.hardMax)));
}

TelemetryMock::TelemetryMock() {
  auto add = [&](const char* name, const char* dev, Group g, const char* unit, bool temp, int dec, float base,
                 float amp, float period, float phase, float noise, float spike, float hardMax = 1e9f) {
    Sensor s;
    s.name = name; s.device = dev; s.group = g; s.unit = unit; s.isTemp = temp; s.decimals = dec;
    s.base = base; s.amp = amp; s.periodMin = period; s.phase = phase; s.noise = noise; s.spike = spike;
    s.hardMax = hardMax;
    sensors.push_back(std::move(s));
    return static_cast<int>(sensors.size()) - 1;
  };
  const char* cpu = "AMD Ryzen 7 7800X3D";
  iCpuPkgTemp = add("Package", cpu, Group::Cpu, "°C", true, 0, 62, 8, 140, 0.3f, 1.2f, 14);
  iCpuLoad = add("Load", cpu, Group::Cpu, "%", false, 0, 34, 18, 95, 1.1f, 3.0f, 40, 100);
  iCpuPower = add("Package Power", cpu, Group::Cpu, "W", false, 0, 58, 22, 95, 1.1f, 2.0f, 35);
  iCpuClock = add("Avg Clock", cpu, Group::Cpu, "MHz", false, 0, 4650, 250, 80, 0.5f, 25.0f, 200);
  iVcore = add("Vcore", cpu, Group::Cpu, "V", false, 2, 1.18f, 0.06f, 70, 2.0f, 0.01f, 0.08f);
  for (int c = 0; c < 8; ++c) {
    std::string n = "Core " + std::to_string(c);
    iCoreTemp[c] = add(n.c_str(), cpu, Group::Cpu, "°C", true, 0, 56 + c * 0.8f, 7 + (c % 3), 110 + c * 9, c * 0.7f, 1.4f, 12);
  }
  const char* g0 = "NVIDIA GeForce RTX 4070";
  iGpuTemp = add("Core", g0, Group::Gpu, "°C", true, 0, 58, 9, 120, 0.9f, 1.0f, 15);
  add("Hot Spot", g0, Group::Gpu, "°C", true, 0, 68, 9, 120, 0.9f, 1.2f, 15);
  add("Load", g0, Group::Gpu, "%", false, 0, 28, 24, 100, 0.2f, 4.0f, 45, 100);
  add("VRAM", g0, Group::Gpu, "GB", false, 1, 5.6f, 2.0f, 130, 1.5f, 0.1f, 1.0f, 12);
  iGpuPower = add("Power", g0, Group::Gpu, "W", false, 0, 95, 40, 100, 0.2f, 4.0f, 50);
  add("Fan", g0, Group::Gpu, "RPM", false, 0, 1350, 400, 120, 0.9f, 20.0f, 300);
  const char* g1 = "AMD Radeon 780M (iGPU)";
  add("Core", g1, Group::Gpu, "°C", true, 0, 49, 5, 150, 2.2f, 0.8f, 8);
  add("Load", g1, Group::Gpu, "%", false, 0, 6, 5, 90, 0.4f, 1.0f, 12, 100);
  const char* n0 = "Samsung 990 PRO 1TB";
  nvmeTempIdx.push_back(add("Composite", n0, Group::Nvme, "°C", true, 0, 46, 7, 160, 0.4f, 0.8f, 12));
  const char* n1 = "WD Black SN850X 2TB";
  nvmeTempIdx.push_back(add("Composite", n1, Group::Nvme, "°C", true, 0, 53, 8, 150, 1.4f, 0.9f, 18));
  add("Controller", n1, Group::Nvme, "°C", true, 0, 57, 8, 150, 1.4f, 0.9f, 18);
  iRamUsed = add("In use", "DDR5-6000 2x16 GB", Group::Ram, "GB", false, 1, 14.2f, 3.5f, 180, 0.8f, 0.15f, 5, 32);
  add("Usage", "DDR5-6000 2x16 GB", Group::Ram, "%", false, 0, 44, 11, 180, 0.8f, 0.5f, 15, 100);
  add("DIMM", "DDR5-6000 2x16 GB", Group::Ram, "°C", true, 0, 41, 4, 200, 1.0f, 0.5f, 6);

  // Histórico de 24h pré-preenchido.
  for (auto& s : sensors) {
    s.hist.resize(kHistN);
    for (int k = 0; k < kHistN; ++k) s.hist[k] = sample(s, simTime_ - (kHistN - 1 - k) * 300.0);
    s.cur = s.hist.back();
  }
  // Eventos pré-existentes (últimas 24h).
  const int64_t offs[] = {83000, 61000, 40000, 22500, 14000, 9000, 4800, 2100, 900};
  for (int64_t o : offs) injectEvent(o, false);
  std::sort(events.begin(), events.end(), [](const WheaEvent& a, const WheaEvent& b) { return a.epoch > b.epoch; });
  tick();  // calcula estatísticas iniciais
}

void TelemetryMock::injectEvent(int64_t secondsAgo, bool live) {
  struct Dev { const char* name; const char* bdf; const char* ven; };
  static const Dev devs[] = {
      {"NVIDIA GeForce RTX 4070", "0000:01:00.0", "VEN_10DE DEV_2786"},
      {"Samsung 990 PRO NVMe", "0000:04:00.0", "VEN_144D DEV_A80C"},
      {"WD Black SN850X NVMe", "0000:05:00.0", "VEN_15B7 DEV_5030"},
      {"AMD PCIe Root Port", "0000:00:01.1", "VEN_1022 DEV_14DA"},
      {"AMD Ryzen 7 7800X3D", "—", "VEN_1022 DEV_14E0"},
  };
  WheaEvent e;
  e.uid = nextUid_++;
  const int r = static_cast<int>(rnd() * 100);
  const Dev* d;
  if (r < 45)      { e.kind = EventKind::PcieWhea17;   e.id = 17;   e.sev = Severity::Critical; d = &devs[(int)(rnd() * 3)]; }
  else if (r < 70) { e.kind = EventKind::Throttle;     e.id = 1001; e.sev = Severity::Warning;  d = &devs[(int)(rnd() * 2) == 0 ? 4 : 0]; }
  else if (r < 90) { e.kind = EventKind::Corrected;    e.id = 19;   e.sev = Severity::Info;     d = &devs[3]; }
  else             { e.kind = EventKind::MachineCheck; e.id = 18;   e.sev = Severity::Critical; d = &devs[4]; }
  e.epoch = static_cast<int64_t>(std::time(nullptr)) - secondsAgo;
  e.timestamp = fmtTime(e.epoch);
  e.device = d->name; e.bdf = d->bdf; e.vendorDevice = d->ven;
  if (d == &devs[4]) e.core = static_cast<int>(rnd() * kCores) % kCores;  // eventos da CPU apontam para um núcleo
  e.hash = fakeSha256(e.uid * 7919 + e.epoch);
  e.webhookSent = settings.webhook && e.sev != Severity::Info;
  e.syslogSent = settings.syslog;
  events.insert(events.begin(), e);
  if (live) newEventFlag_ = true;
}

void TelemetryMock::thresholdsFor(const Sensor& s, float& warn, float& crit) const {
  warn = crit = 0;
  if (s.isTemp) {
    switch (s.group) {
      case Group::Cpu:  warn = settings.cpuWarn;  crit = settings.cpuCrit;  break;
      case Group::Gpu:  warn = settings.gpuWarn;  crit = settings.gpuCrit;  break;
      case Group::Nvme: warn = settings.nvmeWarn; crit = settings.nvmeCrit; break;
      default: warn = 70; crit = 85; break;
    }
  } else if (std::string(s.unit) == "%") {
    warn = 90; crit = 98;
  }
}

int TelemetryMock::countWhea17() const {
  return static_cast<int>(std::count_if(events.begin(), events.end(), [](const WheaEvent& e) { return e.id == 17; }));
}
int TelemetryMock::countThrottle() const {
  return static_cast<int>(std::count_if(events.begin(), events.end(), [](const WheaEvent& e) { return e.kind == EventKind::Throttle; }));
}

// ---------------------------------------------------------------------------
// Painel de status (derivado dos sensores e eventos simulados)
// ---------------------------------------------------------------------------
static bool isWheaError(const WheaEvent& e) { return e.kind != EventKind::Throttle; }
static bool isFatal(const WheaEvent& e) { return e.kind == EventKind::MachineCheck; }

StatusSummary TelemetryMock::summary() const {
  StatusSummary r;
  const int64_t now = static_cast<int64_t>(std::time(nullptr));
  for (const auto& e : events) {
    if (!isWheaError(e)) continue;
    if (now - e.epoch <= 24 * 3600) (isFatal(e) ? r.fatal24h : r.corrected24h)++;
    const int64_t ago = std::max<int64_t>(0, now - e.epoch);
    if (r.lastErrorAgoSec < 0 || ago < r.lastErrorAgoSec) { r.lastErrorAgoSec = ago; r.lastErrorSev = e.sev; }
  }
  bool sensorWarn = false, sensorCrit = false;
  for (const auto& s : sensors) {
    float w, c;
    thresholdsFor(s, w, c);
    if (c > 0 && s.cur >= c) sensorCrit = true;
    else if (w > 0 && s.cur >= w) sensorWarn = true;
  }
  if (r.fatal24h > 0 || sensorCrit) r.health = Health::Critical;
  else if (r.corrected24h > 0 || sensorWarn || countThrottle() > 0) r.health = Health::Attention;
  return r;
}

CoreCellInfo TelemetryMock::coreCell(int core, CoreMetric m) const {
  CoreCellInfo c;
  const Sensor& t = sensors[iCoreTemp[core]];
  switch (m) {
    case CoreMetric::Temp: {
      float w, cr;
      thresholdsFor(t, w, cr);
      c.value = t.cur;
      c.state = t.cur >= cr ? Cell::Fail : t.cur >= w ? Cell::Warn : Cell::Ok;
      break;
    }
    case CoreMetric::Clock: {
      // Núcleo 5 "estaciona" periodicamente (sem leitura), o resto oscila em torno do clock médio.
      if (core == 5 && (static_cast<int>(simTime_ / 600.0) % 5) == 0) { c.state = Cell::NA; break; }
      c.value = sensors[iCpuClock].cur + 110.0f * std::sin(static_cast<float>(simTime_) * 0.011f + core * 1.3f);
      c.state = c.value < 4150.0f ? Cell::Warn : Cell::Ok;
      break;
    }
    case CoreMetric::Volt: {
      if (core == 6) { c.state = Cell::NA; break; }  // sensor de tensão por núcleo indisponível
      c.value = sensors[iVcore].cur + 0.012f * (core - 3.5f) + 0.008f * std::sin(static_cast<float>(simTime_) * 0.02f + core);
      c.state = c.value >= 1.34f ? Cell::Fail : c.value >= 1.27f ? Cell::Warn : Cell::Ok;
      break;
    }
    case CoreMetric::Whea: {
      int corrected = 0, fatal = 0;
      for (const auto& e : events)
        if (e.core == core && isWheaError(e)) (isFatal(e) ? fatal : corrected)++;
      c.value = static_cast<float>(corrected + fatal);
      c.state = fatal > 0 ? Cell::Fail : corrected > 0 ? Cell::Warn : Cell::Ok;
      break;
    }
    case CoreMetric::Throttle: {
      float w, cr;
      thresholdsFor(t, w, cr);
      int n = 0;
      for (const auto& e : events)
        if (e.core == core && e.kind == EventKind::Throttle) ++n;
      c.value = static_cast<float>(n);
      c.state = t.cur >= cr ? Cell::Fail : n > 0 ? Cell::Warn : Cell::Ok;
      break;
    }
    default: break;
  }
  return c;
}

void TelemetryMock::errorsPerHour(float out[24], bool correctedOnly) const {
  for (int i = 0; i < 24; ++i) out[i] = 0;
  const int64_t now = static_cast<int64_t>(std::time(nullptr));
  for (const auto& e : events) {
    if (!isWheaError(e) || (correctedOnly && isFatal(e))) continue;
    const int64_t ago = now - e.epoch;
    if (ago < 0 || ago >= 24 * 3600) continue;
    out[23 - static_cast<int>(ago / 3600)] += 1.0f;
  }
}

float TelemetryMock::nextUpdateInSec() const {
  if (!monitoring) return -1.0f;
  return static_cast<float>(std::max(0.0, settings.pollingMs / 1000.0 - acc_));
}

void TelemetryMock::tick() {
  lastUpdateEpoch = static_cast<int64_t>(std::time(nullptr));
  simTime_ += 20.0;  // cada amostra avança 20 s do relógio simulado (time-lapse)
  ++tickCount_;
  for (auto& s : sensors) {
    s.cur = sample(s, simTime_);
    if (tickCount_ % 15 == 0) {  // desloca a janela de 24h
      s.hist.erase(s.hist.begin());
      s.hist.push_back(s.cur);
    } else {
      s.hist.back() = s.cur;
    }
    s.mn = *std::min_element(s.hist.begin(), s.hist.end());
    s.mx = *std::max_element(s.hist.begin(), s.hist.end());
    double sum = 0;
    for (float v : s.hist) sum += v;
    s.avg = static_cast<float>(sum / s.hist.size());
  }
  selfCpuPct = std::clamp(0.4f + (rnd() - 0.5f) * 0.3f + (monitoring ? 0.2f : 0.0f), 0.1f, 2.0f);
  selfRamMB = 41.0f + std::sin(static_cast<float>(simTime_) * 0.01f) * 2.0f;
  if (rnd() < 0.02f) injectEvent(0, true);  // ~1 evento a cada ~50 amostras
}

void TelemetryMock::update(double dt) {
  if (!monitoring) return;
  acc_ += dt;
  const double step = settings.pollingMs / 1000.0;
  if (acc_ >= step) { acc_ = std::fmod(acc_, step); tick(); }
}

}  // namespace ws
