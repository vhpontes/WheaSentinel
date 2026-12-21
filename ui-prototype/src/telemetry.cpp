// telemetry.cpp - ver telemetry.hpp. As leituras de PawnIO, ADL, NVML e disco seguem WheaSentinel.cpp.
#include "telemetry.hpp"

#include <windows.h>
#include <bcrypt.h>
#include <dxgi.h>
#include <intrin.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <psapi.h>
#include <winevt.h>
#include <winioctl.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <map>

#include "i18n.hpp"

namespace ws {
namespace {

std::string utf8(const std::wstring& w) {
  int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
  std::string s(n > 0 ? n - 1 : 0, '\0');
  if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr);
  return s;
}

template <typename F>
F proc(HMODULE m, const char* name) {
  return reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, name)));
}

// Somente DLLs do System32 (drivers de vídeo instalam as suas lá).
HMODULE loadSystem(const wchar_t* name) { return LoadLibraryExW(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); }

ULONGLONG ft64(const FILETIME& f) { return (static_cast<ULONGLONG>(f.dwHighDateTime) << 32) | f.dwLowDateTime; }

// ---- ADL -------------------------------------------------------------------
struct AdlAdapterInfo {
  int iSize, iAdapterIndex;
  char strUDID[256];
  int iBusNumber, iDeviceNumber, iFunctionNumber, iVendorID;
  char strAdapterName[256], strDisplayName[256];
  int iPresent, iExist;
  char strDriverPath[256], strDriverPathExt[256], strPNPString[256];
  int iOSDisplayIndex;
};
struct AdlTemperature { int iSize, iTemperature; };
using AdlMalloc = void*(__stdcall*)(int);
void* __stdcall adlAlloc(int n) { return std::malloc(n); }

// ---- PawnIO ----------------------------------------------------------------
using PawnOpen = HRESULT(STDAPICALLTYPE*)(PHANDLE);
using PawnLoad = HRESULT(STDAPICALLTYPE*)(HANDLE, const UCHAR*, SIZE_T);
using PawnExec = HRESULT(STDAPICALLTYPE*)(HANDLE, PCSTR, const ULONG64*, SIZE_T, PULONG64, SIZE_T, PSIZE_T);
using PawnClose = HRESULT(STDAPICALLTYPE*)(HANDLE);

struct Core {
  DWORD_PTR mask;
  int sensor;
  bool throttling = false;
  int episodes = 0;
  float mhz = 0, vid = 0;  // 0 = sem leitura
};

struct Gpu {
  std::wstring luid;  // "luid_0x00000000_0x0000abcd", como aparece nos contadores PDH
  std::string name;
  UINT vendor = 0;
  bool hasVram = false;
  int iLoad = -1, iVram = -1, iTemp = -1;
};

// "P-Core" / "E-Core" em CPUs Intel híbridas (CPUID 0x1A), "Core" nas demais.
const char* coreKind(DWORD_PTR mask) {
  const DWORD_PTR prev = SetThreadAffinityMask(GetCurrentThread(), mask);
  if (!prev) return "Core";
  int r[4] = {0};
  __cpuid(r, 0);
  unsigned type = 0;
  if (r[0] >= 0x1A) {
    __cpuidex(r, 0x1A, 0);
    type = static_cast<unsigned>(r[0]) >> 24;
  }
  SetThreadAffinityMask(GetCurrentThread(), prev);
  return type == 0x40 ? "P-Core" : type == 0x20 ? "E-Core" : "Core";
}

}  // namespace

struct HardwareState {
  // CPU
  ULONGLONG idle = 0, kernel = 0, user = 0, selfTime = 0, selfStamp = 0;
  HANDLE pawn = nullptr;
  PawnExec exec = nullptr;
  PawnClose close = nullptr;
  int tjMax = 100;
  int msrArgs = 1;  // formato aceito pelo modulo IntelMSR carregado (1, 2 ou 3)
  std::vector<Core> cores;
  bool throttling = false;
  int throttleEpisodes = -1;
  double energyUnit = 0;  // J por unidade do contador RAPL
  uint32_t lastEnergy = 0;
  ULONGLONG lastEnergyMs = 0;
  int (*nvmlPower)(void*, unsigned*) = nullptr;
  // GPU
  std::vector<Gpu> gpus;
  PDH_HQUERY query = nullptr;
  PDH_HCOUNTER engine = nullptr, vram = nullptr;
  int (*adlTemp)(int, int, AdlTemperature*) = nullptr;
  int (*adlDestroy)() = nullptr;
  int adlIndex = -1;
  int (*nvmlTemp)(void*, int, unsigned*) = nullptr;
  int (*nvmlShutdown)() = nullptr;
  void* nvmlDevice = nullptr;
  // Discos e eventos
  std::map<int, int> drives;  // PhysicalDriveN -> índice do sensor
  std::map<int, int> driveTemp;  // última leitura válida, repetida a cada amostra
  uint64_t lastRecord = 0;
  std::map<std::wstring, std::string> deviceNames;

  bool readMsr(ULONG msr, ULONG64& out) const {
    ULONG64 in[2] = {msr, 0}, buf[2] = {0, 0};
    SIZE_T n = 0;
    if (msrArgs == 2) {
      in[0] = 0;
      in[1] = msr;
    }
    if (!pawn || FAILED(exec(pawn, "ioctl_read_msr", in, msrArgs == 1 ? 1 : 2, buf, msrArgs == 3 ? 2 : 1, &n)) || n < 1)
      return false;
    out = buf[0];
    return true;
  }

  // Temperaturas por MSR (somente Intel nesta versão). Exige execução como administrador.
  bool initPawnIo() {
    int r[4] = {0};
    __cpuid(r, 0);
    if (r[1] != 0x756E6547) return false;  // "Genu"ineIntel
    HMODULE dll = LoadLibraryW(L"C:\\Program Files\\PawnIO\\PawnIOLib.dll");
    if (!dll) return false;
    auto open = proc<PawnOpen>(dll, "pawnio_open");
    auto load = proc<PawnLoad>(dll, "pawnio_load");
    exec = proc<PawnExec>(dll, "pawnio_execute");
    close = proc<PawnClose>(dll, "pawnio_close");
    if (!open || !load || !exec || !close || FAILED(open(&pawn)) || !pawn) return false;

    wchar_t exe[MAX_PATH] = {0};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir(exe);
    dir.erase(dir.find_last_of(L'\\'));
    for (const std::wstring& path : {std::wstring(L"C:\\Program Files\\WheaSentinel\\IntelMSR.bin"), dir + L"\\IntelMSR.bin"}) {
      std::ifstream f(utf8(path), std::ios::binary);
      if (!f) continue;
      std::vector<char> blob((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
      if (!blob.empty() && SUCCEEDED(load(pawn, reinterpret_cast<const UCHAR*>(blob.data()), blob.size()))) {
        ULONG64 v = 0;
        msrArgs = 1;
        while (msrArgs <= 3 && !readMsr(0x19C, v)) ++msrArgs;
        if (msrArgs > 3) break;
        if (readMsr(0x1A2, v)) {
          const int tj = static_cast<int>((v >> 16) & 0xFF);
          if (tj > 50 && tj <= 130) tjMax = tj;
        }
        return true;
      }
    }
    close(pawn);
    pawn = nullptr;
    return false;
  }

  void initGpuTemp() {
    for (const Gpu& g : gpus) {
      if (g.vendor == 0x1002 && !adlTemp) {
        HMODULE dll = loadSystem(L"atiadlxx.dll");
        if (!dll) continue;
        auto create = proc<int (*)(AdlMalloc, int)>(dll, "ADL_Main_Control_Create");
        auto count = proc<int (*)(int*)>(dll, "ADL_Adapter_NumberOfAdapters_Get");
        auto info = proc<int (*)(AdlAdapterInfo*, int)>(dll, "ADL_Adapter_AdapterInfo_Get");
        auto temp = proc<int (*)(int, int, AdlTemperature*)>(dll, "ADL_Overdrive5_Temperature_Get");
        adlDestroy = proc<int (*)()>(dll, "ADL_Main_Control_Destroy");
        int n = 0;
        if (!create || !count || !info || !temp || create(adlAlloc, 1) != 0 || count(&n) != 0 || n <= 0) continue;
        std::vector<AdlAdapterInfo> infos(n);
        if (info(infos.data(), static_cast<int>(sizeof(AdlAdapterInfo)) * n) != 0) continue;
        for (auto& a : infos) {
          AdlTemperature t = {sizeof(AdlTemperature), 0};
          if ((a.iVendorID == 1002 || a.iVendorID == 0x1002) && temp(a.iAdapterIndex, 0, &t) == 0 && t.iTemperature > 0) {
            adlTemp = temp;
            adlIndex = a.iAdapterIndex;
            break;
          }
        }
      } else if (g.vendor == 0x10DE && !nvmlTemp) {
        HMODULE dll = loadSystem(L"nvml.dll");
        if (!dll) continue;
        auto init = proc<int (*)()>(dll, "nvmlInit_v2");
        auto handle = proc<int (*)(unsigned, void**)>(dll, "nvmlDeviceGetHandleByIndex_v2");
        nvmlShutdown = proc<int (*)()>(dll, "nvmlShutdown");
        if (init && handle && init() == 0 && handle(0, &nvmlDevice) == 0)
          nvmlTemp = proc<int (*)(void*, int, unsigned*)>(dll, "nvmlDeviceGetTemperature");
        if (nvmlDevice) nvmlPower = proc<int (*)(void*, unsigned*)>(dll, "nvmlDeviceGetPowerUsage");
      }
    }
  }

  // Soma dos valores de um contador PDH curinga, agrupados por "luid" e pelo restante do nome depois de key.
  std::map<std::wstring, std::map<std::wstring, double>> counterByLuid(PDH_HCOUNTER c, const wchar_t* key) const {
    std::map<std::wstring, std::map<std::wstring, double>> out;
    DWORD size = 0, count = 0;
    if (!c || PdhGetFormattedCounterArrayW(c, PDH_FMT_DOUBLE, &size, &count, nullptr) != static_cast<PDH_STATUS>(PDH_MORE_DATA))
      return out;
    std::vector<BYTE> buf(size);
    auto items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buf.data());
    if (PdhGetFormattedCounterArrayW(c, PDH_FMT_DOUBLE, &size, &count, items) != ERROR_SUCCESS) return out;
    for (DWORD i = 0; i < count; ++i) {
      if (items[i].FmtValue.CStatus != ERROR_SUCCESS && items[i].FmtValue.CStatus != PDH_CSTATUS_NEW_DATA) continue;
      std::wstring name(items[i].szName);
      for (auto& ch : name) ch = static_cast<wchar_t>(towlower(ch));
      const size_t l = name.find(L"luid_"), p = name.find(L"_phys_");
      if (l == std::wstring::npos || p == std::wstring::npos) continue;
      const size_t k = name.find(key);
      out[name.substr(l, p - l)][k == std::wstring::npos ? L"" : name.substr(k)] += items[i].FmtValue.doubleValue;
    }
    return out;
  }
};

Telemetry::Telemetry(bool simulate) : hw_(new HardwareState), simSensors_(simulate) {
  if (simulate) {
    initSimulatedSensors();
    startSimulatedEvents();
    tick();
    return;
  }
  // CPU
  int r[4] = {0};
  char brand[49] = {0};
  __cpuid(r, 0x80000000);
  if (static_cast<unsigned>(r[0]) >= 0x80000004) {
    for (int i = 0; i < 3; ++i) __cpuid(reinterpret_cast<int*>(brand + 16 * i), 0x80000002 + i);
  }
  std::string cpu(brand);
  cpu.erase(0, cpu.find_first_not_of(' '));
  if (cpu.empty()) cpu = "CPU";
  iCpuPkgTemp = addSensor("Package", cpu, Group::Cpu, "°C", true, 0);
  iCpuLoad = addSensor("Load", cpu, Group::Cpu, "%", false, 0);
  cpuTempAvailable = hw_->initPawnIo();
  if (cpuTempAvailable) {
    hw_->throttleEpisodes = 0;
    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
    std::vector<BYTE> buf(len);
    auto first = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buf.data());
    if (len && GetLogicalProcessorInformationEx(RelationProcessorCore, first, &len)) {
      int idx = 0;
      for (BYTE* p = buf.data(); p < buf.data() + len;) {
        auto info = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(p);
        const KAFFINITY m = info->Processor.GroupMask[0].Mask;
        const DWORD_PTR one = m & (~m + 1);
        if (one) {
          const std::string label = std::string(coreKind(one)) + " " + std::to_string(idx++);
          hw_->cores.push_back({one, addSensor(label, cpu, Group::Cpu, "°C", true, 0)});
        }
        p += info->Size;
      }
    }
    ULONG64 v = 0;  // potência (RAPL), clock e VID (IA32_PERF_STATUS): só o que o módulo deixa ler
    if (hw_->readMsr(0x606, v)) {
      hw_->energyUnit = 1.0 / static_cast<double>(1ULL << ((v >> 8) & 0x1F));
      if (hw_->readMsr(0x611, v)) iCpuPower = addSensor("Package power", cpu, Group::Cpu, "W", false, 0);
    }
    if (hw_->readMsr(0x198, v)) {
      if ((v >> 8) & 0xFF) iCpuClock = addSensor("Avg clock", cpu, Group::Cpu, "MHz", false, 0);
      if ((v >> 32) & 0xFFFF) iCpuVid = addSensor("VID", cpu, Group::Cpu, "V", false, 3);
    }
  }

  // GPUs (DXGI), carga e memória pelos contadores do Windows
  IDXGIFactory* factory = nullptr;
  if (SUCCEEDED(CreateDXGIFactory(__uuidof(IDXGIFactory), reinterpret_cast<void**>(&factory)))) {
    IDXGIAdapter* a = nullptr;
    for (UINT i = 0; factory->EnumAdapters(i, &a) != DXGI_ERROR_NOT_FOUND; ++i) {
      DXGI_ADAPTER_DESC d;
      if (SUCCEEDED(a->GetDesc(&d)) && d.VendorId != 0x1414) {  // ignora o adaptador básico da Microsoft
        wchar_t luid[64];
        swprintf(luid, 64, L"luid_0x%08lx_0x%08lx", static_cast<unsigned long>(d.AdapterLuid.HighPart),
                 static_cast<unsigned long>(d.AdapterLuid.LowPart));
        Gpu g;
        g.luid = luid;
        g.name = utf8(d.Description);
        g.vendor = d.VendorId;
        g.hasVram = d.DedicatedVideoMemory >= 256ull * 1024 * 1024;
        hw_->gpus.push_back(g);
      }
      a->Release();
    }
    factory->Release();
  }
  // Placa dedicada (AMD/NVIDIA) primeiro
  std::stable_partition(hw_->gpus.begin(), hw_->gpus.end(), [](const Gpu& g) { return g.vendor != 0x8086; });
  hw_->initGpuTemp();
  for (auto& g : hw_->gpus) {
    if ((g.vendor == 0x1002 && hw_->adlTemp) || (g.vendor == 0x10DE && hw_->nvmlTemp))
      g.iTemp = addSensor("Temperature", g.name, Group::Gpu, "°C", true, 0);
    g.iLoad = addSensor("Load", g.name, Group::Gpu, "%", false, 0);
    if (g.vendor == 0x10DE && hw_->nvmlPower) iGpuPower = addSensor("Power", g.name, Group::Gpu, "W", false, 0);
    if (g.hasVram) g.iVram = addSensor("VRAM", g.name, Group::Gpu, "GB", false, 2);
  }
  if (PdhOpenQueryW(nullptr, 0, &hw_->query) == ERROR_SUCCESS) {
    PdhAddEnglishCounterW(hw_->query, L"\\GPU Engine(*)\\Utilization Percentage", 0, &hw_->engine);
    PdhAddEnglishCounterW(hw_->query, L"\\GPU Adapter Memory(*)\\Dedicated Usage", 0, &hw_->vram);
    PdhCollectQueryData(hw_->query);
  }

  pollDrives();

  MEMORYSTATUSEX mem = {};
  mem.dwLength = sizeof(mem);
  GlobalMemoryStatusEx(&mem);
  totalRamGB = static_cast<float>(mem.ullTotalPhys / (1024.0 * 1024.0 * 1024.0));
  iRamUsed = addSensor("In use", "RAM", Group::Ram, "GB", false, 1);
  addSensor("Usage", "RAM", Group::Ram, "%", false, 0);

  // Índices de GPU usados nos cartões e no OSD (sensor vazio quando não há leitura)
  iGpuTemp = !hw_->gpus.empty() && hw_->gpus[0].iTemp >= 0 ? hw_->gpus[0].iTemp : addSensor("", "", Group::Gpu, "°C", true, 0);
  iGpuLoad = !hw_->gpus.empty() ? hw_->gpus[0].iLoad : addSensor("", "", Group::Gpu, "%", false, 0);

  if (!readEvents(true)) startSimulatedEvents();
  loadSettings();
  loadHistory();
  tick();
}

void Telemetry::startSimulatedEvents() {
  simEvents_ = true;
  events.clear();
  for (int64_t ago : {900, 4800, 14000, 40000, 83000}) addSimulatedEvent(ago);
  std::sort(events.begin(), events.end(), [](const WheaEvent& a, const WheaEvent& b) { return a.epoch > b.epoch; });
}

Telemetry::~Telemetry() {
  saveHistory();
  if (hw_->pawn) hw_->close(hw_->pawn);
  if (hw_->adlDestroy) hw_->adlDestroy();
  if (hw_->nvmlShutdown) hw_->nvmlShutdown();
  if (hw_->query) PdhCloseQuery(hw_->query);
}

int Telemetry::addSensor(const std::string& name, const std::string& device, Group g, const char* unit, bool temp, int dec) {
  Sensor s;
  s.name = name;
  s.device = device;
  s.group = g;
  s.unit = unit;
  s.isTemp = temp;
  s.decimals = dec;
  sensors.push_back(std::move(s));
  return static_cast<int>(sensors.size()) - 1;
}

void Telemetry::push(int i, double v) {
  Sensor& s = sensors[i];
  const float x = static_cast<float>(v);
  const int64_t now = static_cast<int64_t>(std::time(nullptr)) / kBucketSec;
  s.cur = x;
  s.live = true;
  if (s.hist.empty() || now > s.bucket) {
    const int64_t gap = s.hist.empty() ? 0 : std::min<int64_t>(now - s.bucket - 1, kHistN);
    for (auto* h : {&s.hist, &s.lo, &s.hi}) {
      h->insert(h->end(), static_cast<size_t>(gap), NAN);
      h->push_back(x);
      if (h->size() > kHistN) h->erase(h->begin(), h->end() - kHistN);
    }
    s.bucket = now;
    s.samples = 1;
  } else {  // mesmo bucket (ou relógio atrasado): acumula
    ++s.samples;
    s.hist.back() += (x - s.hist.back()) / s.samples;
    s.lo.back() = std::min(s.lo.back(), x);
    s.hi.back() = std::max(s.hi.back(), x);
  }
  double sum = 0;
  size_t n = 0;
  s.mn = s.mx = x;
  for (size_t k = 0; k < s.hist.size(); ++k) {
    if (std::isnan(s.hist[k])) continue;
    sum += s.hist[k];
    ++n;
    s.mn = std::min(s.mn, s.lo[k]);
    s.mx = std::max(s.mx, s.hi[k]);
  }
  s.avg = n ? static_cast<float>(sum / n) : x;
}

void Telemetry::pollDrives() {
  for (int idx = 0; idx < 8; ++idx) {
    hw_->driveTemp.erase(idx);  // disco que parar de responder não fica com valor velho
    wchar_t path[40];
    swprintf(path, 40, L"\\\\.\\PhysicalDrive%d", idx);
    // acesso 0: a consulta de propriedades não exige administrador
    HANDLE h = CreateFileW(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) continue;
    DWORD query[3] = {52, 0, 0};  // StorageDeviceTemperatureProperty
    BYTE out[1024] = {0};
    DWORD n = 0;
    // STORAGE_TEMPERATURE_DATA_DESCRIPTOR: InfoCount no offset 12, primeira temperatura no offset 26
    if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, query, sizeof query, out, sizeof out, &n, nullptr) && n >= 28 &&
        *reinterpret_cast<WORD*>(out + 12) > 0) {
      const SHORT t = *reinterpret_cast<SHORT*>(out + 26);
      if (t > 0 && t < 120) {
        if (!hw_->drives.count(idx)) {
          std::string model = "Disk " + std::to_string(idx);
          DWORD dq[3] = {0, 0, 0};  // StorageDeviceProperty
          BYTE desc[1024] = {0};
          DWORD got = 0;
          if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, dq, sizeof dq, desc, sizeof desc - 1, &got, nullptr) && got >= 20) {
            const DWORD off = *reinterpret_cast<DWORD*>(desc + 16);  // ProductIdOffset
            if (off > 0 && off < got) model = reinterpret_cast<char*>(desc + off);
            while (!model.empty() && model.back() == ' ') model.pop_back();
          }
          hw_->drives[idx] = addSensor("Temperature", model, Group::Nvme, "°C", true, 0);
          nvmeTempIdx.push_back(hw_->drives[idx]);
        }
        hw_->driveTemp[idx] = t;
      }
    }
    CloseHandle(h);
  }
}

void Telemetry::tick() {
  ++tickCount_;
  lastUpdateEpoch = static_cast<int64_t>(std::time(nullptr));
  if (simSensors_) {
    tickSimulatedSensors();
    return;
  }

  FILETIME i, k, u;
  if (GetSystemTimes(&i, &k, &u)) {
    const ULONGLONG total = (ft64(k) - hw_->kernel) + (ft64(u) - hw_->user);
    if (hw_->kernel && total) push(iCpuLoad, std::clamp((total - (ft64(i) - hw_->idle)) * 100.0 / total, 0.0, 100.0));
    hw_->idle = ft64(i);
    hw_->kernel = ft64(k);
    hw_->user = ft64(u);
  }

  if (hw_->pawn) {
    double hottest = 0;
    bool throttle = false;
    double mhz = 0, vid = 0;
    int nMhz = 0, nVid = 0;
    for (Core& c : hw_->cores) {
      const DWORD_PTR prev = SetThreadAffinityMask(GetCurrentThread(), c.mask);
      if (!prev) continue;
      ULONG64 v = 0;
      c.mhz = c.vid = 0;
      if (hw_->readMsr(0x198, v)) {
        c.mhz = static_cast<float>(((v >> 8) & 0xFF) * 100);  // razão x BCLK de 100 MHz
        c.vid = static_cast<float>(((v >> 32) & 0xFFFF) / 8192.0);
        if (c.mhz > 0) { mhz += c.mhz; ++nMhz; }
        if (c.vid > 0) { vid += c.vid; ++nVid; }
      }
      if (hw_->readMsr(0x19C, v)) {
        throttle = throttle || (v & 0x5);
        const bool hot = (v & 0x5) != 0;
        if (hot && !c.throttling) ++c.episodes;
        c.throttling = hot;
        const double t = hw_->tjMax - static_cast<int>((v >> 16) & 0x7F);
        if ((v & (1ULL << 31)) && t > 0 && t < 130) {
          push(c.sensor, t);
          hottest = std::max(hottest, t);
        }
      }
      SetThreadAffinityMask(GetCurrentThread(), prev);
    }
    ULONG64 v = 0;
    double pkg = hottest;
    if (hw_->readMsr(0x1B1, v) && (v & (1ULL << 31))) {
      throttle = throttle || (v & 0x5);
      const double t = hw_->tjMax - static_cast<int>((v >> 16) & 0x7F);
      if (t > 0 && t < 130) pkg = t;
    }
    if (pkg > 0) push(iCpuPkgTemp, pkg);
    if (iCpuClock >= 0 && nMhz) push(iCpuClock, mhz / nMhz);
    if (iCpuVid >= 0 && nVid) push(iCpuVid, vid / nVid);
    ULONG64 e = 0;
    if (iCpuPower >= 0 && hw_->readMsr(0x611, e)) {
      const uint32_t now = static_cast<uint32_t>(e);  // contador de 32 bits que dá a volta
      const ULONGLONG ms = GetTickCount64();
      if (hw_->lastEnergyMs && ms > hw_->lastEnergyMs)
        push(iCpuPower, static_cast<uint32_t>(now - hw_->lastEnergy) * hw_->energyUnit * 1000.0 / (ms - hw_->lastEnergyMs));
      hw_->lastEnergy = now;
      hw_->lastEnergyMs = ms;
    }
    if (throttle && !hw_->throttling) ++hw_->throttleEpisodes;
    hw_->throttling = throttle;
  }

  if (hw_->query && PdhCollectQueryData(hw_->query) == ERROR_SUCCESS) {
    auto engines = hw_->counterByLuid(hw_->engine, L"_eng_");  // soma os processos de cada motor
    auto memory = hw_->counterByLuid(hw_->vram, L"_eng_");
    for (const Gpu& g : hw_->gpus) {
      if (tickCount_ > 1) {  // como o Gerenciador de Tarefas: o motor mais ocupado
        double load = 0;
        for (auto& e : engines[g.luid]) load = std::max(load, e.second);
        push(g.iLoad, std::min(load, 100.0));
      }
      if (g.iVram >= 0 && memory.count(g.luid)) push(g.iVram, memory[g.luid][L""] / (1024.0 * 1024.0 * 1024.0));
    }
  }
  for (const Gpu& g : hw_->gpus) {
    if (g.iTemp < 0) continue;
    if (g.vendor == 0x1002 && hw_->adlTemp) {
      AdlTemperature t = {sizeof(AdlTemperature), 0};
      if (hw_->adlTemp(hw_->adlIndex, 0, &t) == 0 && t.iTemperature > 0) push(g.iTemp, t.iTemperature / 1000.0);
    } else if (g.vendor == 0x10DE && hw_->nvmlTemp) {
      unsigned t = 0;
      if (hw_->nvmlTemp(hw_->nvmlDevice, 0, &t) == 0 && t > 0) push(g.iTemp, t);
    }
  }

  unsigned mw = 0;
  if (iGpuPower >= 0 && hw_->nvmlPower(hw_->nvmlDevice, &mw) == 0) push(iGpuPower, mw / 1000.0);

  if (tickCount_ % 5 == 0) pollDrives();  // consulta a cada 5 s, amostra a cada tick como os demais
  for (const auto& d : hw_->driveTemp) push(hw_->drives[d.first], d.second);

  MEMORYSTATUSEX mem = {};
  mem.dwLength = sizeof(mem);
  if (GlobalMemoryStatusEx(&mem)) {
    push(iRamUsed, (mem.ullTotalPhys - mem.ullAvailPhys) / (1024.0 * 1024.0 * 1024.0));
    push(iRamUsed + 1, mem.dwMemoryLoad);
  }

  // Consumo do próprio processo
  FILETIME created, exited, sk, su, now;
  if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &sk, &su)) {
    GetSystemTimeAsFileTime(&now);
    const ULONGLONG used = ft64(sk) + ft64(su), stamp = ft64(now);
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    if (hw_->selfStamp && stamp > hw_->selfStamp)
      selfCpuPct = static_cast<float>((used - hw_->selfTime) * 100.0 / (stamp - hw_->selfStamp) / si.dwNumberOfProcessors);
    hw_->selfTime = used;
    hw_->selfStamp = stamp;
  }
  PROCESS_MEMORY_COUNTERS pmc = {};
  if (K32GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof pmc))
    selfRamMB = static_cast<float>(pmc.WorkingSetSize / (1024.0 * 1024.0));

  if (tickCount_ % 5 == 0 && !simEvents_) readEvents(false);
  writeCsv();
  if (tickCount_ % 60 == 0) saveHistory();
}

// ---- Log do Windows --------------------------------------------------------
namespace {

// Valor de <Data Name='x'>v</Data> no XML do evento.
std::wstring data(const std::wstring& xml, const wchar_t* name) {
  for (const wchar_t* q : {L"'", L"\""}) {
    const std::wstring open = std::wstring(L"<Data Name=") + q + name + q + L">";
    const size_t a = xml.find(open);
    if (a == std::wstring::npos) continue;
    const size_t b = xml.find(L"</Data>", a + open.size());
    if (b != std::wstring::npos) return xml.substr(a + open.size(), b - a - open.size());
  }
  return L"";
}

std::wstring between(const std::wstring& xml, const std::wstring& a, wchar_t end) {
  const size_t p = xml.find(a);
  if (p == std::wstring::npos) return L"";
  const size_t q = xml.find(end, p + a.size());
  return q == std::wstring::npos ? L"" : xml.substr(p + a.size(), q - p - a.size());
}

unsigned long number(const std::wstring& s) { return std::wcstoul(s.c_str(), nullptr, 0); }

// Mesma regra do WheaSentinel clássico: VEN_1002&DEV_AAE0 (áudio HDMI da Radeon) e o que estiver
// em C:\tmp\whea_ignore.txt (um "VEN_xxxx&DEV_xxxx" por linha; '#' comenta).
bool isIgnored(const std::string& vendorDevice) {
  std::string tag = vendorDevice;
  std::replace(tag.begin(), tag.end(), ' ', '&');
  if (tag == "VEN_1002&DEV_AAE0") return true;
  std::ifstream f("C:\\tmp\\whea_ignore.txt");
  std::string line;
  while (std::getline(f, line)) {
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
    if (line.empty() || line[0] == '#') continue;
    for (char& ch : line) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    if (line == tag) return true;
  }
  return false;
}

std::string decodeAer(unsigned long correctable, unsigned long uncorrectable) {
  std::string r;
  auto add = [&](unsigned long mask, int bit, const char* name) {
    if (mask & (1UL << bit)) r += (r.empty() ? "" : ", ") + std::string(name);
  };
  add(correctable, 0, "Receiver Error");
  add(correctable, 6, "Bad TLP");
  add(correctable, 7, "Bad DLLP");
  add(correctable, 8, "Replay Rollover");
  add(correctable, 12, "Replay Timer Timeout");
  add(correctable, 13, "Advisory Non-Fatal");
  add(uncorrectable, 4, "Data Link Protocol Error");
  add(uncorrectable, 5, "Surprise Down");
  add(uncorrectable, 14, "Completion Timeout");
  add(uncorrectable, 18, "Malformed TLP");
  char hex[64];
  std::snprintf(hex, sizeof hex, "correctable 0x%lx, uncorrectable 0x%lx", correctable, uncorrectable);
  return r.empty() ? std::string(hex) : r + " (" + hex + ")";
}

std::string sha256(const std::wstring& text) {
  const std::string in = utf8(text);
  BCRYPT_ALG_HANDLE alg = nullptr;
  UCHAR out[32] = {0};
  std::string hex;
  if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return hex;
  BCRYPT_HASH_HANDLE h = nullptr;
  if (BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) == 0) {
    if (BCryptHashData(h, reinterpret_cast<PUCHAR>(const_cast<char*>(in.data())), static_cast<ULONG>(in.size()), 0) == 0 &&
        BCryptFinishHash(h, out, sizeof out, 0) == 0) {
      for (UCHAR c : out) {
        char b[3];
        std::snprintf(b, sizeof b, "%02x", c);
        hex += b;
      }
    }
    BCryptDestroyHash(h);
  }
  BCryptCloseAlgorithmProvider(alg, 0);
  return hex;
}

// Nome amigável do dispositivo PCI a partir de "PCI\VEN_x&DEV_y&SUBSYS_z&REV_w".
std::string pciName(const std::wstring& deviceName) {
  std::wstring found;
  HKEY dev;
  const std::wstring key = L"SYSTEM\\CurrentControlSet\\Enum\\" + deviceName;
  if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, KEY_READ, &dev) == ERROR_SUCCESS) {
    wchar_t inst[256];
    DWORD len = 256;
    if (RegEnumKeyExW(dev, 0, inst, &len, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
      wchar_t buf[512] = {0};
      for (const wchar_t* value : {L"FriendlyName", L"DeviceDesc"}) {
        DWORD size = sizeof buf - sizeof(wchar_t);
        if (RegGetValueW(dev, inst, value, RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS && buf[0]) {
          found = buf;
          const size_t semi = found.find_last_of(L';');
          if (semi != std::wstring::npos) found.erase(0, semi + 1);
          break;
        }
      }
    }
    RegCloseKey(dev);
  }
  return utf8(found.empty() ? deviceName : found);
}

}  // namespace

bool Telemetry::readEvents(bool initial) {
  const wchar_t* xpath = L"*[System[Provider[@Name='Microsoft-Windows-WHEA-Logger'] and "
                         L"(EventID=17 or EventID=18 or EventID=19 or EventID=20 or EventID=46 or EventID=47)]]";
  EVT_HANDLE q = EvtQuery(nullptr, L"System", xpath, EvtQueryChannelPath | EvtQueryReverseDirection);
  if (!q) return false;
  std::vector<WheaEvent> fresh;
  EVT_HANDLE h = nullptr;
  DWORD got = 0;
  bool done = false;
  while (!done && fresh.size() < 2000 && EvtNext(q, 1, &h, 500, 0, &got)) {
    DWORD used = 0, props = 0;
    EvtRender(nullptr, h, EvtRenderEventXml, 0, nullptr, &used, &props);
    std::vector<wchar_t> buf(used / sizeof(wchar_t) + 1, 0);
    if (EvtRender(nullptr, h, EvtRenderEventXml, used, buf.data(), &used, &props)) {
      const std::wstring xml(buf.data());
      WheaEvent e;
      e.uid = _wcstoui64(between(xml, L"<EventRecordID>", L'<').c_str(), nullptr, 10);
      if (e.uid <= hw_->lastRecord) {
        done = true;
      } else {
        e.id = static_cast<int>(number(between(xml, L"<EventID>", L'<')));
        e.sev = severityForId(e.id);
        e.kind = e.id == 17 ? EventKind::PcieWhea17
                 : e.sev == Severity::Critical ? EventKind::MachineCheck : EventKind::Corrected;

        std::wstring t = between(xml, L"SystemTime='", L'\'');
        if (t.empty()) t = between(xml, L"SystemTime=\"", L'"');
        std::tm utc = {};
        if (std::swscanf(t.c_str(), L"%d-%d-%dT%d:%d:%d", &utc.tm_year, &utc.tm_mon, &utc.tm_mday, &utc.tm_hour,
                         &utc.tm_min, &utc.tm_sec) == 6) {
          utc.tm_year -= 1900;
          utc.tm_mon -= 1;
          e.epoch = _mkgmtime(&utc);
        }
        const std::time_t when = static_cast<std::time_t>(e.epoch);
        std::tm local = {};
        localtime_s(&local, &when);
        char stamp[24];
        std::strftime(stamp, sizeof stamp, "%m-%d %H:%M:%S", &local);
        e.timestamp = stamp;

        std::wstring name = data(xml, L"PrimaryDeviceName");
        const size_t amp = name.find(L"&amp;");
        if (amp != std::wstring::npos) {
          for (size_t p; (p = name.find(L"&amp;")) != std::wstring::npos;) name.replace(p, 5, L"&");
        }
        if (!name.empty()) {
          if (!hw_->deviceNames.count(name)) hw_->deviceNames[name] = pciName(name);
          e.device = hw_->deviceNames[name];
          wchar_t ids[40], bdf[32];
          swprintf(ids, 40, L"VEN_%04lX DEV_%04lX", number(data(xml, L"VendorID")), number(data(xml, L"DeviceID")));
          swprintf(bdf, 32, L"%04lx:%02lx:%02lx.%lx", number(data(xml, L"Segment")), number(data(xml, L"Bus")),
                   number(data(xml, L"Device")), number(data(xml, L"Function")));
          e.vendorDevice = utf8(ids);
          e.bdf = utf8(bdf);
          e.detail = decodeAer(number(data(xml, L"CorrectableErrorStatus")), number(data(xml, L"UncorrectableErrorStatus")));
        } else {
          const std::wstring apic = data(xml, L"ApicId");
          e.device = apic.empty() ? "Hardware" : "CPU (APIC " + utf8(apic) + ")";
          e.vendorDevice = "-";
          e.bdf = "-";
        }
        e.ignored = e.id == 17 && isIgnored(e.vendorDevice);
        if (e.ignored) e.sev = Severity::Info;
        e.hash = sha256(xml);
        fresh.push_back(std::move(e));
      }
    }
    EvtClose(h);
  }
  EvtClose(q);
  if (fresh.empty()) return true;
  hw_->lastRecord = fresh.front().uid;
  events.insert(events.begin(), fresh.begin(), fresh.end());
  if (!initial) {
    const size_t alerts = std::count_if(fresh.begin(), fresh.end(), [](const WheaEvent& e) { return !e.ignored; });
    if (alerts) {
      newEventFlag_ = true;
      dispatchWebhook(alerts, false);
    }
  }
  return true;
}

void Telemetry::thresholdsFor(const Sensor& s, float& warn, float& crit) const {
  warn = crit = 0;
  if (s.isTemp) {
    switch (s.group) {
      case Group::Cpu:  warn = settings.cpuWarn;  crit = settings.cpuCrit;  break;
      case Group::Gpu:  warn = settings.gpuWarn;  crit = settings.gpuCrit;  break;
      case Group::Nvme: warn = settings.nvmeWarn; crit = settings.nvmeCrit; break;
      default: warn = 70; crit = 85; break;
    }
  } else if (s.group == Group::Ram && std::string(s.unit) == "%") {
    warn = 85;
    crit = 95;
  } else if (std::string(s.unit) == "%") {
    warn = 90;
    crit = 98;
  }
}

int Telemetry::countWhea17() const {
  const int64_t since = static_cast<int64_t>(std::time(nullptr)) - 86400;
  return static_cast<int>(std::count_if(events.begin(), events.end(),
                                        [&](const WheaEvent& e) { return e.id == 17 && !e.ignored && e.epoch >= since; }));
}

int Telemetry::countThrottle() const { return simSensors_ ? 0 : hw_->throttleEpisodes; }

StatusSummary Telemetry::summary() const {
  StatusSummary r;
  const int64_t now = static_cast<int64_t>(std::time(nullptr));
  int64_t last = 0;
  for (const auto& e : events) {
    if (e.ignored) continue;
    if (e.epoch > last) {
      last = e.epoch;
      r.lastErrorAgoSec = std::max<int64_t>(0, now - e.epoch);
      r.lastErrorSev = e.sev;
    }
    if (e.epoch < now - 86400) continue;
    ++(e.sev == Severity::Critical ? r.fatal24h : r.corrected24h);
  }
  bool warm = false, hot = false;
  for (const auto& s : sensors) {
    if (!s.isTemp || !s.valid()) continue;
    float w, c;
    thresholdsFor(s, w, c);
    warm = warm || (w > 0 && s.cur >= w);
    hot = hot || (c > 0 && s.cur >= c);
  }
  const bool throttling = !simSensors_ && hw_->throttling;
  r.health = r.fatal24h > 0 || hot                  ? Health::Critical
             : r.corrected24h > 0 || warm || throttling ? Health::Attention
                                                        : Health::Healthy;
  return r;
}

int Telemetry::coreCount() const { return simSensors_ ? 0 : static_cast<int>(hw_->cores.size()); }

std::string Telemetry::coreName(int i) const {
  const std::string& n = sensors[hw_->cores[i].sensor].name;  // "P-Core 0"
  return n.substr(0, 1) + n.substr(n.find_last_of(' ') + 1);
}

CoreCellInfo Telemetry::coreCell(int i, CoreMetric m) const {
  CoreCellInfo r;
  if (i < 0 || i >= coreCount()) return r;
  const Core& core = hw_->cores[i];
  const Sensor& s = sensors[core.sensor];
  if (!s.valid()) return r;
  if (m == CoreMetric::Clock || m == CoreMetric::Volt) {
    r.value = m == CoreMetric::Clock ? core.mhz : core.vid;
    r.state = r.value > 0 ? Cell::Ok : Cell::NA;
  } else if (m == CoreMetric::Temp) {
    r.value = s.cur;
    r.state = s.cur >= settings.cpuCrit ? Cell::Fail : s.cur >= settings.cpuWarn ? Cell::Warn : Cell::Ok;
  } else {
    r.value = static_cast<float>(core.episodes);
    r.state = core.throttling ? Cell::Fail : core.episodes > 0 ? Cell::Warn : Cell::Ok;
  }
  return r;
}

void Telemetry::errorsPerHour(float out[24]) const {
  std::fill(out, out + 24, 0.0f);
  const int64_t now = static_cast<int64_t>(std::time(nullptr));
  for (const auto& e : events) {
    const int64_t ago = now - e.epoch;
    if (!e.ignored && e.sev != Severity::Critical && ago >= 0 && ago < 86400) out[23 - ago / 3600] += 1.0f;
  }
}

float Telemetry::nextUpdateInSec() const {
  if (!monitoring) return -1.0f;
  return static_cast<float>(std::max(0.0, std::max(500, settings.pollingMs) / 1000.0 - acc_));
}

void Telemetry::update(double dt) {
  pollWebhook();
  if (!monitoring) return;
  acc_ += dt;
  const double step = std::max(500, settings.pollingMs) / 1000.0;
  if (acc_ >= step) {
    acc_ = std::fmod(acc_, step);
    tick();
  }
}

}  // namespace ws
