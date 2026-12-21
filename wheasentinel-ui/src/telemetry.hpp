// telemetry.hpp - Leitura real de hardware e do log do Windows, com um modo simulado de reserva.
// No modo real nada é inventado: um sensor sem leitura fica sem histórico e a UI não o mostra.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ws {

enum class Group { Cpu, Gpu, Nvme, Ram };
enum class Severity { Info = 0, Warning = 1, Critical = 2 };
enum class EventKind { PcieWhea17, MachineCheck, Corrected, Other };

constexpr int kHistN = 600;  // uma amostra por segundo: 10 minutos

// Pelo ID do WHEA-Logger: 18, 20 e 46 são fatais; 17, 19 e 47 são erros corrigidos.
inline Severity severityForId(int id) { return id == 18 || id == 20 || id == 46 ? Severity::Critical : Severity::Warning; }

// --- Painel de status ---
enum class Health { Healthy, Attention, Critical };
enum class Cell { Ok, Warn, Fail, NA };
// Só métricas com leitura real por núcleo: temperatura e bits de throttling do MSR.
enum class CoreMetric { Temp, Throttle };

struct CoreCellInfo {
  Cell state = Cell::NA;
  float value = 0;  // °C, ou episódios de throttling desde a abertura
};

struct StatusSummary {
  Health health = Health::Healthy;
  int corrected24h = 0;  // WHEA 17, 19 e 47
  int fatal24h = 0;      // WHEA 18, 20 e 46
  int64_t lastErrorAgoSec = -1;  // -1 = nenhum evento WHEA no log
  Severity lastErrorSev = Severity::Info;
};

struct Sensor {
  std::string name;
  std::string device;  // agrupa visualmente
  Group group = Group::Cpu;
  const char* unit = "";
  bool isTemp = false;
  int decimals = 0;
  float cur = 0, mn = 0, avg = 0, mx = 0;  // estatísticas da janela de hist
  std::vector<float> hist;                 // até kHistN pontos, o mais antigo primeiro
  bool valid() const { return !hist.empty(); }
};

struct WheaEvent {
  uint64_t uid = 0;  // EventRecordID do log System
  Severity sev = Severity::Info;
  EventKind kind = EventKind::Other;
  int64_t epoch = 0;
  std::string timestamp;     // "MM-dd HH:mm:ss" (hora local)
  int id = 0;                // ID do evento WHEA-Logger
  std::string device;
  std::string bdf;           // Segmento:Bus:Device.Function
  std::string vendorDevice;  // "VEN_1002 DEV_AAE0"
  std::string detail;        // bits AER decodificados
  std::string hash;          // SHA-256 do XML do evento
  bool webhookSent = false;
  bool syslogSent = false;
};

struct Settings {
  // Webhook, Syslog e CSV ainda não são implementados no protótipo: começam desligados.
  bool beep = true, trayBalloon = true, webhook = false, syslog = false;
  char webhookUrl[160] = "";
  char syslogHost[96] = "";
  int syslogPort = 514;
  float cpuWarn = 80, cpuCrit = 92, gpuWarn = 78, gpuCrit = 88, nvmeWarn = 65, nvmeCrit = 75;
  int pollingMs = 1000;
  bool csvRecording = false;
  bool minimizeToTray = true;
};

struct HardwareState;  // handles de PDH, PawnIO, ADL, NVML (telemetry.cpp)

class Telemetry {
 public:
  explicit Telemetry(bool simulate);
  ~Telemetry();

  void update(double dtSeconds);  // chamar uma vez por frame

  void thresholdsFor(const Sensor& s, float& warn, float& crit) const;  // 0/0 = sem limiar

  int countWhea17() const;    // ID 17 nas últimas 24 h
  int countThrottle() const;  // episódios desde a abertura; -1 = sem leitura

  StatusSummary summary() const;
  int coreCount() const;                // 0 = sem leitura por núcleo
  std::string coreName(int core) const;  // "P0", "E8"...
  CoreCellInfo coreCell(int core, CoreMetric m) const;
  // Eventos corrigidos por hora nas últimas 24 h (índice 23 = hora mais recente).
  void errorsPerHour(float out[24]) const;
  float nextUpdateInSec() const;  // < 0 = pausado
  int64_t lastUpdateEpoch = 0;

  bool takeNewEventFlag() { bool f = newEventFlag_; newEventFlag_ = false; return f; }

  std::vector<Sensor> sensors;
  std::vector<WheaEvent> events;  // mais recente primeiro
  Settings settings;
  bool monitoring = true;
  float totalRamGB = 0;
  float selfCpuPct = 0, selfRamMB = 0;
  int iCpuPkgTemp = 0, iCpuLoad = 0, iGpuTemp = 0, iGpuLoad = 0, iRamUsed = 0;
  std::vector<int> nvmeTempIdx;
  bool cpuTempAvailable = false;
  bool sensorsSimulated() const { return simSensors_; }
  bool eventsSimulated() const { return simEvents_; }

 private:
  int addSensor(const std::string& name, const std::string& device, Group g, const char* unit, bool temp, int dec);
  void push(int sensor, double value);
  void tick();
  void pollDrives();
  bool readEvents(bool initial);  // false = log ilegível
  void startSimulatedEvents();
  void initSimulatedSensors();
  void tickSimulatedSensors();
  void addSimulatedEvent(int64_t secondsAgo);

  std::unique_ptr<HardwareState> hw_;
  double acc_ = 0;
  int tickCount_ = 0;
  bool newEventFlag_ = false;
  bool simSensors_ = false, simEvents_ = false;
  uint64_t simUid_ = 0;
};

}  // namespace ws
