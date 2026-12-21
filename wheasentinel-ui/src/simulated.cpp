// simulated.cpp - Modo simulado (reserva): usado com --simulado ou, só para os eventos,
// quando o log do Windows não pode ser lido. A UI e as exportações marcam DADOS SIMULADOS.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include "telemetry.hpp"

namespace ws {
namespace {

struct Gen {
  const char* name;
  const char* device;
  Group group;
  const char* unit;
  bool temp;
  int dec;
  float base, amp;
};

const char* const kCpu = "CPU simulada";
const char* const kGpu = "GPU simulada";

// A ordem importa: os índices dos cartões apontam para estas posições.
const Gen kGen[] = {
    {"Package", kCpu, Group::Cpu, "°C", true, 0, 62, 8},           {"Load", kCpu, Group::Cpu, "%", false, 0, 34, 18},
    {"Core 0", kCpu, Group::Cpu, "°C", true, 0, 56, 7},            {"Core 1", kCpu, Group::Cpu, "°C", true, 0, 58, 8},
    {"Temperature", kGpu, Group::Gpu, "°C", true, 0, 58, 9},       {"Load", kGpu, Group::Gpu, "%", false, 0, 28, 24},
    {"VRAM", kGpu, Group::Gpu, "GB", false, 2, 5.6f, 2.0f},        {"Temperature", "Disco simulado", Group::Nvme, "°C", true, 0, 46, 7},
    {"In use", "RAM", Group::Ram, "GB", false, 1, 14.2f, 3.5f},    {"Usage", "RAM", Group::Ram, "%", false, 0, 44, 11},
};

float rnd() { return static_cast<float>(std::rand()) / RAND_MAX; }

}  // namespace

void Telemetry::initSimulatedSensors() {
  for (const Gen& g : kGen) addSensor(g.name, g.device, g.group, g.unit, g.temp, g.dec);
  iCpuPkgTemp = 0;
  iCpuLoad = 1;
  iGpuTemp = 4;
  iGpuLoad = 5;
  nvmeTempIdx = {7};
  iRamUsed = 8;
  totalRamGB = 32.0f;
  cpuTempAvailable = true;
}

void Telemetry::tickSimulatedSensors() {
  for (size_t i = 0; i < sizeof kGen / sizeof kGen[0]; ++i) {
    const Gen& g = kGen[i];
    const double v = g.base + g.amp * std::sin(tickCount_ * 0.07 + i) + g.amp * 0.2 * (rnd() - 0.5f);
    push(static_cast<int>(i), std::max(0.0, v));
  }
  selfCpuPct = 0.4f;
  selfRamMB = 41.0f;
  if (simEvents_ && rnd() < 0.02f) {
    addSimulatedEvent(0);
    newEventFlag_ = true;
  }
}

void Telemetry::addSimulatedEvent(int64_t secondsAgo) {
  struct Ev { int id; EventKind kind; const char* device; const char* bdf; const char* ven; };
  static const Ev kinds[] = {
      {17, EventKind::PcieWhea17, "Dispositivo PCIe simulado", "0000:01:00.0", "VEN_0000 DEV_0001"},
      {17, EventKind::PcieWhea17, "Porta PCIe simulada", "0000:00:01.0", "VEN_0000 DEV_0002"},
      {19, EventKind::Corrected, "CPU simulada", "-", "-"},
      {18, EventKind::MachineCheck, "CPU simulada", "-", "-"},
  };
  const Ev& k = kinds[std::rand() % 4];
  WheaEvent e;
  e.uid = ++simUid_;
  e.id = k.id;
  e.kind = k.kind;
  e.sev = severityForId(k.id);
  e.device = k.device;
  e.bdf = k.bdf;
  e.vendorDevice = k.ven;
  e.epoch = static_cast<int64_t>(std::time(nullptr)) - secondsAgo;
  const std::time_t t = static_cast<std::time_t>(e.epoch);
  std::tm local = {};
  localtime_s(&local, &t);
  char stamp[24];
  std::strftime(stamp, sizeof stamp, "%m-%d %H:%M:%S", &local);
  e.timestamp = stamp;
  e.hash = "-";  // não há registro real para calcular
  events.insert(events.begin(), e);
}

}  // namespace ws
