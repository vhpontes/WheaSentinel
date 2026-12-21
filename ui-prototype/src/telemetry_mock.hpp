// telemetry_mock.hpp - Estado da aplicação e gerador de dados simulados (mock).
// Nenhuma leitura real de sensores: tudo aqui é sintético e determinístico por semente.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace ws {

enum class Group { Cpu, Gpu, Nvme, Ram };
enum class Severity { Info = 0, Warning = 1, Critical = 2 };
enum class EventKind { PcieWhea17, MachineCheck, Throttle, Corrected };

constexpr int kHistN = 288;  // 24h em amostras de 5 min
constexpr int kCores = 8;

// --- Modelo do painel de status (apenas mock) ---
enum class Health { Healthy, Attention, Critical };
enum class Cell { Ok, Warn, Fail, NA };  // estado de uma célula da matriz por núcleo
enum class CoreMetric { Temp, Clock, Volt, Whea, Throttle, Count_ };

struct CoreCellInfo {
  Cell state = Cell::NA;
  float value = 0;  // °C, MHz, V ou contagem de eventos (ignorar se NA)
};

struct StatusSummary {
  Health health = Health::Healthy;
  int corrected24h = 0;  // WHEA corrigidos (ID 17 e 19) nas últimas 24h
  int fatal24h = 0;      // WHEA fatais (ID 18, MCE) nas últimas 24h
  int64_t lastErrorAgoSec = -1;  // -1 = nenhum erro WHEA no histórico
  Severity lastErrorSev = Severity::Info;
};

struct Sensor {
  std::string name;
  std::string device;  // agrupa visualmente (ex.: "NVIDIA GeForce RTX 4070")
  Group group = Group::Cpu;
  const char* unit = "";
  bool isTemp = false;
  int decimals = 0;
  // Parâmetros do gerador sintético
  float base = 0, amp = 0, periodMin = 60, phase = 0, noise = 0, spike = 0, hardMax = 1e9f;
  // Valores atuais e estatísticas de 24h
  float cur = 0, mn = 0, avg = 0, mx = 0;
  std::vector<float> hist;  // kHistN pontos, o mais antigo primeiro
};

struct WheaEvent {
  uint64_t uid = 0;
  Severity sev = Severity::Info;
  EventKind kind = EventKind::Corrected;
  int64_t epoch = 0;          // segundos Unix (para ordenação)
  std::string timestamp;      // "MM-dd HH:mm:ss"
  int id = 0;                 // ID do evento (17, 18, 19...) ou 1001 para throttling
  int core = -1;              // núcleo de CPU associado (-1 = não se aplica)
  std::string device;
  std::string bdf;            // Bus:Device.Function
  std::string vendorDevice;   // "VEN_10DE DEV_2786"
  std::string hash;           // SHA-256 simulado (64 hex)
  bool webhookSent = false;
  bool syslogSent = false;
};

struct Settings {
  bool beep = true, trayBalloon = true, webhook = true, syslog = false;
  char webhookUrl[160] = "https://hooks.example.local/wheasentinel";
  char syslogHost[96] = "192.168.0.10";
  int syslogPort = 514;
  float cpuWarn = 80, cpuCrit = 92, gpuWarn = 78, gpuCrit = 88, nvmeWarn = 65, nvmeCrit = 75;
  int pollingMs = 1000;
  bool csvRecording = true;
  bool minimizeToTray = true;
};

class TelemetryMock {
 public:
  TelemetryMock();

  // Avança a simulação. Chamar uma vez por frame.
  void update(double dtSeconds);

  // Limiares (atenção/crítico) para colorir um sensor. 0/0 = sem limiar.
  void thresholdsFor(const Sensor& s, float& warn, float& crit) const;

  int countWhea17() const;
  int countThrottle() const;

  // --- Painel de status ---
  StatusSummary summary() const;
  CoreCellInfo coreCell(int core, CoreMetric m) const;
  // Contagem por hora nas últimas 24h (índice 23 = hora mais recente). kind: 0 = corrigidos, 1 = todos os erros WHEA.
  void errorsPerHour(float out[24], bool correctedOnly) const;
  // Tempo (s) até a próxima amostragem; < 0 se pausado.
  float nextUpdateInSec() const;
  int64_t lastUpdateEpoch = 0;

  // Consome a flag de "novo evento" (usada pelo ícone da bandeja/bipe).
  bool takeNewEventFlag() { bool f = newEventFlag_; newEventFlag_ = false; return f; }

  std::vector<Sensor> sensors;
  std::vector<WheaEvent> events;  // mais recente primeiro
  Settings settings;
  bool monitoring = true;
  float totalRamGB = 32.0f;
  float selfCpuPct = 0.4f, selfRamMB = 41.0f;
  int iCpuPkgTemp = 0, iCpuLoad = 0, iGpuTemp = 0, iRamUsed = 0;
  int iCpuPower = 0, iGpuPower = 0, iCpuClock = 0, iVcore = 0;
  int iCoreTemp[kCores] = {};
  std::vector<int> nvmeTempIdx;

  // Utilitário compartilhado (UI/OSD): hash hexadecimal de 64 caracteres.
  static std::string fakeSha256(uint64_t seed);

 private:
  float sample(const Sensor& s, double t);
  void tick();
  void injectEvent(int64_t secondsAgo, bool live);

  double acc_ = 0, simTime_ = 2.0e5;
  int tickCount_ = 0;
  uint64_t rng_ = 0x9E3779B97F4A7C15ull, nextUid_ = 1;
  bool newEventFlag_ = false;
  float rnd();  // [0,1)
};

}  // namespace ws
