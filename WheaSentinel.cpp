#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <winevt.h>
#include <shellapi.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <cstring>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "wevtapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "advapi32.lib")

// ============================================================================
// PawnIO Kernel Driver - Official PawnIOLib.dll Dynamic Client (Intel MSR)
// ============================================================================
typedef HRESULT (STDAPICALLTYPE *PFN_pawnio_open)(PHANDLE handle);
typedef HRESULT (STDAPICALLTYPE *PFN_pawnio_load)(HANDLE handle, const UCHAR* blob, SIZE_T size);
typedef HRESULT (STDAPICALLTYPE *PFN_pawnio_execute)(HANDLE handle, PCSTR name, const ULONG64* in, SIZE_T in_size, PULONG64 out, SIZE_T out_size, PSIZE_T return_size);
typedef HRESULT (STDAPICALLTYPE *PFN_pawnio_close)(HANDLE handle);

HMODULE g_hPawnDll = NULL;
HANDLE g_hPawnIO = NULL;
PFN_pawnio_open g_pfnPawnOpen = NULL;
PFN_pawnio_load g_pfnPawnLoad = NULL;
PFN_pawnio_execute g_pfnPawnExec = NULL;
PFN_pawnio_close g_pfnPawnClose = NULL;
bool g_pawnIoReady = false;
int g_intelTjMax = 100;
SIZE_T g_msrArgCount = 1;

void LogPawnDiag(const wchar_t* step, HRESULT hr, ULONG64 extra = 0) {
    CreateDirectoryW(L"C:\\tmp", NULL);
    char buf[256];
    sprintf_s(buf, "[PAWNIO-DIAG] %ls | HR=0x%08lX | Extra=0x%llX\r\n", step, (unsigned long)hr, (unsigned long long)extra);
    std::ofstream f("C:\\tmp\\historico_erros.log", std::ios::app | std::ios::binary);
    if (f.is_open()) f << buf;
}

std::wstring GetExeDirectory() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(NULL, path, MAX_PATH);
    std::wstring full(path);
    size_t pos = full.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? full.substr(0, pos) : L".";
}

bool PawnIoReadMsr(ULONG msrIndex, ULONG64& outValue) {
    if (!g_hPawnIO || !g_pfnPawnExec) return false;
    ULONG64 outBuf[4] = { 0, 0, 0, 0 };
    SIZE_T retSize = 0;
    HRESULT hr = E_FAIL;
    if (g_msrArgCount == 1) {
        ULONG64 inA[1] = { msrIndex };
        hr = g_pfnPawnExec(g_hPawnIO, "ioctl_read_msr", inA, 1, outBuf, 1, &retSize);
    } else if (g_msrArgCount == 2) {
        ULONG64 inB[2] = { 0, msrIndex };
        hr = g_pfnPawnExec(g_hPawnIO, "ioctl_read_msr", inB, 2, outBuf, 1, &retSize);
    } else {
        ULONG64 inC[2] = { msrIndex, 0 };
        hr = g_pfnPawnExec(g_hPawnIO, "ioctl_read_msr", inC, 2, outBuf, 2, &retSize);
    }
    if (SUCCEEDED(hr) && retSize >= 1) {
        outValue = outBuf[0];
        return true;
    }
    return false;
}

bool InitPawnIoIntelMsr() {
    g_hPawnDll = LoadLibraryW(L"PawnIOLib.dll");
    if (!g_hPawnDll) {
        g_hPawnDll = LoadLibraryW(L"C:\\Program Files\\PawnIO\\PawnIOLib.dll");
    }
    if (!g_hPawnDll) {
        LogPawnDiag(L"LoadLibraryW failed", HRESULT_FROM_WIN32(GetLastError()));
        return false;
    }

    g_pfnPawnOpen  = (PFN_pawnio_open)GetProcAddress(g_hPawnDll, "pawnio_open");
    g_pfnPawnLoad  = (PFN_pawnio_load)GetProcAddress(g_hPawnDll, "pawnio_load");
    g_pfnPawnExec  = (PFN_pawnio_execute)GetProcAddress(g_hPawnDll, "pawnio_execute");
    g_pfnPawnClose = (PFN_pawnio_close)GetProcAddress(g_hPawnDll, "pawnio_close");

    if (!g_pfnPawnOpen || !g_pfnPawnLoad || !g_pfnPawnExec) {
        LogPawnDiag(L"GetProcAddress failed", E_FAIL);
        return false;
    }

    HRESULT hrOpen = g_pfnPawnOpen(&g_hPawnIO);
    if (FAILED(hrOpen) || !g_hPawnIO) {
        LogPawnDiag(L"pawnio_open failed", hrOpen);
        return false;
    }

    std::wstring binPath = GetExeDirectory() + L"\\IntelMSR.bin";
    std::ifstream file(binPath.c_str(), std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        LogPawnDiag(L"IntelMSR.bin not found", HRESULT_FROM_WIN32(GetLastError()));
        return false;
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<UCHAR> binData((size_t)size);
    file.read(reinterpret_cast<char*>(binData.data()), size);

    HRESULT hrLoad = g_pfnPawnLoad(g_hPawnIO, binData.data(), binData.size());
    if (FAILED(hrLoad)) {
        LogPawnDiag(L"pawnio_load failed", hrLoad, (ULONG64)size);
        return false;
    }

    ULONG64 outBuf[4] = { 0, 0, 0, 0 };
    SIZE_T retSize = 0;
    HRESULT hrExec = E_FAIL;

    // Combinação A: in={0x19C}, in_size=1, out_size=1
    ULONG64 inA[1] = { 0x19C };
    hrExec = g_pfnPawnExec(g_hPawnIO, "ioctl_read_msr", inA, 1, outBuf, 1, &retSize);
    if (SUCCEEDED(hrExec) && retSize >= 1) {
        g_msrArgCount = 1;
    } else {
        // Combinação B: in={0, 0x19C} (Core 0, MSR), in_size=2, out_size=1
        ULONG64 inB[2] = { 0, 0x19C };
        hrExec = g_pfnPawnExec(g_hPawnIO, "ioctl_read_msr", inB, 2, outBuf, 1, &retSize);
        if (SUCCEEDED(hrExec) && retSize >= 1) {
            g_msrArgCount = 2;
        } else {
            // Combinação C: in={0x19C, 0}, in_size=2, out_size=2
            ULONG64 inC[2] = { 0x19C, 0 };
            hrExec = g_pfnPawnExec(g_hPawnIO, "ioctl_read_msr", inC, 2, outBuf, 2, &retSize);
            if (SUCCEEDED(hrExec) && retSize >= 1) g_msrArgCount = 3;
        }
    }

    if (FAILED(hrExec) || retSize == 0) {
        LogPawnDiag(L"pawnio_execute failed (A/B/C)", hrExec, retSize);
        return false;
    }

    ULONG64 targetMsr = 0;
    if (PawnIoReadMsr(0x1A2, targetMsr)) {
        int tj = (int)((targetMsr >> 16) & 0xFF);
        if (tj > 50 && tj <= 130) g_intelTjMax = tj;
    }

    ULONG64 thermMsr = outBuf[0];
    if (thermMsr & (1ULL << 31)) {
        g_pawnIoReady = true;
        LogPawnDiag(L"PawnIO MSR OK", S_OK, thermMsr);
        return true;
    }

    LogPawnDiag(L"Bit 31 invalid in 0x19C", S_FALSE, thermMsr);
    return false;
}

bool ReadIntelCpuTempPawnIo(double& outTemp) {
    if (!g_pawnIoReady) return false;
    ULONG64 thermMsr = 0;
    if (PawnIoReadMsr(0x19C, thermMsr)) {
        if (thermMsr & (1ULL << 31)) {
            int delta = (int)((thermMsr >> 16) & 0x7F);
            double tempC = (double)(g_intelTjMax - delta);
            if (tempC > 0.0 && tempC < 130.0) {
                outTemp = tempC;
                return true;
            }
        }
    }
    return false;
}

void ShutdownPawnIo() {
    if (g_hPawnIO && g_pfnPawnClose) {
        g_pfnPawnClose(g_hPawnIO);
        g_hPawnIO = NULL;
    }
    if (g_hPawnDll) {
        FreeLibrary(g_hPawnDll);
        g_hPawnDll = NULL;
    }
    g_pawnIoReady = false;
}

// ============================================================================
// AMD Display Library (ADL) - Minimal Native Bindings
// ============================================================================
#define ADL_OK 0
#define ADL_MAX_PATH 256

typedef void* (__stdcall *ADL_MAIN_MALLOC_CALLBACK)(int);

struct AdapterInfo {
    int iSize;
    int iAdapterIndex;
    char strUDID[ADL_MAX_PATH];
    int iBusNumber;
    int iDeviceNumber;
    int iFunctionNumber;
    int iVendorID;
    char strAdapterName[ADL_MAX_PATH];
    char strDisplayName[ADL_MAX_PATH];
    int iPresent;
    int iExist;
    char strDriverPath[ADL_MAX_PATH];
    char strDriverPathExt[ADL_MAX_PATH];
    char strPNPString[ADL_MAX_PATH];
    int iOSDisplayIndex;
};

struct ADLTemperature {
    int iSize;
    int iTemperature;
};

typedef int (*ADL_MAIN_CONTROL_CREATE)(ADL_MAIN_MALLOC_CALLBACK, int);
typedef int (*ADL_MAIN_CONTROL_DESTROY)();
typedef int (*ADL_ADAPTER_NUMBEROFADAPTERS_GET)(int*);
typedef int (*ADL_ADAPTER_ADAPTERINFO_GET)(AdapterInfo*, int);
typedef int (*ADL_OVERDRIVE5_TEMPERATURE_GET)(int, int, ADLTemperature*);

HMODULE g_hAdlDll = NULL;
ADL_MAIN_CONTROL_CREATE g_AdlCreate = NULL;
ADL_MAIN_CONTROL_DESTROY g_AdlDestroy = NULL;
ADL_ADAPTER_NUMBEROFADAPTERS_GET g_AdlNumAdapters = NULL;
ADL_ADAPTER_ADAPTERINFO_GET g_AdlAdapterInfo = NULL;
ADL_OVERDRIVE5_TEMPERATURE_GET g_AdlTempGet = NULL;
int g_amdAdapterIndex = -1;

void* __stdcall AdlMainMemoryAlloc(int iSize) {
    return malloc(iSize);
}

bool InitAmdAdl() {
    g_hAdlDll = LoadLibraryW(L"atiadlxx.dll");
    if (!g_hAdlDll) g_hAdlDll = LoadLibraryW(L"atiadlxy.dll");
    if (!g_hAdlDll) return false;

    g_AdlCreate = (ADL_MAIN_CONTROL_CREATE)GetProcAddress(g_hAdlDll, "ADL_Main_Control_Create");
    g_AdlDestroy = (ADL_MAIN_CONTROL_DESTROY)GetProcAddress(g_hAdlDll, "ADL_Main_Control_Destroy");
    g_AdlNumAdapters = (ADL_ADAPTER_NUMBEROFADAPTERS_GET)GetProcAddress(g_hAdlDll, "ADL_Adapter_NumberOfAdapters_Get");
    g_AdlAdapterInfo = (ADL_ADAPTER_ADAPTERINFO_GET)GetProcAddress(g_hAdlDll, "ADL_Adapter_AdapterInfo_Get");
    g_AdlTempGet = (ADL_OVERDRIVE5_TEMPERATURE_GET)GetProcAddress(g_hAdlDll, "ADL_Overdrive5_Temperature_Get");

    if (!g_AdlCreate || !g_AdlDestroy || !g_AdlNumAdapters || !g_AdlAdapterInfo || !g_AdlTempGet) {
        FreeLibrary(g_hAdlDll);
        g_hAdlDll = NULL;
        return false;
    }

    if (g_AdlCreate(AdlMainMemoryAlloc, 1) != ADL_OK) {
        FreeLibrary(g_hAdlDll);
        g_hAdlDll = NULL;
        return false;
    }

    int numAdapters = 0;
    if (g_AdlNumAdapters(&numAdapters) == ADL_OK && numAdapters > 0) {
        std::vector<AdapterInfo> infos(numAdapters);
        memset(infos.data(), 0, sizeof(AdapterInfo) * numAdapters);
        if (g_AdlAdapterInfo(infos.data(), sizeof(AdapterInfo) * numAdapters) == ADL_OK) {
            for (int i = 0; i < numAdapters; i++) {
                if (infos[i].iVendorID == 1002 || infos[i].iVendorID == 0x1002) {
                    ADLTemperature temp = { sizeof(ADLTemperature), 0 };
                    if (g_AdlTempGet(infos[i].iAdapterIndex, 0, &temp) == ADL_OK && temp.iTemperature > 0) {
                        g_amdAdapterIndex = infos[i].iAdapterIndex;
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool ReadAmdGpuTemp(double& outTemp) {
    if (g_amdAdapterIndex < 0 || !g_AdlTempGet) return false;
    ADLTemperature temp = { sizeof(ADLTemperature), 0 };
    if (g_AdlTempGet(g_amdAdapterIndex, 0, &temp) == ADL_OK && temp.iTemperature > 0) {
        outTemp = temp.iTemperature / 1000.0;
        return true;
    }
    return false;
}

void ShutdownAmdAdl() {
    if (g_AdlDestroy) g_AdlDestroy();
    if (g_hAdlDll) {
        FreeLibrary(g_hAdlDll);
        g_hAdlDll = NULL;
    }
}

// ============================================================================
// UI & Monitor Constants
// ============================================================================
#define ID_BTN_LOG   101
#define ID_BTN_ZERAR 102
#define ID_BTN_LANG  103
#define ID_TIMER     201

const COLORREF COL_BG        = RGB(30, 30, 30);
const COLORREF COL_CARD      = RGB(37, 37, 38);
const COLORREF COL_TRACK     = RGB(58, 58, 60);
const COLORREF COL_GREEN_BG  = RGB(27, 59, 43);
const COLORREF COL_RED_BG    = RGB(74, 24, 24);
const COLORREF COL_GREEN_TXT = RGB(102, 187, 106);
const COLORREF COL_RED_TXT   = RGB(255, 82, 82);
const COLORREF COL_ORANGE    = RGB(255, 183, 77);
const COLORREF COL_BLUE      = RGB(79, 195, 247);
const COLORREF COL_TEXT      = RGB(234, 234, 234);
const COLORREF COL_MUTED     = RGB(176, 176, 176);
const COLORREF COL_DIM       = RGB(130, 130, 130);

enum class AppLang { PT, EN };

struct LangPack {
    const wchar_t* winTitle;
    const wchar_t* headerTitle;
    const wchar_t* sensorsFull;
    const wchar_t* sensorsPartial;
    const wchar_t* cpuThermTitle;
    const wchar_t* gpuThermTitle;
    const wchar_t* statsFmt;
    const wchar_t* statsEmpty;
    const wchar_t* wheaAlertFmt;
    const wchar_t* wheaOkTitle;
    const wchar_t* wheaStableSub;
    const wchar_t* critAlertFmt;
    const wchar_t* critOkTitle;
    const wchar_t* critStableSub;
    const wchar_t* updatedFmt;
    const wchar_t* startingTxt;
    const wchar_t* btnLog;
    const wchar_t* btnClear;
    const wchar_t* btnLang;
    const wchar_t* wheaClearedFmt;
    const wchar_t* critClearedSub;
    const wchar_t* wheaEventFmt;
    const wchar_t* critEventFmt;
    const wchar_t* logCreatedMsg;
};

const LangPack LANG_PT = {
    L"WheaSentinel — Monitor Autônomo & PCIe (C++)",
    L"MONITOR DE DESEMPENHO",
    L"Sensores: MSR + ADL",
    L"Sensores: Parcial",
    L"Termômetro CPU (Intel MSR)",
    L"Termômetro Radeon 550 (ADL)",
    L"Mín: %.0f°  |  Méd: %.1f°  |  Máx: %.0f°",
    L"Aguardando driver PawnIO...",
    L"ALERTA WHEA: %d erro(s) detectado(s)!",
    L"WHEA PCIe (ID 17): 0 novos erros",
    L"Barramento estável (DEV_AAE0 filtrado)",
    L"CRÍTICO: %d falha(s) no sistema!",
    L"Sistema (Críticos): 0 ocorrências",
    L"Sem falhas Kernel-Power ou BugCheck",
    L"Atualizado: %s",
    L"Iniciando...",
    L"Abrir Log",
    L"Zerar Alertas",
    L"EN",
    L"Alertas zerados às %s (DEV_AAE0 filtrado)",
    L"Monitoramento limpo",
    L"[%s] Erro PCIe detectado (RecordId %llu)",
    L"[%s] Falha Crítica (RecordId %llu)",
    L"[INFO] Arquivo de log criado."
};

const LangPack LANG_EN = {
    L"WheaSentinel — Autonomous Hardware & PCIe Monitor",
    L"PERFORMANCE MONITOR",
    L"Sensors: MSR + ADL",
    L"Sensors: Partial",
    L"CPU Thermometer (Intel MSR)",
    L"Radeon 550 Thermometer (ADL)",
    L"Min: %.0f°  |  Avg: %.1f°  |  Max: %.0f°",
    L"Waiting for PawnIO driver...",
    L"WHEA ALERT: %d error(s) detected!",
    L"WHEA PCIe (ID 17): 0 new errors",
    L"Bus stable (DEV_AAE0 filtered)",
    L"CRITICAL: %d system failure(s)!",
    L"System (Critical): 0 occurrences",
    L"No Kernel-Power or BugCheck failures",
    L"Updated: %s",
    L"Starting...",
    L"Open Log",
    L"Clear Alerts",
    L"PT",
    L"Alerts cleared at %s (DEV_AAE0 filtered)",
    L"Monitoring clean",
    L"[%s] PCIe error detected (RecordId %llu)",
    L"[%s] Critical Failure (RecordId %llu)",
    L"[INFO] Log file created."
};

AppLang g_lang = AppLang::EN;
const LangPack& L() { return (g_lang == AppLang::PT) ? LANG_PT : LANG_EN; }

struct TempStats {
    bool hasValue = false;
    double current = 0.0;
    double minVal = 999.0;
    double maxVal = -999.0;
    double sum = 0.0;
    int count = 0;

    void Add(double v) {
        hasValue = true;
        current = v;
        if (v < minVal) minVal = v;
        if (v > maxVal) maxVal = v;
        sum += v;
        count++;
    }
    void Reset() {
        hasValue = false;
        current = 0.0;
        minVal = 999.0;
        maxVal = -999.0;
        sum = 0.0;
        count = 0;
    }
    double Avg() const { return count > 0 ? (sum / count) : 0.0; }
};

bool g_adlOnline = false;
int g_cpuLoad = 0;
double g_ramUsedGB = 0.0;
double g_ramTotalGB = 0.0;
int g_intelLoad = 0;
int g_amdLoad = 0;

TempStats g_cpuTemp;
TempStats g_amdTemp;

ULONGLONG g_corteWheaId = 0;
ULONGLONG g_corteCritId = 0;
int g_novosWhea = 0;
int g_novosCrit = 0;

enum class StatusState { Normal, Cleared, Event };
StatusState g_wheaState = StatusState::Normal;
StatusState g_critState = StatusState::Normal;
std::wstring g_wheaTimeStr;
ULONGLONG g_wheaLastRecId = 0;
std::wstring g_critTimeStr;
ULONGLONG g_critLastRecId = 0;
std::wstring g_lastTickTime;

PDH_HQUERY g_pdhQuery = NULL;
PDH_HCOUNTER g_gpuCounter = NULL;

ULONGLONG g_prevIdle = 0, g_prevKernel = 0, g_prevUser = 0;

HFONT g_fontBold = NULL, g_fontReg = NULL, g_fontSmall = NULL;
HWND g_hwndMain = NULL, g_btnLog = NULL, g_btnZerar = NULL, g_btnLang = NULL;

const wchar_t* LOG_PATH = L"C:\\tmp\\historico_erros.log";

void SaveLangPref(AppLang lang) {
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\WheaSentinel", 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        const wchar_t* val = (lang == AppLang::PT) ? L"PT" : L"EN";
        RegSetValueExW(hKey, L"Language", 0, REG_SZ, reinterpret_cast<const BYTE*>(val), (DWORD)((wcslen(val) + 1) * sizeof(wchar_t)));
        RegCloseKey(hKey);
    }
}

AppLang LoadLangPref() {
    HKEY hKey = NULL;
    AppLang result = AppLang::EN;
    bool found = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\WheaSentinel", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        wchar_t buf[16] = {};
        DWORD bufSize = sizeof(buf);
        if (RegQueryValueExW(hKey, L"Language", NULL, NULL, reinterpret_cast<LPBYTE>(buf), &bufSize) == ERROR_SUCCESS) {
            found = true;
            if (wcscmp(buf, L"PT") == 0) result = AppLang::PT;
        }
        RegCloseKey(hKey);
    }
    if (!found) SaveLangPref(result);
    return result;
}

void AppendLog(const std::wstring& line) {
    CreateDirectoryW(L"C:\\tmp", NULL);
    int len = WideCharToMultiByte(CP_UTF8, 0, line.c_str(), -1, NULL, 0, NULL, NULL);
    if (len <= 0) return;
    std::string utf8(len - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, line.c_str(), -1, &utf8[0], len, NULL, NULL);

    std::ofstream f("C:\\tmp\\historico_erros.log", std::ios::app | std::ios::binary);
    if (f.is_open()) f << utf8 << "\r\n";
}

std::wstring GetTimestamp(const wchar_t* fmt) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t buf[64];
    if (wcscmp(fmt, L"FULL") == 0) {
        swprintf_s(buf, L"%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    } else {
        swprintf_s(buf, L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    }
    return buf;
}

void SaveWheaRecordId(ULONGLONG id) {
    CreateDirectoryW(L"C:\\tmp", NULL);
    std::ofstream f("C:\\tmp\\ultimo_recordid_whea.txt", std::ios::trunc);
    if (f.is_open()) f << id;
}

ULONGLONG LoadWheaRecordId() {
    std::ifstream f("C:\\tmp\\ultimo_recordid_whea.txt");
    ULONGLONG id = 0;
    if (f.is_open()) f >> id;
    return id;
}

void UpdateCpuAndRam() {
    FILETIME ftIdle, ftKernel, ftUser;
    if (GetSystemTimes(&ftIdle, &ftKernel, &ftUser)) {
        ULONGLONG idle = ((ULONGLONG)ftIdle.dwHighDateTime << 32) | ftIdle.dwLowDateTime;
        ULONGLONG kernel = ((ULONGLONG)ftKernel.dwHighDateTime << 32) | ftKernel.dwLowDateTime;
        ULONGLONG user = ((ULONGLONG)ftUser.dwHighDateTime << 32) | ftUser.dwLowDateTime;

        if (g_prevIdle != 0) {
            ULONGLONG diffIdle = idle - g_prevIdle;
            ULONGLONG diffTotal = (kernel - g_prevKernel) + (user - g_prevUser);
            if (diffTotal > 0) {
                double usage = (double)(diffTotal - diffIdle) * 100.0 / (double)diffTotal;
                g_cpuLoad = (int)std::round(std::max(0.0, std::min(100.0, usage)));
            }
        }
        g_prevIdle = idle;
        g_prevKernel = kernel;
        g_prevUser = user;
    }

    MEMORYSTATUSEX mem;
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        g_ramTotalGB = (double)mem.ullTotalPhys / (1024.0 * 1024.0 * 1024.0);
        g_ramUsedGB = (double)(mem.ullTotalPhys - mem.ullAvailPhys) / (1024.0 * 1024.0 * 1024.0);
    }
}

void UpdatePdhCounters() {
    if (!g_pdhQuery || !g_gpuCounter) return;
    if (PdhCollectQueryData(g_pdhQuery) != ERROR_SUCCESS) return;

    DWORD bufSize = 0, itemCount = 0;
    if (PdhGetFormattedCounterArrayW(g_gpuCounter, PDH_FMT_DOUBLE, &bufSize, &itemCount, NULL) == PDH_MORE_DATA && bufSize > 0) {
        std::vector<BYTE> buffer(bufSize);
        auto items = reinterpret_cast<PPDH_FMT_COUNTERVALUE_ITEM_W>(buffer.data());
        if (PdhGetFormattedCounterArrayW(g_gpuCounter, PDH_FMT_DOUBLE, &bufSize, &itemCount, items) == ERROR_SUCCESS) {
            double intelSum = 0.0, amdSum = 0.0;
            for (DWORD i = 0; i < itemCount; i++) {
                if (items[i].FmtValue.CStatus == ERROR_SUCCESS && items[i].szName) {
                    std::wstring inst(items[i].szName);
                    if (inst.find(L"ven_8086") != std::wstring::npos) intelSum += items[i].FmtValue.doubleValue;
                    if (inst.find(L"ven_1002") != std::wstring::npos) amdSum += items[i].FmtValue.doubleValue;
                }
            }
            g_intelLoad = (int)std::round(intelSum);
            g_amdLoad = (int)std::round(amdSum);
        }
    }
}

void CheckSystemEvents(bool initOnly) {
    EVT_HANDLE hWhea = EvtQuery(NULL, L"System", L"*[System[Provider[@Name='Microsoft-Windows-WHEA-Logger'] and (EventID=17)]]", EvtQueryChannelPath | EvtQueryReverseDirection);
    if (hWhea) {
        EVT_HANDLE events[5];
        DWORD returned = 0;
        if (EvtNext(hWhea, 5, events, 500, 0, &returned)) {
            for (int i = (int)returned - 1; i >= 0; i--) {
                DWORD bufUsed = 0, propCount = 0;
                EvtRender(NULL, events[i], EvtRenderEventXml, 0, NULL, &bufUsed, &propCount);
                std::vector<wchar_t> xmlBuf(bufUsed / sizeof(wchar_t) + 1, 0);
                if (EvtRender(NULL, events[i], EvtRenderEventXml, bufUsed, xmlBuf.data(), &bufUsed, &propCount)) {
                    std::wstring xml(xmlBuf.data());
                    ULONGLONG recId = 0;
                    size_t p1 = xml.find(L"<EventRecordID>");
                    size_t p2 = xml.find(L"</EventRecordID>");
                    if (p1 != std::wstring::npos && p2 != std::wstring::npos) {
                        recId = std::stoull(xml.substr(p1 + 15, p2 - (p1 + 15)));
                    }

                    if (initOnly) {
                        if (recId > g_corteWheaId) {
                            g_corteWheaId = recId;
                            SaveWheaRecordId(recId);
                        }
                    } else if (recId > g_corteWheaId) {
                        g_corteWheaId = recId;
                        SaveWheaRecordId(recId);

                        if (xml.find(L"VEN_1002&amp;DEV_AAE0") == std::wstring::npos &&
                            xml.find(L"VEN_1002&DEV_AAE0") == std::wstring::npos) {
                            g_novosWhea++;
                            g_wheaState = StatusState::Event;
                            g_wheaTimeStr = GetTimestamp(L"TIME");
                            g_wheaLastRecId = recId;
                            AppendLog(L"[" + GetTimestamp(L"FULL") + L"] [WHEA ID 17] RecordId " + std::to_wstring(recId) + L" | PCIe Device");
                            Beep(1000, 300);
                        }
                    }
                }
                EvtClose(events[i]);
            }
        }
        EvtClose(hWhea);
    }

    EVT_HANDLE hCrit = EvtQuery(NULL, L"System", L"*[System[(Level=1)]]", EvtQueryChannelPath | EvtQueryReverseDirection);
    if (hCrit) {
        EVT_HANDLE ev = NULL;
        DWORD returned = 0;
        if (EvtNext(hCrit, 1, &ev, 500, 0, &returned) && returned == 1) {
            DWORD bufUsed = 0, propCount = 0;
            EvtRender(NULL, ev, EvtRenderEventXml, 0, NULL, &bufUsed, &propCount);
            std::vector<wchar_t> xmlBuf(bufUsed / sizeof(wchar_t) + 1, 0);
            if (EvtRender(NULL, ev, EvtRenderEventXml, bufUsed, xmlBuf.data(), &bufUsed, &propCount)) {
                std::wstring xml(xmlBuf.data());
                ULONGLONG recId = 0;
                size_t p1 = xml.find(L"<EventRecordID>");
                size_t p2 = xml.find(L"</EventRecordID>");
                if (p1 != std::wstring::npos && p2 != std::wstring::npos) {
                    recId = std::stoull(xml.substr(p1 + 15, p2 - (p1 + 15)));
                }
                if (initOnly) {
                    g_corteCritId = recId;
                } else if (recId > g_corteCritId) {
                    g_corteCritId = recId;
                    g_novosCrit++;
                    g_critState = StatusState::Event;
                    g_critTimeStr = GetTimestamp(L"TIME");
                    g_critLastRecId = recId;
                    AppendLog(L"[" + GetTimestamp(L"FULL") + L"] [CRITICAL] RecordId " + std::to_wstring(recId));
                    Beep(750, 450);
                }
            }
            EvtClose(ev);
        }
        EvtClose(hCrit);
    }
}

void ApplyLanguageUI() {
    if (!g_hwndMain) return;
    SetWindowTextW(g_hwndMain, L().winTitle);
    SetWindowTextW(g_btnLog, L().btnLog);
    SetWindowTextW(g_btnZerar, L().btnClear);
    SetWindowTextW(g_btnLang, L().btnLang);
    InvalidateRect(g_hwndMain, NULL, FALSE);
}

void TickMonitor() {
    double tCpu = 0.0;
    if (ReadIntelCpuTempPawnIo(tCpu)) {
        g_cpuTemp.Add(tCpu);
    }

    double tAmd = 0.0;
    if (ReadAmdGpuTemp(tAmd)) {
        g_adlOnline = true;
        g_amdTemp.Add(tAmd);
    } else {
        g_adlOnline = false;
    }

    UpdateCpuAndRam();
    UpdatePdhCounters();
    CheckSystemEvents(false);
    g_lastTickTime = GetTimestamp(L"TIME");
    InvalidateRect(g_hwndMain, NULL, FALSE);
}

void DrawThermometer(HDC hdc, int x, int y, int w, int h, const wchar_t* title, const TempStats& stats) {
    HBRUSH brCard = CreateSolidBrush(COL_CARD);
    RECT rcCard = { x, y, x + w, y + h };
    FillRect(hdc, &rcCard, brCard);
    DeleteObject(brCard);

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_DIM);
    TextOutW(hdc, x + 8, y + 5, title, (int)wcslen(title));

    wchar_t statsBuf[80];
    if (stats.hasValue) {
        swprintf_s(statsBuf, L().statsFmt, stats.minVal, stats.Avg(), stats.maxVal);
    } else {
        wcscpy_s(statsBuf, L().statsEmpty);
    }
    SetTextColor(hdc, COL_MUTED);
    RECT rcStats = { x + 150, y + 5, x + w - 8, y + 20 };
    DrawTextW(hdc, statsBuf, -1, &rcStats, DT_RIGHT | DT_SINGLELINE);

    int barX = x + 8, barY = y + 23, barW = w - 16, barH = 8;
    HBRUSH brTrack = CreateSolidBrush(COL_TRACK);
    RECT rcTrack = { barX, barY, barX + barW, barY + barH };
    FillRect(hdc, &rcTrack, brTrack);
    DeleteObject(brTrack);

    if (stats.hasValue) {
        double pctCur = std::max(0.0, std::min(1.0, (stats.current - 30.0) / 70.0));
        double pctMax = std::max(0.0, std::min(1.0, (stats.maxVal - 30.0) / 70.0));

        COLORREF barCol = COL_GREEN_TXT;
        if (stats.current >= 85.0) barCol = COL_RED_TXT;
        else if (stats.current >= 75.0) barCol = COL_ORANGE;

        HBRUSH brBar = CreateSolidBrush(barCol);
        RECT rcBar = { barX, barY, barX + (int)(pctCur * barW), barY + barH };
        FillRect(hdc, &rcBar, brBar);
        DeleteObject(brBar);

        int maxX = barX + std::min(barW - 3, (int)(pctMax * barW));
        HBRUSH brPeak = CreateSolidBrush(COL_RED_TXT);
        RECT rcPeak = { maxX, barY - 2, maxX + 3, barY + barH + 2 };
        FillRect(hdc, &rcPeak, brPeak);
        DeleteObject(brPeak);
    }

    SetTextColor(hdc, COL_DIM);
    TextOutW(hdc, barX, y + 34, L"30 °C", 5);
    RECT rcMid = { barX, y + 34, barX + barW, y + 48 };
    DrawTextW(hdc, L"65 °C", -1, &rcMid, DT_CENTER | DT_SINGLELINE);
    DrawTextW(hdc, L"100 °C", -1, &rcMid, DT_RIGHT | DT_SINGLELINE);
}

void PaintWindow(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdcWin = BeginPaint(hwnd, &ps);

    RECT rcClient;
    GetClientRect(hwnd, &rcClient);
    int W = rcClient.right;
    int H = rcClient.bottom;

    HDC hdc = CreateCompatibleDC(hdcWin);
    HBITMAP hbm = CreateCompatibleBitmap(hdcWin, W, H);
    HBITMAP oldBm = (HBITMAP)SelectObject(hdc, hbm);

    HBRUSH brBg = CreateSolidBrush(COL_BG);
    FillRect(hdc, &rcClient, brBg);
    DeleteObject(brBg);

    SetBkMode(hdc, TRANSPARENT);

    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, COL_BLUE);
    TextOutW(hdc, 12, 12, L().headerTitle, (int)wcslen(L().headerTitle));

    bool allSensorsOk = (g_pawnIoReady && g_adlOnline);
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, allSensorsOk ? COL_GREEN_TXT : COL_ORANGE);
    const wchar_t* modoTxt = allSensorsOk ? L().sensorsFull : L().sensorsPartial;
    RECT rcModo = { 200, 13, W - 12, 28 };
    DrawTextW(hdc, modoTxt, -1, &rcModo, DT_RIGHT | DT_SINGLELINE);

    SelectObject(hdc, g_fontReg);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 12, 36, L"CPU / RAM:", 10);

    wchar_t cpuBuf[96];
    if (g_cpuTemp.hasValue) {
        swprintf_s(cpuBuf, L"%d%% (%.0f °C)  |  %.1f / %.1f GB", g_cpuLoad, g_cpuTemp.current, g_ramUsedGB, g_ramTotalGB);
    } else {
        swprintf_s(cpuBuf, L"%d%%  |  %.1f / %.1f GB", g_cpuLoad, g_ramUsedGB, g_ramTotalGB);
    }
    SelectObject(hdc, g_fontBold);
    COLORREF cpuCol = COL_TEXT;
    if (g_cpuTemp.hasValue && g_cpuTemp.current >= 85.0) cpuCol = COL_RED_TXT;
    else if (g_cpuTemp.hasValue && g_cpuTemp.current >= 75.0) cpuCol = COL_ORANGE;
    SetTextColor(hdc, cpuCol);
    TextOutW(hdc, 165, 36, cpuBuf, (int)wcslen(cpuBuf));

    DrawThermometer(hdc, 12, 58, W - 24, 50, L().cpuThermTitle, g_cpuTemp);

    SelectObject(hdc, g_fontReg);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 12, 116, L"Intel UHD 770 (GPU 0):", 22);
    wchar_t intelBuf[32];
    swprintf_s(intelBuf, L"%d%%", g_intelLoad);
    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, COL_TEXT);
    TextOutW(hdc, 165, 116, intelBuf, (int)wcslen(intelBuf));

    SelectObject(hdc, g_fontReg);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 12, 138, L"Radeon 550 (GPU 1):", 19);
    wchar_t amdBuf[48];
    if (g_amdTemp.hasValue) {
        swprintf_s(amdBuf, L"%d%% (%.0f °C)", g_amdLoad, g_amdTemp.current);
    } else {
        swprintf_s(amdBuf, L"%d%%", g_amdLoad);
    }
    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, (g_amdTemp.hasValue && g_amdTemp.current >= 85.0) ? COL_RED_TXT : COL_TEXT);
    TextOutW(hdc, 165, 138, amdBuf, (int)wcslen(amdBuf));

    DrawThermometer(hdc, 12, 160, W - 24, 50, L().gpuThermTitle, g_amdTemp);

    RECT rcWhea = { 12, 220, W - 12, 268 };
    HBRUSH brWhea = CreateSolidBrush(g_novosWhea > 0 ? COL_RED_BG : COL_GREEN_BG);
    FillRect(hdc, &rcWhea, brWhea);
    DeleteObject(brWhea);

    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, g_novosWhea > 0 ? COL_RED_TXT : COL_GREEN_TXT);
    wchar_t wheaTitle[96];
    if (g_novosWhea > 0) swprintf_s(wheaTitle, L().wheaAlertFmt, g_novosWhea);
    else wcscpy_s(wheaTitle, L().wheaOkTitle);
    TextOutW(hdc, 20, 227, wheaTitle, (int)wcslen(wheaTitle));

    wchar_t wheaSub[128];
    if (g_wheaState == StatusState::Event) {
        swprintf_s(wheaSub, L().wheaEventFmt, g_wheaTimeStr.c_str(), g_wheaLastRecId);
    } else if (g_wheaState == StatusState::Cleared) {
        swprintf_s(wheaSub, L().wheaClearedFmt, g_wheaTimeStr.c_str());
    } else {
        wcscpy_s(wheaSub, L().wheaStableSub);
    }
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 20, 246, wheaSub, (int)wcslen(wheaSub));

    RECT rcCrit = { 12, 276, W - 12, 324 };
    HBRUSH brCrit = CreateSolidBrush(g_novosCrit > 0 ? COL_RED_BG : COL_GREEN_BG);
    FillRect(hdc, &rcCrit, brCrit);
    DeleteObject(brCrit);

    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, g_novosCrit > 0 ? COL_RED_TXT : COL_GREEN_TXT);
    wchar_t critTitle[96];
    if (g_novosCrit > 0) swprintf_s(critTitle, L().critAlertFmt, g_novosCrit);
    else wcscpy_s(critTitle, L().critOkTitle);
    TextOutW(hdc, 20, 283, critTitle, (int)wcslen(critTitle));

    wchar_t critSub[128];
    if (g_critState == StatusState::Event) {
        swprintf_s(critSub, L().critEventFmt, g_critTimeStr.c_str(), g_critLastRecId);
    } else if (g_critState == StatusState::Cleared) {
        wcscpy_s(critSub, L().critClearedSub);
    } else {
        wcscpy_s(critSub, L().critStableSub);
    }
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 20, 302, critSub, (int)wcslen(critSub));

    wchar_t footerBuf[64];
    if (!g_lastTickTime.empty()) {
        swprintf_s(footerBuf, L().updatedFmt, g_lastTickTime.c_str());
    } else {
        wcscpy_s(footerBuf, L().startingTxt);
    }
    SetTextColor(hdc, COL_DIM);
    TextOutW(hdc, 12, H - 26, footerBuf, (int)wcslen(footerBuf));

    BitBlt(hdcWin, 0, 0, W, H, hdc, 0, 0, SRCCOPY);
    SelectObject(hdc, oldBm);
    DeleteObject(hbm);
    DeleteDC(hdc);
    EndPaint(hwnd, &ps);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_fontBold  = CreateFontW(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fontReg   = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fontSmall = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

            g_btnLang = CreateWindowW(L"BUTTON", L().btnLang, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                      158, 336, 36, 26, hwnd, (HMENU)ID_BTN_LANG, NULL, NULL);
            g_btnLog = CreateWindowW(L"BUTTON", L().btnLog, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                     200, 336, 84, 26, hwnd, (HMENU)ID_BTN_LOG, NULL, NULL);
            g_btnZerar = CreateWindowW(L"BUTTON", L().btnClear, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                       290, 336, 94, 26, hwnd, (HMENU)ID_BTN_ZERAR, NULL, NULL);

            SendMessageW(g_btnLang, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
            SendMessageW(g_btnLog, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
            SendMessageW(g_btnZerar, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);

            SetTimer(hwnd, ID_TIMER, 2000, NULL);
            TickMonitor();
            return 0;
        }
        case WM_TIMER:
            if (wParam == ID_TIMER) TickMonitor();
            return 0;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_BTN_LANG) {
                g_lang = (g_lang == AppLang::PT) ? AppLang::EN : AppLang::PT;
                SaveLangPref(g_lang);
                ApplyLanguageUI();
            } else if (LOWORD(wParam) == ID_BTN_LOG) {
                if (GetFileAttributesW(LOG_PATH) == INVALID_FILE_ATTRIBUTES) {
                    AppendLog(L"[" + GetTimestamp(L"FULL") + L"] " + std::wstring(L().logCreatedMsg));
                }
                ShellExecuteW(NULL, L"open", L"notepad.exe", LOG_PATH, NULL, SW_SHOWNORMAL);
            } else if (LOWORD(wParam) == ID_BTN_ZERAR) {
                g_novosWhea = 0;
                g_novosCrit = 0;
                g_cpuTemp.Reset();
                g_amdTemp.Reset();
                CheckSystemEvents(true);
                g_wheaState = StatusState::Cleared;
                g_wheaTimeStr = GetTimestamp(L"TIME");
                g_critState = StatusState::Cleared;
                g_critTimeStr = g_wheaTimeStr;
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;

        case WM_PAINT:
            PaintWindow(hwnd);
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, ID_TIMER);
            if (g_pdhQuery) PdhCloseQuery(g_pdhQuery);
            ShutdownAmdAdl();
            ShutdownPawnIo();
            DeleteObject(g_fontBold);
            DeleteObject(g_fontReg);
            DeleteObject(g_fontSmall);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    g_lang = LoadLangPref();

    HANDLE hMutex = CreateMutexW(NULL, TRUE, L"Global\\WheaSentinelCppMutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        return 0;
    }

    InitPawnIoIntelMsr();
    InitAmdAdl();
    g_corteWheaId = LoadWheaRecordId();
    CheckSystemEvents(true);

    if (PdhOpenQueryW(NULL, 0, &g_pdhQuery) == ERROR_SUCCESS) {
        PdhAddEnglishCounterW(g_pdhQuery, L"\\GPU Engine(*engtype_3D)\\Utilization Percentage", 0, &g_gpuCounter);
        PdhCollectQueryData(g_pdhQuery);
    }

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"WheaSentinelWndClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(COL_BG);
    RegisterClassExW(&wc);

    g_hwndMain = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"WheaSentinelWndClass",
        L().winTitle,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        20, 20, 412, 408,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(g_hwndMain, nCmdShow);
    UpdateWindow(g_hwndMain);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (hMutex) CloseHandle(hMutex);
    return 0;
}



