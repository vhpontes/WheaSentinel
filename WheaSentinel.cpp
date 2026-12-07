#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <winhttp.h>
#include <intrin.h>
#include <dxgi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <winevt.h>
#include <shellapi.h>
#include <commctrl.h>
#include <winioctl.h>
#include <bcrypt.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <cstring>
#include <cwctype>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "wevtapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "ws2_32.lib")

// ============================================================================
// Expanded Configuration (config.ini) — Includes [Fleet] (v2.0.0)
// ============================================================================
struct SentinelConfig {
    // [Thresholds]
    int pollIntervalMs = 2000;
    double cpuAlertC   = 85.0;
    double gpuAlertC   = 85.0;
    double nvmeAlertC  = 70.0;
    // [Display]
    bool startMinimized = false;
    bool alwaysOnTop    = true;
    int windowX         = 20;
    int windowY         = 20;
    bool osdMode        = false;
    int osdOpacity      = 215;
    // [Alerts]
    bool enableBeep         = true;
    bool enableTrayBalloons = true;
    // [Telemetry]
    bool enableCsvLog   = false;
    int csvIntervalSec  = 5;
    // [Fleet]
    bool enableWebhook  = false;
    std::wstring webhookUrl;
    bool enableSyslog   = false;
    std::wstring syslogHost = L"127.0.0.1";
    int syslogPort      = 514;
};

SentinelConfig g_cfg;

std::wstring GetExeDirectory() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(NULL, path, MAX_PATH);
    std::wstring full(path);
    size_t pos = full.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? full.substr(0, pos) : L".";
}

std::wstring GetConfigIniPath() {
    std::wstring exeIni = GetExeDirectory() + L"\\config.ini";
    if (GetFileAttributesW(exeIni.c_str()) != INVALID_FILE_ATTRIBUTES) return exeIni;
    CreateDirectoryW(L"C:\\tmp", NULL);
    return L"C:\\tmp\\whea_config.ini";
}

void WriteIniInt(const wchar_t* sec, const wchar_t* key, int val, const std::wstring& path) {
    wchar_t buf[32];
    swprintf_s(buf, L"%d", val);
    WritePrivateProfileStringW(sec, key, buf, path.c_str());
}

void LoadOrCreateConfig() {
    std::wstring iniPath = GetConfigIniPath();
    if (GetFileAttributesW(iniPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        WriteIniInt(L"Thresholds", L"PollIntervalMs", 2000, iniPath);
        WriteIniInt(L"Thresholds", L"CpuTempAlertC",  85,   iniPath);
        WriteIniInt(L"Thresholds", L"GpuTempAlertC",  85,   iniPath);
        WriteIniInt(L"Thresholds", L"NvmeTempAlertC", 70,   iniPath);

        WriteIniInt(L"Display", L"StartMinimized", 0,   iniPath);
        WriteIniInt(L"Display", L"AlwaysOnTop",    1,   iniPath);
        WriteIniInt(L"Display", L"WindowX",        20,  iniPath);
        WriteIniInt(L"Display", L"WindowY",        20,  iniPath);
        WriteIniInt(L"Display", L"OsdMode",        0,   iniPath);
        WriteIniInt(L"Display", L"OsdOpacity",     215, iniPath);

        WriteIniInt(L"Alerts", L"EnableBeep",         1, iniPath);
        WriteIniInt(L"Alerts", L"EnableTrayBalloons", 1, iniPath);

        WriteIniInt(L"Telemetry", L"EnableCsvLog",   0, iniPath);
        WriteIniInt(L"Telemetry", L"CsvIntervalSec", 5, iniPath);

        WriteIniInt(L"Fleet", L"EnableWebhook", 0, iniPath);
        WritePrivateProfileStringW(L"Fleet", L"WebhookUrl", L"", iniPath.c_str());
        WriteIniInt(L"Fleet", L"EnableSyslog", 0, iniPath);
        WritePrivateProfileStringW(L"Fleet", L"SyslogHost", L"127.0.0.1", iniPath.c_str());
        WriteIniInt(L"Fleet", L"SyslogPort", 514, iniPath);
    }

    int poll = GetPrivateProfileIntW(L"Thresholds", L"PollIntervalMs", 2000, iniPath.c_str());
    int cpuT = GetPrivateProfileIntW(L"Thresholds", L"CpuTempAlertC",  85,   iniPath.c_str());
    int gpuT = GetPrivateProfileIntW(L"Thresholds", L"GpuTempAlertC",  85,   iniPath.c_str());
    int nvmT = GetPrivateProfileIntW(L"Thresholds", L"NvmeTempAlertC", 70,   iniPath.c_str());

    g_cfg.pollIntervalMs = std::max(500, std::min(10000, poll));
    g_cfg.cpuAlertC      = (double)std::max(50, std::min(115, cpuT));
    g_cfg.gpuAlertC      = (double)std::max(50, std::min(115, gpuT));
    g_cfg.nvmeAlertC     = (double)std::max(45, std::min(95,  nvmT));

    g_cfg.startMinimized = (GetPrivateProfileIntW(L"Display", L"StartMinimized", 0, iniPath.c_str()) != 0);
    g_cfg.alwaysOnTop    = (GetPrivateProfileIntW(L"Display", L"AlwaysOnTop",    1, iniPath.c_str()) != 0);
    g_cfg.windowX        = GetPrivateProfileIntW(L"Display", L"WindowX", 20, iniPath.c_str());
    g_cfg.windowY        = GetPrivateProfileIntW(L"Display", L"WindowY", 20, iniPath.c_str());
    g_cfg.osdMode        = (GetPrivateProfileIntW(L"Display", L"OsdMode", 0, iniPath.c_str()) != 0);
    int op               = GetPrivateProfileIntW(L"Display", L"OsdOpacity", 215, iniPath.c_str());
    g_cfg.osdOpacity     = std::max(80, std::min(255, op));

    g_cfg.enableBeep         = (GetPrivateProfileIntW(L"Alerts", L"EnableBeep",         1, iniPath.c_str()) != 0);
    g_cfg.enableTrayBalloons = (GetPrivateProfileIntW(L"Alerts", L"EnableTrayBalloons", 1, iniPath.c_str()) != 0);

    g_cfg.enableCsvLog   = (GetPrivateProfileIntW(L"Telemetry", L"EnableCsvLog",   0, iniPath.c_str()) != 0);
    int csvSec           = GetPrivateProfileIntW(L"Telemetry", L"CsvIntervalSec", 5, iniPath.c_str());
    g_cfg.csvIntervalSec = std::max(1, std::min(3600, csvSec));

    g_cfg.enableWebhook = (GetPrivateProfileIntW(L"Fleet", L"EnableWebhook", 0, iniPath.c_str()) != 0);
    wchar_t urlBuf[512] = {};
    GetPrivateProfileStringW(L"Fleet", L"WebhookUrl", L"", urlBuf, 512, iniPath.c_str());
    g_cfg.webhookUrl = urlBuf;

    g_cfg.enableSyslog = (GetPrivateProfileIntW(L"Fleet", L"EnableSyslog", 0, iniPath.c_str()) != 0);
    wchar_t hostBuf[256] = {};
    GetPrivateProfileStringW(L"Fleet", L"SyslogHost", L"127.0.0.1", hostBuf, 256, iniPath.c_str());
    g_cfg.syslogHost = hostBuf;
    int sPort = GetPrivateProfileIntW(L"Fleet", L"SyslogPort", 514, iniPath.c_str());
    g_cfg.syslogPort = std::max(1, std::min(65535, sPort));
}

void SaveWindowPositionToConfig(HWND hwnd) {
    if (!hwnd || IsIconic(hwnd) || !IsWindowVisible(hwnd)) return;
    RECT rc;
    if (GetWindowRect(hwnd, &rc)) {
        std::wstring iniPath = GetConfigIniPath();
        WriteIniInt(L"Display", L"WindowX", rc.left, iniPath);
        WriteIniInt(L"Display", L"WindowY", rc.top,  iniPath);
    }
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, NULL, 0, NULL, NULL);
    if (len <= 0) return "";
    std::string out(len - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &out[0], len, NULL, NULL);
    return out;
}

std::string JsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if ((unsigned char)c >= 0x20) out += c;
    }
    return out;
}

// ============================================================================
// Asynchronous Fleet Alerting: JSON Webhook (WinHTTP) & UDP Syslog (Winsock2)
// ============================================================================
struct FleetAlertPayload {
    bool sendWebhook;
    std::wstring webhookUrl;
    bool sendSyslog;
    std::wstring syslogHost;
    int syslogPort;
    std::string jsonBody;
    std::string syslogMsg;
};

DWORD WINAPI FleetDispatchThread(LPVOID lpParam) {
    FleetAlertPayload* p = reinterpret_cast<FleetAlertPayload*>(lpParam);
    if (!p) return 0;

    // 1. UDP Syslog (RFC 3164/5424)
    if (p->sendSyslog && !p->syslogHost.empty()) {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) == 0) {
            ADDRINFOW hints = {};
            hints.ai_family = AF_UNSPEC;
            hints.ai_socktype = SOCK_DGRAM;
            hints.ai_protocol = IPPROTO_UDP;
            wchar_t portStr[16];
            swprintf_s(portStr, L"%d", p->syslogPort);
            PADDRINFOW res = NULL;
            if (GetAddrInfoW(p->syslogHost.c_str(), portStr, &hints, &res) == 0 && res) {
                SOCKET sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
                if (sock != INVALID_SOCKET) {
                    sendto(sock, p->syslogMsg.c_str(), (int)p->syslogMsg.size(), 0, res->ai_addr, (int)res->ai_addrlen);
                    closesocket(sock);
                }
                FreeAddrInfoW(res);
            }
            WSACleanup();
        }
    }

    // 2. HTTP / HTTPS JSON Webhook via WinHTTP
    if (p->sendWebhook && !p->webhookUrl.empty()) {
        URL_COMPONENTSW uc = { sizeof(uc) };
        wchar_t host[256] = {}, path[1024] = {};
        uc.lpszHostName = host; uc.dwHostNameLength = 256;
        uc.lpszUrlPath  = path; uc.dwUrlPathLength  = 1024;

        if (WinHttpCrackUrl(p->webhookUrl.c_str(), 0, 0, &uc)) {
            HINTERNET hSess = WinHttpOpen(L"WheaSentinel/2.0.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
            if (hSess) {
                HINTERNET hConn = WinHttpConnect(hSess, host, uc.nPort, 0);
                if (hConn) {
                    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
                    HINTERNET hReq = WinHttpOpenRequest(hConn, L"POST", path[0] ? path : L"/", NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
                    if (hReq) {
                        const wchar_t* hdr = L"Content-Type: application/json; charset=utf-8\r\n";
                        WinHttpSendRequest(hReq, hdr, (DWORD)-1L, (LPVOID)p->jsonBody.data(), (DWORD)p->jsonBody.size(), (DWORD)p->jsonBody.size(), 0);
                        WinHttpReceiveResponse(hReq, NULL);
                        WinHttpCloseHandle(hReq);
                    }
                    WinHttpCloseHandle(hConn);
                }
                WinHttpCloseHandle(hSess);
            }
        }
    }

    delete p;
    return 0;
}

void DispatchFleetAlertAsync(const std::wstring& eventType, const std::wstring& severity, const std::wstring& summary,
                             const std::wstring& hwId, double cpuPkgC, double cpuHotC, double gpuC, double nvmeC) {
    if ((!g_cfg.enableWebhook || g_cfg.webhookUrl.empty()) && (!g_cfg.enableSyslog || g_cfg.syslogHost.empty())) {
        return;
    }

    wchar_t compName[MAX_COMPUTERNAME_LENGTH + 1] = {};
    DWORD compLen = MAX_COMPUTERNAME_LENGTH + 1;
    GetComputerNameW(compName, &compLen);

    SYSTEMTIME st;
    GetLocalTime(&st);
    char isoTs[64];
    snprintf(isoTs, sizeof(isoTs), "%04d-%02d-%02dT%02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    std::string hostUtf8    = JsonEscape(WideToUtf8(compName));
    std::string typeUtf8    = JsonEscape(WideToUtf8(eventType));
    std::string sevUtf8     = JsonEscape(WideToUtf8(severity));
    std::string sumUtf8     = JsonEscape(WideToUtf8(summary));
    std::string hwUtf8      = JsonEscape(WideToUtf8(hwId));

    char jsonBuf[1280];
    snprintf(jsonBuf, sizeof(jsonBuf),
        "{\"source\":\"WheaSentinel\",\"version\":\"2.0.0\",\"host\":\"%s\",\"timestamp\":\"%s\","
        "\"event_type\":\"%s\",\"severity\":\"%s\",\"hardware_id\":\"%s\",\"summary\":\"%s\","
        "\"telemetry\":{\"cpu_pkg_c\":%.1f,\"cpu_hotspot_c\":%.1f,\"gpu_c\":%.1f,\"nvme_max_c\":%.1f},"
        "\"content\":\"[WheaSentinel | %s] %s: %s\"}",
        hostUtf8.c_str(), isoTs, typeUtf8.c_str(), sevUtf8.c_str(), hwUtf8.c_str(), sumUtf8.c_str(),
        cpuPkgC, cpuHotC, gpuC, nvmeC, hostUtf8.c_str(), typeUtf8.c_str(), sumUtf8.c_str());

    // Syslog PRI 10 (auth/kernel facility=1, severity=2 critical)
    char syslogBuf[1024];
    snprintf(syslogBuf, sizeof(syslogBuf), "<10>%s %s WheaSentinel[2.0.0]: [%s] [%s] %s (CPU=%.1fC, Hot=%.1fC, GPU=%.1fC, NVMe=%.1fC)",
             isoTs, hostUtf8.c_str(), sevUtf8.c_str(), typeUtf8.c_str(), sumUtf8.c_str(), cpuPkgC, cpuHotC, gpuC, nvmeC);

    FleetAlertPayload* payload = new FleetAlertPayload();
    payload->sendWebhook = g_cfg.enableWebhook;
    payload->webhookUrl  = g_cfg.webhookUrl;
    payload->sendSyslog  = g_cfg.enableSyslog;
    payload->syslogHost  = g_cfg.syslogHost;
    payload->syslogPort  = g_cfg.syslogPort;
    payload->jsonBody    = jsonBuf;
    payload->syslogMsg   = syslogBuf;

    HANDLE hThread = CreateThread(NULL, 0, FleetDispatchThread, payload, 0, NULL);
    if (hThread) CloseHandle(hThread);
    else delete payload;
}

// ============================================================================
// Universal CPU & Per-Core Topology / Thermal Telemetry
// ============================================================================
enum class CpuVendor { Unknown, Intel, AMD };

struct CoreThermalInfo {
    int coreIndex = 0;
    DWORD_PTR affinityMask = 0;
    std::wstring coreType;
    double currentC = 0.0;
    double maxC = 0.0;
    bool online = false;
};

typedef HRESULT (STDAPICALLTYPE *PFN_pawnio_open)(PHANDLE handle);
typedef HRESULT (STDAPICALLTYPE *PFN_pawnio_load)(HANDLE handle, const UCHAR* blob, SIZE_T size);
typedef HRESULT (STDAPICALLTYPE *PFN_pawnio_execute)(HANDLE handle, PCSTR name, const ULONG64* in, SIZE_T in_size, PULONG64 out, SIZE_T out_size, PSIZE_T return_size);
typedef HRESULT (STDAPICALLTYPE *PFN_pawnio_close)(HANDLE handle);

CpuVendor g_cpuVendor = CpuVendor::Unknown;
HMODULE g_hPawnDll = NULL;
HANDLE g_hPawnIO = NULL;
PFN_pawnio_open g_pfnPawnOpen = NULL;
PFN_pawnio_load g_pfnPawnLoad = NULL;
PFN_pawnio_execute g_pfnPawnExec = NULL;
PFN_pawnio_close g_pfnPawnClose = NULL;
bool g_pawnIoReady = false;
int g_intelTjMax = 100;
SIZE_T g_msrArgCount = 1;
std::wstring g_cpuBrandStr = L"Unknown CPU";

std::vector<CoreThermalInfo> g_cpuCores;
int g_hotspotCoreIdx = -1;
std::wstring g_hotspotCoreLabel = L"";
double g_hotspotTempC = 0.0;

void DetectCpuInfo() {
    int regs[4] = { 0 };
    __cpuid(regs, 0);
    char vendor[13] = { 0 };
    memcpy(vendor + 0, &regs[1], 4);
    memcpy(vendor + 4, &regs[3], 4);
    memcpy(vendor + 8, &regs[2], 4);
    if (strcmp(vendor, "GenuineIntel") == 0) g_cpuVendor = CpuVendor::Intel;
    else if (strcmp(vendor, "AuthenticAMD") == 0) g_cpuVendor = CpuVendor::AMD;
    else g_cpuVendor = CpuVendor::Unknown;

    __cpuid(regs, 0x80000000);
    if ((unsigned int)regs[0] >= 0x80000004) {
        char brand[49] = { 0 };
        __cpuid((int*)(brand + 0),  0x80000002);
        __cpuid((int*)(brand + 16), 0x80000003);
        __cpuid((int*)(brand + 32), 0x80000004);
        std::string b(brand);
        size_t first = b.find_first_not_of(' ');
        if (first != std::string::npos) b = b.substr(first);
        g_cpuBrandStr = std::wstring(b.begin(), b.end());
    }
}

std::wstring ClassifyIntelCoreHybridType(DWORD_PTR mask) {
    HANDLE hThread = GetCurrentThread();
    DWORD_PTR prevMask = SetThreadAffinityMask(hThread, mask);
    if (prevMask == 0) return L"Core";

    int maxLeaf[4] = { 0 };
    __cpuid(maxLeaf, 0);
    std::wstring label = L"Core";
    if (maxLeaf[0] >= 0x1A) {
        int hybridRegs[4] = { 0 };
        __cpuidex(hybridRegs, 0x1A, 0);
        unsigned int coreType = ((unsigned int)hybridRegs[0] >> 24) & 0xFF;
        if (coreType == 0x40) label = L"P-Core";
        else if (coreType == 0x20) label = L"E-Core";
    }
    SetThreadAffinityMask(hThread, prevMask);
    return label;
}

void DiscoverCpuCoreTopology() {
    g_cpuCores.clear();
    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, NULL, &len);
    if (len == 0) return;

    std::vector<BYTE> buf(len);
    if (!GetLogicalProcessorInformationEx(RelationProcessorCore, reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data()), &len)) {
        return;
    }

    int idx = 0;
    BYTE* ptr = buf.data();
    BYTE* end = buf.data() + len;
    while (ptr < end) {
        auto info = reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(ptr);
        if (info->Relationship == RelationProcessorCore && info->Processor.GroupCount > 0) {
            KAFFINITY groupMask = info->Processor.GroupMask[0].Mask;
            DWORD_PTR firstThreadMask = groupMask & (~groupMask + 1);
            if (firstThreadMask != 0) {
                CoreThermalInfo c;
                c.coreIndex = idx++;
                c.affinityMask = firstThreadMask;
                c.coreType = (g_cpuVendor == CpuVendor::Intel) ? ClassifyIntelCoreHybridType(firstThreadMask) : L"Core";
                g_cpuCores.push_back(c);
            }
        }
        ptr += info->Size;
    }
}

bool PawnIoReadIntelMsr(ULONG msrIndex, ULONG64& outValue) {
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

bool PawnIoReadAmdSmuReg(ULONG smnAddr, ULONG& outRegVal) {
    if (!g_hPawnIO || !g_pfnPawnExec) return false;
    ULONG64 inVal[1] = { smnAddr };
    ULONG64 outBuf[2] = { 0, 0 };
    SIZE_T retSize = 0;
    HRESULT hr = g_pfnPawnExec(g_hPawnIO, "ioctl_read_smu_register", inVal, 1, outBuf, 1, &retSize);
    if (SUCCEEDED(hr) && retSize >= 1) {
        outRegVal = (ULONG)(outBuf[0] & 0xFFFFFFFFULL);
        return true;
    }
    return false;
}

bool LoadPawnModuleFile(const std::wstring& fileName) {
    std::wstring binPath = GetExeDirectory() + L"\\" + fileName;
    std::ifstream file(binPath.c_str(), std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    if (size <= 0) return false;
    std::vector<UCHAR> binData((size_t)size);
    if (!file.read(reinterpret_cast<char*>(binData.data()), size)) return false;
    return SUCCEEDED(g_pfnPawnLoad(g_hPawnIO, binData.data(), binData.size()));
}

bool InitPawnIoCpuTelemetry() {
    DetectCpuInfo();
    DiscoverCpuCoreTopology();
    if (g_cpuVendor == CpuVendor::Unknown) return false;

    g_hPawnDll = LoadLibraryW(L"PawnIOLib.dll");
    if (!g_hPawnDll) g_hPawnDll = LoadLibraryW(L"C:\\Program Files\\PawnIO\\PawnIOLib.dll");
    if (!g_hPawnDll) return false;

    g_pfnPawnOpen  = (PFN_pawnio_open)GetProcAddress(g_hPawnDll, "pawnio_open");
    g_pfnPawnLoad  = (PFN_pawnio_load)GetProcAddress(g_hPawnDll, "pawnio_load");
    g_pfnPawnExec  = (PFN_pawnio_execute)GetProcAddress(g_hPawnDll, "pawnio_execute");
    g_pfnPawnClose = (PFN_pawnio_close)GetProcAddress(g_hPawnDll, "pawnio_close");

    if (!g_pfnPawnOpen || !g_pfnPawnLoad || !g_pfnPawnExec) return false;
    if (FAILED(g_pfnPawnOpen(&g_hPawnIO)) || !g_hPawnIO) return false;

    if (g_cpuVendor == CpuVendor::Intel) {
        if (!LoadPawnModuleFile(L"IntelMSR.bin")) return false;
        ULONG64 outBuf[4] = { 0, 0, 0, 0 };
        SIZE_T retSize = 0;
        ULONG64 inA[1] = { 0x19C };
        HRESULT hrExec = g_pfnPawnExec(g_hPawnIO, "ioctl_read_msr", inA, 1, outBuf, 1, &retSize);
        if (SUCCEEDED(hrExec) && retSize >= 1) g_msrArgCount = 1;
        else {
            ULONG64 inB[2] = { 0, 0x19C };
            hrExec = g_pfnPawnExec(g_hPawnIO, "ioctl_read_msr", inB, 2, outBuf, 1, &retSize);
            if (SUCCEEDED(hrExec) && retSize >= 1) g_msrArgCount = 2;
            else {
                ULONG64 inC[2] = { 0x19C, 0 };
                hrExec = g_pfnPawnExec(g_hPawnIO, "ioctl_read_msr", inC, 2, outBuf, 2, &retSize);
                if (SUCCEEDED(hrExec) && retSize >= 1) g_msrArgCount = 3;
            }
        }
        if (FAILED(hrExec) || retSize == 0) return false;

        ULONG64 targetMsr = 0;
        if (PawnIoReadIntelMsr(0x1A2, targetMsr)) {
            int tj = (int)((targetMsr >> 16) & 0xFF);
            if (tj > 50 && tj <= 130) g_intelTjMax = tj;
        }
        if (outBuf[0] & (1ULL << 31)) {
            g_pawnIoReady = true;
            return true;
        }
    } else if (g_cpuVendor == CpuVendor::AMD) {
        if (!LoadPawnModuleFile(L"RyzenSMU.bin")) return false;
        ULONG rawTemp = 0;
        if (PawnIoReadAmdSmuReg(0x00059800, rawTemp) && rawTemp != 0 && rawTemp != 0xFFFFFFFF) {
            g_pawnIoReady = true;
            return true;
        }
    }
    return false;
}

bool ReadCpuTempPawnIo(double& outPkgTemp) {
    if (!g_pawnIoReady) return false;

    if (g_cpuVendor == CpuVendor::Intel) {
        bool anyCoreOk = false;
        double maxCoreT = -999.0;
        int hotIdx = -1;
        std::wstring hotLabel;

        HANDLE hThread = GetCurrentThread();
        for (auto& core : g_cpuCores) {
            DWORD_PTR prevMask = SetThreadAffinityMask(hThread, core.affinityMask);
            if (prevMask != 0) {
                ULONG64 coreMsr = 0;
                if (PawnIoReadIntelMsr(0x19C, coreMsr) && (coreMsr & (1ULL << 31))) {
                    int delta = (int)((coreMsr >> 16) & 0x7F);
                    double tempC = (double)(g_intelTjMax - delta);
                    if (tempC > 0.0 && tempC < 130.0) {
                        core.currentC = tempC;
                        if (tempC > core.maxC) core.maxC = tempC;
                        core.online = true;
                        anyCoreOk = true;
                        if (tempC > maxCoreT) {
                            maxCoreT = tempC;
                            hotIdx = core.coreIndex;
                            hotLabel = core.coreType + L" #" + std::to_wstring(core.coreIndex);
                        }
                    }
                }
                SetThreadAffinityMask(hThread, prevMask);
            }
        }

        ULONG64 pkgMsr = 0;
        double pkgTemp = 0.0;
        if (PawnIoReadIntelMsr(0x1B1, pkgMsr) && (pkgMsr & (1ULL << 31))) {
            int delta = (int)((pkgMsr >> 16) & 0x7F);
            double t = (double)(g_intelTjMax - delta);
            if (t > 0.0 && t < 130.0) pkgTemp = t;
        }
        if (pkgTemp <= 0.0 && anyCoreOk) pkgTemp = maxCoreT;

        if (anyCoreOk) {
            g_hotspotCoreIdx = hotIdx;
            g_hotspotCoreLabel = hotLabel;
            g_hotspotTempC = maxCoreT;
        }
        if (pkgTemp > 0.0) {
            outPkgTemp = pkgTemp;
            return true;
        }
    } else if (g_cpuVendor == CpuVendor::AMD) {
        ULONG rawTemp = 0;
        if (PawnIoReadAmdSmuReg(0x00059800, rawTemp) && rawTemp != 0 && rawTemp != 0xFFFFFFFF) {
            double tctlC = ((rawTemp >> 21) & 0x7FF) * 0.125;
            if (rawTemp & (1U << 19)) tctlC -= 49.0;
            if (tctlC > 0.0 && tctlC < 130.0) {
                const ULONG ccdAddrs[2] = { 0x00059954, 0x00059958 };
                double maxCcd = tctlC;
                int hotCcd = 0;
                for (int c = 0; c < 2; ++c) {
                    ULONG ccdRaw = 0;
                    if (PawnIoReadAmdSmuReg(ccdAddrs[c], ccdRaw) && (ccdRaw & (1U << 11))) {
                        double ccdTemp = (ccdRaw & 0x7FF) * 0.125 - 49.0;
                        if (ccdTemp > 0.0 && ccdTemp < 130.0) {
                            if ((size_t)c < g_cpuCores.size()) {
                                g_cpuCores[c].coreType = L"CCD";
                                g_cpuCores[c].currentC = ccdTemp;
                                if (ccdTemp > g_cpuCores[c].maxC) g_cpuCores[c].maxC = ccdTemp;
                                g_cpuCores[c].online = true;
                            }
                            if (ccdTemp > maxCcd) {
                                maxCcd = ccdTemp;
                                hotCcd = c;
                            }
                        }
                    }
                }
                g_hotspotCoreIdx = hotCcd;
                g_hotspotCoreLabel = L"CCD #" + std::to_wstring(hotCcd);
                g_hotspotTempC = maxCcd;
                outPkgTemp = tctlC;
                return true;
            }
        }
    }
    return false;
}

void ShutdownPawnIo() {
    if (g_hPawnIO && g_pfnPawnClose) { g_pfnPawnClose(g_hPawnIO); g_hPawnIO = NULL; }
    if (g_hPawnDll) { FreeLibrary(g_hPawnDll); g_hPawnDll = NULL; }
    g_pawnIoReady = false;
}

// ============================================================================
// Dynamic GPU Discovery (DXGI), AMD ADL & NVIDIA NVML
// ============================================================================
struct GpuSlot {
    std::wstring name;
    std::wstring fullName;
    UINT vendorId = 0;
    int loadPct = 0;
};

std::vector<GpuSlot> g_gpus;

void DiscoverSystemGpus() {
    g_gpus.clear();
    IDXGIFactory* pFactory = NULL;
    if (SUCCEEDED(CreateDXGIFactory(__uuidof(IDXGIFactory), (void**)&pFactory)) && pFactory) {
        IDXGIAdapter* pAdapter = NULL;
        for (UINT i = 0; pFactory->EnumAdapters(i, &pAdapter) != DXGI_ERROR_NOT_FOUND; ++i) {
            DXGI_ADAPTER_DESC desc;
            if (SUCCEEDED(pAdapter->GetDesc(&desc))) {
                if (desc.VendorId != 0x1414) {
                    std::wstring fullDesc(desc.Description);
                    std::wstring rawName = fullDesc;
                    size_t pos;
                    if ((pos = rawName.find(L"Intel(R) ")) != std::wstring::npos) rawName.erase(pos, 9);
                    if ((pos = rawName.find(L"NVIDIA ")) != std::wstring::npos) rawName.erase(pos, 7);
                    if ((pos = rawName.find(L" Graphics")) != std::wstring::npos) rawName.erase(pos, 9);
                    if ((pos = rawName.find(L"AMD ")) != std::wstring::npos) rawName.erase(pos, 4);
                    if ((pos = rawName.find(L" Series")) != std::wstring::npos) rawName.erase(pos, 7);
                    if (rawName.length() > 20) rawName = rawName.substr(0, 20);

                    GpuSlot slot;
                    slot.name = rawName + L" (GPU " + std::to_wstring(g_gpus.size()) + L"):";
                    slot.fullName = fullDesc;
                    slot.vendorId = desc.VendorId;
                    g_gpus.push_back(slot);
                }
            }
            pAdapter->Release();
            if (g_gpus.size() >= 2) break;
        }
        pFactory->Release();
    }
    if (g_gpus.empty()) {
        g_gpus.push_back({ L"Integrated GPU (0):", L"Integrated GPU", 0x8086, 0 });
        g_gpus.push_back({ L"Discrete GPU (1):", L"Discrete GPU", 0x1002, 0 });
    }
}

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

typedef int (*PFN_nvmlInit_v2)();
typedef int (*PFN_nvmlShutdown)();
typedef int (*PFN_nvmlDeviceGetCount_v2)(unsigned int* deviceCount);
typedef int (*PFN_nvmlDeviceGetHandleByIndex_v2)(unsigned int index, void** device);
typedef int (*PFN_nvmlDeviceGetName)(void* device, char* name, unsigned int length);
typedef int (*PFN_nvmlDeviceGetTemperature)(void* device, int sensorType, unsigned int* temp);

HMODULE g_hNvmlDll = NULL;
PFN_nvmlInit_v2 g_nvmlInit = NULL;
PFN_nvmlShutdown g_nvmlShutdown = NULL;
PFN_nvmlDeviceGetCount_v2 g_nvmlGetCount = NULL;
PFN_nvmlDeviceGetHandleByIndex_v2 g_nvmlGetHandle = NULL;
PFN_nvmlDeviceGetName g_nvmlGetName = NULL;
PFN_nvmlDeviceGetTemperature g_nvmlGetTemp = NULL;
void* g_nvmlDevice = NULL;

enum class GpuThermBackend { None, AMD_ADL, NVIDIA_NVML };
GpuThermBackend g_gpuBackend = GpuThermBackend::None;
UINT g_discreteGpuVendor = 0;
std::wstring g_discreteGpuShortName = L"Discrete GPU";

void* __stdcall AdlMainMemoryAlloc(int iSize) { return malloc(iSize); }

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
        FreeLibrary(g_hAdlDll); g_hAdlDll = NULL; return false;
    }
    if (g_AdlCreate(AdlMainMemoryAlloc, 1) != ADL_OK) {
        FreeLibrary(g_hAdlDll); g_hAdlDll = NULL; return false;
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
                        wchar_t wName[ADL_MAX_PATH] = {};
                        MultiByteToWideChar(CP_ACP, 0, infos[i].strAdapterName, -1, wName, ADL_MAX_PATH);
                        std::wstring s(wName);
                        size_t p;
                        if ((p = s.find(L"AMD ")) != std::wstring::npos) s.erase(p, 4);
                        if ((p = s.find(L" Series")) != std::wstring::npos) s.erase(p, 7);
                        if (!s.empty()) g_discreteGpuShortName = s.substr(0, 20);
                        g_gpuBackend = GpuThermBackend::AMD_ADL;
                        g_discreteGpuVendor = 0x1002;
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool InitNvidiaNvml() {
    g_hNvmlDll = LoadLibraryW(L"nvml.dll");
    if (!g_hNvmlDll) g_hNvmlDll = LoadLibraryW(L"C:\\Program Files\\NVIDIA Corporation\\NVSMI\\nvml.dll");
    if (!g_hNvmlDll) return false;

    g_nvmlInit     = (PFN_nvmlInit_v2)GetProcAddress(g_hNvmlDll, "nvmlInit_v2");
    g_nvmlShutdown = (PFN_nvmlShutdown)GetProcAddress(g_hNvmlDll, "nvmlShutdown");
    g_nvmlGetCount = (PFN_nvmlDeviceGetCount_v2)GetProcAddress(g_hNvmlDll, "nvmlDeviceGetCount_v2");
    g_nvmlGetHandle= (PFN_nvmlDeviceGetHandleByIndex_v2)GetProcAddress(g_hNvmlDll, "nvmlDeviceGetHandleByIndex_v2");
    g_nvmlGetName  = (PFN_nvmlDeviceGetName)GetProcAddress(g_hNvmlDll, "nvmlDeviceGetName");
    g_nvmlGetTemp  = (PFN_nvmlDeviceGetTemperature)GetProcAddress(g_hNvmlDll, "nvmlDeviceGetTemperature");

    if (!g_nvmlInit || !g_nvmlGetCount || !g_nvmlGetHandle || !g_nvmlGetTemp) {
        FreeLibrary(g_hNvmlDll); g_hNvmlDll = NULL; return false;
    }
    if (g_nvmlInit() != 0) {
        FreeLibrary(g_hNvmlDll); g_hNvmlDll = NULL; return false;
    }

    unsigned int count = 0;
    if (g_nvmlGetCount(&count) == 0 && count > 0) {
        if (g_nvmlGetHandle(0, &g_nvmlDevice) == 0 && g_nvmlDevice) {
            unsigned int tempC = 0;
            if (g_nvmlGetTemp(g_nvmlDevice, 0, &tempC) == 0 && tempC > 0) {
                char nameBuf[96] = {};
                if (g_nvmlGetName && g_nvmlGetName(g_nvmlDevice, nameBuf, sizeof(nameBuf)) == 0) {
                    std::string s(nameBuf);
                    size_t p = s.find("NVIDIA ");
                    if (p != std::string::npos) s.erase(p, 7);
                    if (!s.empty()) g_discreteGpuShortName = std::wstring(s.begin(), s.end()).substr(0, 20);
                }
                g_gpuBackend = GpuThermBackend::NVIDIA_NVML;
                g_discreteGpuVendor = 0x10DE;
                return true;
            }
        }
    }
    return false;
}

void InitGpuThermTelemetry() {
    if (InitAmdAdl()) return;
    if (InitNvidiaNvml()) return;
}

bool ReadDiscreteGpuTemp(double& outTemp) {
    if (g_gpuBackend == GpuThermBackend::AMD_ADL && g_amdAdapterIndex >= 0 && g_AdlTempGet) {
        ADLTemperature temp = { sizeof(ADLTemperature), 0 };
        if (g_AdlTempGet(g_amdAdapterIndex, 0, &temp) == ADL_OK && temp.iTemperature > 0) {
            outTemp = temp.iTemperature / 1000.0;
            return true;
        }
    } else if (g_gpuBackend == GpuThermBackend::NVIDIA_NVML && g_nvmlDevice && g_nvmlGetTemp) {
        unsigned int tempC = 0;
        if (g_nvmlGetTemp(g_nvmlDevice, 0, &tempC) == 0 && tempC > 0) {
            outTemp = (double)tempC;
            return true;
        }
    }
    return false;
}

void ShutdownGpuTelemetry() {
    if (g_AdlDestroy) g_AdlDestroy();
    if (g_hAdlDll) { FreeLibrary(g_hAdlDll); g_hAdlDll = NULL; }
    if (g_nvmlShutdown) g_nvmlShutdown();
    if (g_hNvmlDll) { FreeLibrary(g_hNvmlDll); g_hNvmlDll = NULL; }
}

// ============================================================================
// Multi-Drive NVMe / Storage S.M.A.R.T. Native Temperature (GENERIC_READ IOCTL)
// ============================================================================
#ifndef IOCTL_STORAGE_QUERY_PROPERTY
#define IOCTL_STORAGE_QUERY_PROPERTY CTL_CODE(IOCTL_STORAGE_BASE, 0x0500, METHOD_BUFFERED, FILE_ANY_ACCESS)
#endif

struct WheaStorageQuery {
    DWORD PropertyId;
    DWORD QueryType;
    BYTE AdditionalParameters[1];
};

struct WheaTempInfo {
    WORD Index;
    SHORT Temperature;
    SHORT OverThreshold;
    SHORT UnderThreshold;
    BOOLEAN OverThresholdChangable;
    BOOLEAN UnderThresholdChangable;
    BOOLEAN EventGenerated;
    BYTE Reserved0;
    DWORD Reserved1;
};

struct WheaStorageTempData {
    DWORD Version;
    DWORD Size;
    SHORT CriticalTemperature;
    SHORT WarningTemperature;
    WORD InfoCount;
    BYTE Reserved0[2];
    DWORD Reserved1[2];
    WheaTempInfo TemperatureInfo[1];
};

struct StorageDeviceDescriptorLocal {
    DWORD Version;
    DWORD Size;
    BYTE DeviceType;
    BYTE DeviceTypeModifier;
    BOOLEAN RemovableMedia;
    BOOLEAN CommandQueueing;
    DWORD VendorIdOffset;
    DWORD ProductIdOffset;
    DWORD ProductRevisionOffset;
    DWORD SerialNumberOffset;
    DWORD BusType;
    DWORD RawPropertiesLength;
    BYTE RawDeviceProperties[1];
};

struct DriveThermalEntry {
    int driveIndex = 0;
    std::wstring modelName;
    double currentC = 0.0;
    double maxC = 0.0;
    bool online = false;
};

std::vector<DriveThermalEntry> g_nvmeDrives;

void PollAllStorageDrives() {
    for (int idx = 0; idx < 8; ++idx) {
        wchar_t devPath[64];
        swprintf_s(devPath, L"\\\\.\\PhysicalDrive%d", idx);
        HANDLE hDev = CreateFileW(devPath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (hDev == INVALID_HANDLE_VALUE) continue;

        WheaStorageQuery tQuery = {};
        tQuery.PropertyId = 54;
        tQuery.QueryType  = 0;

        BYTE outBuf[1024] = {};
        DWORD bytesRet = 0;
        if (DeviceIoControl(hDev, IOCTL_STORAGE_QUERY_PROPERTY, &tQuery, sizeof(tQuery), outBuf, sizeof(outBuf), &bytesRet, NULL)) {
            auto pData = reinterpret_cast<WheaStorageTempData*>(outBuf);
            if (pData->InfoCount > 0) {
                SHORT t = pData->TemperatureInfo[0].Temperature;
                if (t > 0 && t < 120) {
                    std::wstring model = L"Disk " + std::to_wstring(idx);
                    WheaStorageQuery dQuery = {};
                    dQuery.PropertyId = 0;
                    dQuery.QueryType  = 0;
                    BYTE descBuf[1024] = {};
                    DWORD descRet = 0;
                    if (DeviceIoControl(hDev, IOCTL_STORAGE_QUERY_PROPERTY, &dQuery, sizeof(dQuery), descBuf, sizeof(descBuf), &descRet, NULL)) {
                        auto pDesc = reinterpret_cast<StorageDeviceDescriptorLocal*>(descBuf);
                        if (pDesc->ProductIdOffset > 0 && pDesc->ProductIdOffset < descRet) {
                            std::string prod(reinterpret_cast<char*>(descBuf + pDesc->ProductIdOffset));
                            while (!prod.empty() && prod.back() == ' ') prod.pop_back();
                            if (!prod.empty()) model = std::wstring(prod.begin(), prod.end());
                        }
                    }

                    bool updated = false;
                    for (auto& d : g_nvmeDrives) {
                        if (d.driveIndex == idx) {
                            d.currentC = (double)t;
                            if ((double)t > d.maxC) d.maxC = (double)t;
                            d.online = true;
                            updated = true;
                            break;
                        }
                    }
                    if (!updated) {
                        g_nvmeDrives.push_back({ idx, model, (double)t, (double)t, true });
                    }
                }
            }
        }
        CloseHandle(hDev);
    }
}

// ============================================================================
// PCIe Device Resolver + AER Status & Link Speed/Width Diagnostics
// ============================================================================
struct WheaDeviceInfo {
    std::wstring venDevTag;
    std::wstring friendlyName;
    std::wstring aerSummary;
    std::wstring linkInfo;
};

std::wstring ToUpperW(const std::wstring& s) {
    std::wstring out = s;
    for (wchar_t& c : out) c = (wchar_t)towupper(c);
    return out;
}

std::wstring UnescapeXmlEntities(std::wstring s) {
    size_t pos = 0;
    while ((pos = s.find(L"&amp;", pos)) != std::wstring::npos) {
        s.replace(pos, 5, L"&");
        pos += 1;
    }
    return s;
}

bool IsWheaDeviceIgnored(const std::wstring& venDevUpper) {
    if (venDevUpper.empty()) return false;
    if (venDevUpper == L"VEN_1002&DEV_AAE0") return true;

    std::ifstream f("C:\\tmp\\whea_ignore.txt");
    if (f.is_open()) {
        std::string line;
        while (std::getline(f, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' ')) line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            std::wstring wline(line.begin(), line.end());
            if (ToUpperW(wline) == venDevUpper) return true;
        }
    }
    return false;
}

void AddDeviceToIgnoreList(const std::wstring& venDevUpper, const std::wstring& friendlyName) {
    if (venDevUpper.empty() || IsWheaDeviceIgnored(venDevUpper)) return;
    CreateDirectoryW(L"C:\\tmp", NULL);
    std::ofstream f("C:\\tmp\\whea_ignore.txt", std::ios::app | std::ios::binary);
    if (f.is_open()) {
        std::string tag(venDevUpper.begin(), venDevUpper.end());
        std::string comment(friendlyName.begin(), friendlyName.end());
        if (!comment.empty()) f << "# " << comment << "\r\n";
        f << tag << "\r\n";
    }
}

std::wstring ExtractXmlTagValue(const std::wstring& xml, const std::wstring& dataName) {
    std::wstring needle = L"Name=\"" + dataName + L"\">";
    size_t p1 = xml.find(needle);
    if (p1 == std::wstring::npos) return L"";
    p1 += needle.length();
    size_t p2 = xml.find(L"</Data>", p1);
    if (p2 == std::wstring::npos) return L"";
    return xml.substr(p1, p2 - p1);
}

std::wstring DecodeAerStatusMask(const std::wstring& hexStr) {
    if (hexStr.empty()) return L"AER: Corrected PCIe Bus Error";
    unsigned long mask = 0;
    try {
        mask = std::stoul(hexStr, nullptr, 16);
    } catch (...) {
        return L"AER Status: " + hexStr;
    }
    if (mask == 0) return L"AER: 0x00000000 (Link Recovery)";
    std::wstring parts;
    if (mask & (1UL << 0))  parts += L"Receiver Error, ";
    if (mask & (1UL << 6))  parts += L"Bad TLP, ";
    if (mask & (1UL << 7))  parts += L"Bad DLLP, ";
    if (mask & (1UL << 8))  parts += L"Replay Rollover, ";
    if (mask & (1UL << 12)) parts += L"Replay Timer Timeout, ";
    if (mask & (1UL << 13)) parts += L"Advisory Non-Fatal, ";
    if (!parts.empty()) {
        parts.pop_back(); parts.pop_back();
        return L"AER (" + hexStr + L"): " + parts;
    }
    return L"AER Status Mask: " + hexStr;
}

void LookupPciRegistryDetails(const std::wstring& venDevUpper, std::wstring& outName, std::wstring& outLink) {
    HKEY hPciRoot = NULL;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Enum\\PCI", 0, KEY_READ, &hPciRoot) != ERROR_SUCCESS) return;

    wchar_t devKeyName[256];
    DWORD devIdx = 0;
    DWORD devNameLen = 256;

    while (RegEnumKeyExW(hPciRoot, devIdx++, devKeyName, &devNameLen, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
        std::wstring keyUpper = ToUpperW(devKeyName);
        if (keyUpper.find(venDevUpper) != std::wstring::npos) {
            HKEY hDevKey = NULL;
            if (RegOpenKeyExW(hPciRoot, devKeyName, 0, KEY_READ, &hDevKey) == ERROR_SUCCESS) {
                wchar_t instName[256];
                DWORD instLen = 256;
                if (RegEnumKeyExW(hDevKey, 0, instName, &instLen, NULL, NULL, NULL, NULL) == ERROR_SUCCESS) {
                    HKEY hInstKey = NULL;
                    if (RegOpenKeyExW(hDevKey, instName, 0, KEY_READ, &hInstKey) == ERROR_SUCCESS) {
                        wchar_t descBuf[512] = {};
                        DWORD descSize = sizeof(descBuf);
                        if (RegQueryValueExW(hInstKey, L"FriendlyName", NULL, NULL, reinterpret_cast<LPBYTE>(descBuf), &descSize) != ERROR_SUCCESS) {
                            descSize = sizeof(descBuf);
                            RegQueryValueExW(hInstKey, L"DeviceDesc", NULL, NULL, reinterpret_cast<LPBYTE>(descBuf), &descSize);
                        }
                        if (descBuf[0] != L'\0') {
                            std::wstring raw(descBuf);
                            size_t semi = raw.find_last_of(L';');
                            outName = (semi != std::wstring::npos) ? raw.substr(semi + 1) : raw;
                        }

                        HKEY hPropKey = NULL;
                        if (RegOpenKeyExW(hInstKey, L"Properties\\{83da6326-97a6-4088-9453-a1923f573b29}\\0009", 0, KEY_READ, &hPropKey) == ERROR_SUCCESS) {
                            DWORD linkVal = 0, sz = sizeof(DWORD);
                            if (RegQueryValueExW(hPropKey, NULL, NULL, NULL, reinterpret_cast<LPBYTE>(&linkVal), &sz) == ERROR_SUCCESS && linkVal > 0) {
                                outLink = L"PCIe x" + std::to_wstring(linkVal);
                            }
                            RegCloseKey(hPropKey);
                        }
                        RegCloseKey(hInstKey);
                    }
                }
                RegCloseKey(hDevKey);
            }
            if (!outName.empty()) break;
        }
        devNameLen = 256;
    }
    RegCloseKey(hPciRoot);
}

WheaDeviceInfo ExtractWheaPciDevice(const std::wstring& rawXml) {
    WheaDeviceInfo info;
    std::wstring cleanXml = UnescapeXmlEntities(rawXml);
    std::wstring xmlUpper = ToUpperW(cleanXml);

    size_t vPos = xmlUpper.find(L"VEN_");
    if (vPos != std::wstring::npos && vPos + 17 <= xmlUpper.length()) {
        std::wstring candidate = xmlUpper.substr(vPos, 17);
        if (candidate.substr(8, 5) == L"&DEV_") {
            info.venDevTag = candidate;
            LookupPciRegistryDetails(candidate, info.friendlyName, info.linkInfo);
        }
    }

    std::wstring aerHex = ExtractXmlTagValue(cleanXml, L"ErrorStatus");
    if (aerHex.empty()) aerHex = ExtractXmlTagValue(cleanXml, L"CorrectableErrorStatus");
    info.aerSummary = DecodeAerStatusMask(aerHex);
    return info;
}

// ============================================================================
// System Compliance & SHA-256 Evidence Hashing
// ============================================================================
struct ComplianceSnapshot {
    std::wstring boardVendor = L"Unknown";
    std::wstring boardProduct = L"Unknown";
    std::wstring biosVersion = L"Unknown";
    std::wstring osBuild = L"Windows 10/11 x64";
    std::wstring secureBootStatus = L"Unknown";
    std::wstring uptimeStr = L"0h 0m";
};

ComplianceSnapshot CollectComplianceInfo() {
    ComplianceSnapshot c;
    HKEY hBios = NULL;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ, &hBios) == ERROR_SUCCESS) {
        wchar_t buf[256] = {};
        DWORD sz = sizeof(buf);
        if (RegQueryValueExW(hBios, L"BaseBoardManufacturer", NULL, NULL, reinterpret_cast<LPBYTE>(buf), &sz) == ERROR_SUCCESS) c.boardVendor = buf;
        sz = sizeof(buf);
        if (RegQueryValueExW(hBios, L"BaseBoardProduct", NULL, NULL, reinterpret_cast<LPBYTE>(buf), &sz) == ERROR_SUCCESS) c.boardProduct = buf;
        sz = sizeof(buf);
        if (RegQueryValueExW(hBios, L"BIOSVersion", NULL, NULL, reinterpret_cast<LPBYTE>(buf), &sz) == ERROR_SUCCESS) c.biosVersion = buf;
        RegCloseKey(hBios);
    }

    HKEY hVer = NULL;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0, KEY_READ, &hVer) == ERROR_SUCCESS) {
        wchar_t prod[128] = {}, disp[64] = {}, bld[64] = {};
        DWORD sz = sizeof(prod);
        RegQueryValueExW(hVer, L"ProductName", NULL, NULL, reinterpret_cast<LPBYTE>(prod), &sz);
        sz = sizeof(disp);
        RegQueryValueExW(hVer, L"DisplayVersion", NULL, NULL, reinterpret_cast<LPBYTE>(disp), &sz);
        sz = sizeof(bld);
        RegQueryValueExW(hVer, L"CurrentBuildNumber", NULL, NULL, reinterpret_cast<LPBYTE>(bld), &sz);
        c.osBuild = std::wstring(prod) + L" (" + disp + L" / Build " + bld + L")";
        RegCloseKey(hVer);
    }

    HKEY hSb = NULL;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\SecureBoot\\State", 0, KEY_READ, &hSb) == ERROR_SUCCESS) {
        DWORD val = 0, sz = sizeof(DWORD);
        if (RegQueryValueExW(hSb, L"UEFISecureBootEnabled", NULL, NULL, reinterpret_cast<LPBYTE>(&val), &sz) == ERROR_SUCCESS) {
            c.secureBootStatus = (val == 1) ? L"Enabled (Compliant)" : L"Disabled";
        }
        RegCloseKey(hSb);
    }

    ULONGLONG upSec = GetTickCount64() / 1000ULL;
    ULONGLONG days = upSec / 86400ULL;
    ULONGLONG hrs  = (upSec % 86400ULL) / 3600ULL;
    ULONGLONG mins = (upSec % 3600ULL) / 60ULL;
    wchar_t upBuf[64];
    swprintf_s(upBuf, L"%llud %lluh %llum", days, hrs, mins);
    c.uptimeStr = upBuf;
    return c;
}

std::wstring ComputeSha256Hex(const std::string& utf8Data) {
    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_HASH_HANDLE hHash = NULL;
    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0) != 0) return L"UNAVAILABLE";
    DWORD hashLen = 0, cbData = 0;
    BCryptGetProperty(hAlg, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&hashLen), sizeof(DWORD), &cbData, 0);
    std::vector<BYTE> hash(hashLen, 0);
    if (BCryptCreateHash(hAlg, &hHash, NULL, 0, NULL, 0, 0) == 0) {
        BCryptHashData(hHash, reinterpret_cast<PUCHAR>(const_cast<char*>(utf8Data.data())), (ULONG)utf8Data.size(), 0);
        BCryptFinishHash(hHash, hash.data(), hashLen, 0);
        BCryptDestroyHash(hHash);
    }
    BCryptCloseAlgorithmProvider(hAlg, 0);

    wchar_t hex[128] = {};
    for (DWORD i = 0; i < hashLen && i < 32; ++i) {
        swprintf_s(hex + (i * 2), 3, L"%02x", hash[i]);
    }
    return hex;
}

// ============================================================================
// UI, OSD Mode, CSV Recorder, System Tray & Monitor Constants
// ============================================================================
#define ID_BTN_LOG       101
#define ID_BTN_ZERAR     102
#define ID_BTN_LANG      103
#define ID_BTN_EXPORT    104
#define ID_TIMER         201
#define WM_TRAYICON      (WM_USER + 1)
#define ID_TRAY_SHOW     301
#define ID_TRAY_OSD      302
#define ID_TRAY_CSV      303
#define ID_TRAY_CLEAR    304
#define ID_TRAY_IGNORE   305
#define ID_TRAY_EXPORT   306
#define ID_TRAY_TESTFLEET 307
#define ID_TRAY_CONFIG   308
#define ID_TRAY_RELOAD   309
#define ID_TRAY_LOG      310
#define ID_TRAY_EXIT     311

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
    const wchar_t* cpuThermIntel;
    const wchar_t* cpuThermAmd;
    const wchar_t* gpuThermAdlFmt;
    const wchar_t* gpuThermNvmlFmt;
    const wchar_t* statsFmt;
    const wchar_t* statsEmpty;
    const wchar_t* nvmeSingleFmt;
    const wchar_t* nvmeMultiFmt;
    const wchar_t* nvmeNa;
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
    const wchar_t* btnExport;
    const wchar_t* btnLang;
    const wchar_t* wheaClearedFmt;
    const wchar_t* critClearedSub;
    const wchar_t* wheaEventDevFmt;
    const wchar_t* wheaEventFallbackFmt;
    const wchar_t* critEventFmt;
    const wchar_t* logCreatedMsg;
    const wchar_t* trayShowHide;
    const wchar_t* trayOsdToggle;
    const wchar_t* trayCsvToggle;
    const wchar_t* trayClear;
    const wchar_t* trayIgnoreDevFmt;
    const wchar_t* trayExport;
    const wchar_t* trayTestFleet;
    const wchar_t* trayConfig;
    const wchar_t* trayReload;
    const wchar_t* trayLog;
    const wchar_t* trayExit;
    const wchar_t* trayBalloonWheaTitle;
    const wchar_t* trayBalloonTempTitle;
};

const LangPack LANG_PT = {
    L"WheaSentinel — Telemetria, Compliance & Fleet (v2.0.0)",
    L"MONITOR DE DESEMPENHO",
    L"Sensores: Kernel + GPU",
    L"Sensores: Parcial",
    L"CPU Intel MSR",
    L"CPU AMD SMU",
    L"Termômetro %s (ADL)",
    L"Termômetro %s (NVML)",
    L"Mín: %.0f°  |  Méd: %.1f°  |  Máx: %.0f°",
    L"Aguardando driver...",
    L"SSD NVMe (%s):   %.0f °C  (Máx: %.0f °C)",
    L"SSDs NVMe (%d unidades):   Pico %.0f °C  (Máx: %.0f °C)",
    L"Armazenamento NVMe:   Sem sensor S.M.A.R.T.",
    L"ALERTA WHEA: %d erro(s) detectado(s)!",
    L"WHEA PCIe (ID 17): 0 novos erros",
    L"Barramento estável (DEV_AAE0 filtrado)",
    L"CRÍTICO: %d falha(s) no sistema!",
    L"Sistema (Críticos): 0 ocorrências",
    L"Sem falhas Kernel-Power ou BugCheck",
    L"Atualizado: %s",
    L"Iniciando...",
    L"Log",
    L"Zerar",
    L"Compliance",
    L"EN",
    L"Alertas zerados às %s",
    L"Monitoramento limpo",
    L"[%s] %s (%s)",
    L"[%s] Erro PCIe detectado (RecordId %llu)",
    L"[%s] Falha Crítica (RecordId %llu)",
    L"[INFO] Arquivo de log criado.",
    L"Mostrar / Ocultar Painel",
    L"Modo OSD Transparente (Click-Through)",
    L"Gravação Contínua CSV",
    L"Zerar Alertas",
    L"Ignorar Dispositivo (%s)",
    L"Exportar Relatório Compliance (HTML)",
    L"Testar Alerta Remoto (Webhook / Syslog)",
    L"Editar Configuração (config.ini)",
    L"Recarregar config.ini",
    L"Abrir Log de Eventos",
    L"Sair",
    L"WheaSentinel — Alerta de Barramento PCIe!",
    L"WheaSentinel — Alerta Térmico Crítico!"
};

const LangPack LANG_EN = {
    L"WheaSentinel — Telemetry, Compliance & Fleet (v2.0.0)",
    L"PERFORMANCE MONITOR",
    L"Sensors: Kernel + GPU",
    L"Sensors: Partial",
    L"CPU Intel MSR",
    L"CPU AMD SMU",
    L"%s Thermometer (ADL)",
    L"%s Thermometer (NVML)",
    L"Min: %.0f°  |  Avg: %.1f°  |  Max: %.0f°",
    L"Waiting for driver...",
    L"NVMe SSD (%s):   %.0f °C  (Max: %.0f °C)",
    L"NVMe SSDs (%d drives):   Peak %.0f °C  (Max: %.0f °C)",
    L"NVMe Storage:   No S.M.A.R.T. thermal sensor",
    L"WHEA ALERT: %d error(s) detected!",
    L"WHEA PCIe (ID 17): 0 new errors",
    L"Bus stable (DEV_AAE0 filtered)",
    L"CRITICAL: %d system failure(s)!",
    L"System (Critical): 0 occurrences",
    L"No Kernel-Power or BugCheck failures",
    L"Updated: %s",
    L"Starting...",
    L"Log",
    L"Clear",
    L"Compliance",
    L"PT",
    L"Alerts cleared at %s",
    L"Monitoring clean",
    L"[%s] %s (%s)",
    L"[%s] PCIe error detected (RecordId %llu)",
    L"[%s] Critical Failure (RecordId %llu)",
    L"[INFO] Log file created.",
    L"Show / Hide Panel",
    L"Transparent OSD Overlay (Click-Through)",
    L"Continuous CSV Telemetry Log",
    L"Clear Alerts",
    L"Ignore Device (%s)",
    L"Export Compliance Report (HTML)",
    L"Test Fleet Alert (Webhook / Syslog)",
    L"Edit Configuration (config.ini)",
    L"Reload config.ini",
    L"Open Event Log",
    L"Exit",
    L"WheaSentinel — PCIe Bus Error Detected!",
    L"WheaSentinel — Critical Thermal Alert!"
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

struct WheaHistoryRecord {
    std::wstring timestamp;
    ULONGLONG recordId = 0;
    std::wstring venDev;
    std::wstring deviceName;
    std::wstring aerInfo;
    std::wstring linkInfo;
};

bool g_gpuThermOnline = false;
int g_cpuLoad = 0;
double g_ramUsedGB = 0.0;
double g_ramTotalGB = 0.0;

TempStats g_cpuTemp;
TempStats g_gpuTemp;

ULONGLONG g_corteWheaId = 0;
ULONGLONG g_corteCritId = 0;
int g_novosWhea = 0;
int g_novosCrit = 0;

enum class StatusState { Normal, Cleared, Event };
StatusState g_wheaState = StatusState::Normal;
StatusState g_critState = StatusState::Normal;
std::wstring g_wheaTimeStr;
ULONGLONG g_wheaLastRecId = 0;
WheaDeviceInfo g_wheaLastDev;
std::vector<WheaHistoryRecord> g_sessionWheaHistory;

std::wstring g_critTimeStr;
ULONGLONG g_critLastRecId = 0;
std::wstring g_lastTickTime;
ULONGLONG g_lastCsvTickMs = 0;

PDH_HQUERY g_pdhQuery = NULL;
PDH_HCOUNTER g_gpuCounter = NULL;

ULONGLONG g_prevIdle = 0, g_prevKernel = 0, g_prevUser = 0;

HFONT g_fontBold = NULL, g_fontReg = NULL, g_fontSmall = NULL;
HWND g_hwndMain = NULL, g_btnLog = NULL, g_btnZerar = NULL, g_btnExport = NULL, g_btnLang = NULL;

NOTIFYICONDATAW g_nid = {};
HICON g_iconGreen = NULL;
HICON g_iconRed = NULL;
bool g_trayIsAlert = false;
bool g_thermalBalloonSent = false;

const wchar_t* LOG_PATH = L"C:\\tmp\\historico_erros.log";

HICON CreateStatusCircleIcon(COLORREF fillCol, COLORREF borderCol) {
    const int sz = 16;
    BITMAPV5HEADER bi = {};
    bi.bV5Size = sizeof(BITMAPV5HEADER);
    bi.bV5Width = sz;
    bi.bV5Height = -sz;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask   = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask  = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    HDC hdcScreen = GetDC(NULL);
    DWORD* pBits = NULL;
    HBITMAP hColor = CreateDIBSection(hdcScreen, reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS, reinterpret_cast<void**>(&pBits), NULL, 0);
    HBITMAP hMask = CreateBitmap(sz, sz, 1, 1, NULL);
    ReleaseDC(NULL, hdcScreen);

    if (pBits) {
        DWORD fillARGB   = 0xFF000000 | (GetRValue(fillCol) << 16) | (GetGValue(fillCol) << 8) | GetBValue(fillCol);
        DWORD borderARGB = 0xFF000000 | (GetRValue(borderCol) << 16) | (GetGValue(borderCol) << 8) | GetBValue(borderCol);
        for (int y = 0; y < sz; ++y) {
            for (int x = 0; x < sz; ++x) {
                double dx = (x + 0.5) - 8.0;
                double dy = (y + 0.5) - 8.0;
                double dist = std::sqrt(dx * dx + dy * dy);
                if (dist <= 5.8) pBits[y * sz + x] = fillARGB;
                else if (dist <= 7.2) pBits[y * sz + x] = borderARGB;
                else pBits[y * sz + x] = 0x00000000;
            }
        }
    }

    ICONINFO ii = {};
    ii.fIcon = TRUE;
    ii.hbmMask = hMask;
    ii.hbmColor = hColor;
    HICON hIcon = CreateIconIndirect(&ii);

    DeleteObject(hColor);
    DeleteObject(hMask);
    return hIcon;
}

void InitSystemTray(HWND hwnd) {
    g_iconGreen = CreateStatusCircleIcon(RGB(76, 175, 80), RGB(27, 94, 32));
    g_iconRed   = CreateStatusCircleIcon(RGB(244, 67, 54), RGB(183, 28, 28));

    g_nid.cbSize = sizeof(NOTIFYICONDATAW);
    g_nid.hWnd = hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon = g_iconGreen;
    wcscpy_s(g_nid.szTip, L"WheaSentinel — OK");
    Shell_NotifyIconW(NIM_ADD, &g_nid);
}

void UpdateSystemTray(bool alertState, const wchar_t* balloonTitle = NULL, const wchar_t* balloonBody = NULL, DWORD balloonFlags = NIIF_ERROR) {
    g_nid.hIcon = alertState ? g_iconRed : g_iconGreen;
    g_trayIsAlert = alertState;

    wchar_t tip[128];
    if (g_cpuTemp.hasValue && g_gpuTemp.hasValue) {
        if (!g_hotspotCoreLabel.empty()) {
            swprintf_s(tip, L"WheaSentinel | CPU: %.0f°C (%s: %.0f°C) | GPU: %.0f°C | WHEA: %d",
                       g_cpuTemp.current, g_hotspotCoreLabel.c_str(), g_hotspotTempC, g_gpuTemp.current, g_novosWhea);
        } else {
            swprintf_s(tip, L"WheaSentinel | CPU: %.0f°C | GPU: %.0f°C | WHEA: %d", g_cpuTemp.current, g_gpuTemp.current, g_novosWhea);
        }
    } else if (g_cpuTemp.hasValue) {
        swprintf_s(tip, L"WheaSentinel | CPU: %.0f°C | WHEA: %d", g_cpuTemp.current, g_novosWhea);
    } else {
        swprintf_s(tip, L"WheaSentinel | WHEA: %d", g_novosWhea);
    }
    wcscpy_s(g_nid.szTip, tip);

    g_nid.uFlags = NIF_ICON | NIF_TIP;
    if (balloonTitle && balloonBody && g_cfg.enableTrayBalloons) {
        g_nid.uFlags |= NIF_INFO;
        wcscpy_s(g_nid.szInfoTitle, balloonTitle);
        wcscpy_s(g_nid.szInfo, balloonBody);
        g_nid.dwInfoFlags = balloonFlags;
    }
    Shell_NotifyIconW(NIM_MODIFY, &g_nid);
}

void RemoveSystemTray() {
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
    if (g_iconGreen) { DestroyIcon(g_iconGreen); g_iconGreen = NULL; }
    if (g_iconRed)   { DestroyIcon(g_iconRed);   g_iconRed = NULL; }
}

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
    std::ofstream f("C:\\tmp\\historico_erros.log", std::ios::app | std::ios::binary);
    if (f.is_open()) f << WideToUtf8(line) << "\r\n";
}

std::wstring GetTimestamp(const wchar_t* fmt) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t buf[64];
    if (wcscmp(fmt, L"FULL") == 0) {
        swprintf_s(buf, L"%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    } else if (wcscmp(fmt, L"DATE") == 0) {
        swprintf_s(buf, L"%04d%02d%02d", st.wYear, st.wMonth, st.wDay);
    } else if (wcscmp(fmt, L"FILE") == 0) {
        swprintf_s(buf, L"%04d%02d%02d_%02d%02d%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    } else {
        swprintf_s(buf, L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
    }
    return buf;
}

void AppendCsvTelemetryRow(double maxNvmeCur) {
    if (!g_cfg.enableCsvLog) return;
    ULONGLONG now = GetTickCount64();
    if (g_lastCsvTickMs != 0 && (now - g_lastCsvTickMs) < (ULONGLONG)(g_cfg.csvIntervalSec * 1000)) return;
    g_lastCsvTickMs = now;

    CreateDirectoryW(L"C:\\tmp", NULL);
    std::wstring csvPath = L"C:\\tmp\\WheaSentinel_Telemetry_" + GetTimestamp(L"DATE") + L".csv";
    bool needHeader = (GetFileAttributesW(csvPath.c_str()) == INVALID_FILE_ATTRIBUTES);

    std::ofstream f(WideToUtf8(csvPath).c_str(), std::ios::app | std::ios::binary);
    if (!f.is_open()) return;

    if (needHeader) {
        f << "Timestamp,CPU_Load_Pct,CPU_Pkg_Temp_C,CPU_Hotspot_Core,CPU_Hotspot_Temp_C,GPU0_Load_Pct,GPU1_Load_Pct,Discrete_GPU_Temp_C,NVMe_Max_Temp_C,RAM_Used_GB,WHEA_Errors,Critical_Errors\r\n";
    }

    int gpu0Load = (!g_gpus.empty()) ? g_gpus[0].loadPct : 0;
    int gpu1Load = (g_gpus.size() > 1) ? g_gpus[1].loadPct : 0;
    double cpuT = g_cpuTemp.hasValue ? g_cpuTemp.current : 0.0;
    double gpuT = g_gpuTemp.hasValue ? g_gpuTemp.current : 0.0;
    std::string hotCoreUtf8 = !g_hotspotCoreLabel.empty() ? WideToUtf8(g_hotspotCoreLabel) : "N/A";

    char row[320];
    snprintf(row, sizeof(row), "%s,%d,%.1f,%s,%.1f,%d,%d,%.1f,%.1f,%.2f,%d,%d\r\n",
             WideToUtf8(GetTimestamp(L"FULL")).c_str(),
             g_cpuLoad, cpuT, hotCoreUtf8.c_str(), g_hotspotTempC,
             gpu0Load, gpu1Load, gpuT, maxNvmeCur, g_ramUsedGB, g_novosWhea, g_novosCrit);
    f << row;
}

void ApplyWindowMode(HWND hwnd) {
    if (!hwnd) return;
    LONG_PTR style   = GetWindowLongPtrW(hwnd, GWL_STYLE);
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);

    if (g_cfg.alwaysOnTop || g_cfg.osdMode) exStyle |= WS_EX_TOPMOST;
    else exStyle &= ~WS_EX_TOPMOST;

    if (g_cfg.osdMode) {
        style &= ~(WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX);
        exStyle |= (WS_EX_LAYERED | WS_EX_TRANSPARENT);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);
        SetLayeredWindowAttributes(hwnd, 0, (BYTE)g_cfg.osdOpacity, LWA_ALPHA);
        if (g_btnLang)   ShowWindow(g_btnLang, SW_HIDE);
        if (g_btnExport) ShowWindow(g_btnExport, SW_HIDE);
        if (g_btnLog)    ShowWindow(g_btnLog, SW_HIDE);
        if (g_btnZerar)  ShowWindow(g_btnZerar, SW_HIDE);
        SetWindowPos(hwnd, HWND_TOPMOST, g_cfg.windowX, g_cfg.windowY, 412, 368, SWP_FRAMECHANGED | SWP_NOACTIVATE);
    } else {
        style |= (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX);
        exStyle &= ~(WS_EX_LAYERED | WS_EX_TRANSPARENT);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);
        if (g_btnLang)   ShowWindow(g_btnLang, SW_SHOW);
        if (g_btnExport) ShowWindow(g_btnExport, SW_SHOW);
        if (g_btnLog)    ShowWindow(g_btnLog, SW_SHOW);
        if (g_btnZerar)  ShowWindow(g_btnZerar, SW_SHOW);
        HWND zOrder = g_cfg.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST;
        SetWindowPos(hwnd, zOrder, g_cfg.windowX, g_cfg.windowY, 412, 436, SWP_FRAMECHANGED | SWP_NOACTIVATE);
    }
    InvalidateRect(hwnd, NULL, TRUE);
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

void ExportComplianceHtmlReport() {
    CreateDirectoryW(L"C:\\tmp", NULL);
    std::wstring filePath = L"C:\\tmp\\WheaSentinel_Compliance_" + GetTimestamp(L"FILE") + L".html";

    wchar_t compName[MAX_COMPUTERNAME_LENGTH + 1] = {};
    DWORD compLen = MAX_COMPUTERNAME_LENGTH + 1;
    GetComputerNameW(compName, &compLen);

    ComplianceSnapshot comp = CollectComplianceInfo();
    std::wstring genTs = GetTimestamp(L"FULL");

    std::wstring body;
    body += L"<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'>";
    body += L"<title>WheaSentinel v2.0.0 — Hardware Telemetry &amp; Compliance Audit Report</title>";
    body += L"<style>body{font-family:'Segoe UI',sans-serif;background:#121212;color:#eaeaea;margin:32px;line-height:1.5}"
            L"h1{color:#4fc3f7;margin-bottom:4px}h2{color:#81d4fa;border-bottom:1px solid #333;padding-bottom:6px;margin-top:26px}"
            L".meta{color:#9e9e9e;font-size:13px;margin-bottom:20px}"
            L".badge-ok{background:#1b3b2b;color:#66bb6a;padding:4px 10px;border-radius:4px;font-weight:bold;font-size:13px}"
            L".badge-fail{background:#4a1818;color:#ff5252;padding:4px 10px;border-radius:4px;font-weight:bold;font-size:13px}"
            L"table{width:100%;border-collapse:collapse;background:#1e1e1e;margin-top:10px}"
            L"th,td{padding:9px 12px;border:1px solid #2e2e2e;text-align:left;font-size:13.5px}"
            L"th{background:#252526;color:#4fc3f7}.ok{color:#66bb6a;font-weight:bold}.warn{color:#ff5252;font-weight:bold}"
            L".sha{font-family:Consolas,monospace;background:#1a1a1a;padding:8px 12px;border:1px solid #333;color:#81d4fa;font-size:12px;margin-top:16px}"
            L".footer{margin-top:28px;font-size:12px;color:#888;border-top:1px solid #2e2e2e;padding-top:12px}</style></head><body>";

    body += L"<h1>WheaSentinel v2.0.0 — Hardware Telemetry &amp; Compliance Audit Report</h1>";
    body += L"<div class='meta'>Host: <strong>" + std::wstring(compName) + L"</strong> | Generated: <strong>" + genTs + L"</strong> | Uptime: <strong>" + comp.uptimeStr + L"</strong></div>";

    bool compliant = (g_novosWhea == 0 && g_novosCrit == 0);
    body += compliant ? L"<span class='badge-ok'>HARDWARE STABILITY STATUS: COMPLIANT (0 UNRESOLVED FAULTS)</span>"
                      : L"<span class='badge-fail'>HARDWARE STABILITY STATUS: ATTENTION REQUIRED (FAULTS LOGGED)</span>";

    body += L"<h2>1. System Compliance &amp; Platform Identity</h2><table><tr><th>Audit Item</th><th>Verified Value</th></tr>";
    body += L"<tr><td>Operating System</td><td>" + comp.osBuild + L"</td></tr>";
    body += L"<tr><td>Motherboard / Firmware</td><td>" + comp.boardVendor + L" " + comp.boardProduct + L" (BIOS " + comp.biosVersion + L")</td></tr>";
    body += L"<tr><td>UEFI Secure Boot</td><td>" + comp.secureBootStatus + L"</td></tr>";
    body += L"<tr><td>Processor (CPU)</td><td>" + g_cpuBrandStr + L" (" + std::to_wstring(g_cpuCores.size()) + L" Physical Cores)</td></tr>";
    wchar_t ramBuf[64];
    swprintf_s(ramBuf, L"%.1f GB Total (%.1f GB Used)", g_ramTotalGB, g_ramUsedGB);
    body += L"<tr><td>Physical Memory (RAM)</td><td>" + std::wstring(ramBuf) + L"</td></tr>";
    for (size_t i = 0; i < g_gpus.size(); ++i) {
        body += L"<tr><td>Graphics Adapter " + std::to_wstring(i) + L"</td><td>" + g_gpus[i].fullName + L"</td></tr>";
    }
    body += L"</table>";

    body += L"<h2>2. Thermal Telemetry &amp; Configured Policy Thresholds</h2><table><tr><th>Sensor</th><th>Current</th><th>Min</th><th>Average</th><th>Max</th><th>Alarm Policy</th></tr>";
    auto addTempRow = [&](const wchar_t* label, const TempStats& st, double limitC) {
        wchar_t row[320];
        if (st.hasValue) {
            bool exceeded = (st.maxVal >= limitC);
            swprintf_s(row, L"<tr><td>%s</td><td>%.1f &deg;C</td><td>%.1f &deg;C</td><td>%.1f &deg;C</td><td class='%s'>%.1f &deg;C</td><td>&lt; %.0f &deg;C</td></tr>",
                       label, st.current, st.minVal, st.Avg(), exceeded ? L"warn" : L"ok", st.maxVal, limitC);
        } else {
            swprintf_s(row, L"<tr><td>%s</td><td colspan='4'>No S.M.A.R.T. / Sensor Reported</td><td>&lt; %.0f &deg;C</td></tr>", label, limitC);
        }
        body += row;
    };
    addTempRow(L"CPU Package (Kernel MSR/SMU)", g_cpuTemp, g_cfg.cpuAlertC);
    addTempRow(L"Discrete GPU (ADL/NVML)", g_gpuTemp, g_cfg.gpuAlertC);
    if (g_nvmeDrives.empty()) {
        TempStats emptySt;
        addTempRow(L"NVMe / Storage S.M.A.R.T.", emptySt, g_cfg.nvmeAlertC);
    } else {
        for (const auto& d : g_nvmeDrives) {
            wchar_t row[320];
            bool exceeded = (d.maxC >= g_cfg.nvmeAlertC);
            swprintf_s(row, L"<tr><td>Storage Disk %d (%s)</td><td>%.1f &deg;C</td><td>%.1f &deg;C</td><td>%.1f &deg;C</td><td class='%s'>%.1f &deg;C</td><td>&lt; %.0f &deg;C</td></tr>",
                       d.driveIndex, d.modelName.c_str(), d.currentC, d.currentC, d.currentC, exceeded ? L"warn" : L"ok", d.maxC, g_cfg.nvmeAlertC);
            body += row;
        }
    }
    body += L"</table>";

    bool anyCoreOnline = false;
    for (const auto& c : g_cpuCores) if (c.online) anyCoreOnline = true;
    if (anyCoreOnline) {
        body += L"<h2>3. Per-Core CPU Thermal Distribution (P-Cores / E-Cores / CCDs)</h2><table><tr><th>Core</th><th>Architecture Class</th><th>Current Temp</th><th>Session Peak</th><th>Policy</th></tr>";
        for (const auto& c : g_cpuCores) {
            if (!c.online) continue;
            wchar_t row[280];
            bool exceeded = (c.maxC >= g_cfg.cpuAlertC);
            swprintf_s(row, L"<tr><td>Core #%d</td><td>%s</td><td>%.1f &deg;C</td><td class='%s'>%.1f &deg;C</td><td>&lt; %.0f &deg;C</td></tr>",
                       c.coreIndex, c.coreType.c_str(), c.currentC, exceeded ? L"warn" : L"ok", c.maxC, g_cfg.cpuAlertC);
            body += row;
        }
        body += L"</table>";
    }

    body += L"<h2>4. PCIe Bus &amp; AER Audit Log (WHEA-Logger Event ID 17)</h2>";
    if (g_sessionWheaHistory.empty()) {
        body += L"<p class='ok'>0 unignored PCIe bus errors recorded during this session.</p>";
    } else {
        body += L"<table><tr><th>Timestamp</th><th>Record ID</th><th>Hardware ID</th><th>Device Name</th><th>PCIe AER / Link Diagnostics</th></tr>";
        for (const auto& ev : g_sessionWheaHistory) {
            std::wstring diag = ev.aerInfo + (ev.linkInfo.empty() ? L"" : (L" [" + ev.linkInfo + L"]"));
            body += L"<tr><td>" + ev.timestamp + L"</td><td>" + std::to_wstring(ev.recordId) + L"</td><td class='warn'>" + ev.venDev + L"</td><td>" + ev.deviceName + L"</td><td>" + diag + L"</td></tr>";
        }
        body += L"</table>";
    }

    std::string utf8Body = WideToUtf8(body);
    std::wstring sha256 = ComputeSha256Hex(utf8Body);
    body += L"<div class='sha'><strong>Evidence Integrity Seal (SHA-256):</strong> " + sha256 + L"</div>";
    body += L"<div class='footer'>Developed by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) in collaboration with Gemini.</div></body></html>";

    std::string utf8Path = WideToUtf8(filePath);
    std::ofstream out(utf8Path.c_str(), std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
        out << WideToUtf8(body);
        out.close();
        ShellExecuteW(NULL, L"open", filePath.c_str(), NULL, NULL, SW_SHOWNORMAL);
    }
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
            double intelSum = 0.0, amdSum = 0.0, nvSum = 0.0;
            for (DWORD i = 0; i < itemCount; i++) {
                if (items[i].FmtValue.CStatus == ERROR_SUCCESS && items[i].szName) {
                    std::wstring inst(items[i].szName);
                    if (inst.find(L"ven_8086") != std::wstring::npos) intelSum += items[i].FmtValue.doubleValue;
                    else if (inst.find(L"ven_1002") != std::wstring::npos) amdSum += items[i].FmtValue.doubleValue;
                    else if (inst.find(L"ven_10de") != std::wstring::npos) nvSum += items[i].FmtValue.doubleValue;
                }
            }
            for (auto& g : g_gpus) {
                if (g.vendorId == 0x8086) g.loadPct = (int)std::round(intelSum);
                else if (g.vendorId == 0x1002) g.loadPct = (int)std::round(amdSum);
                else if (g.vendorId == 0x10DE) g.loadPct = (int)std::round(nvSum);
            }
        }
    }
}

void CheckSystemEvents(bool initOnly) {
    double maxNvmeCur = 0.0;
    for (const auto& d : g_nvmeDrives) if (d.online && d.currentC > maxNvmeCur) maxNvmeCur = d.currentC;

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

                        WheaDeviceInfo dev = ExtractWheaPciDevice(xml);
                        if (!IsWheaDeviceIgnored(dev.venDevTag)) {
                            g_novosWhea++;
                            g_wheaState = StatusState::Event;
                            g_wheaTimeStr = GetTimestamp(L"TIME");
                            g_wheaLastRecId = recId;
                            g_wheaLastDev = dev;

                            std::wstring fullTs = GetTimestamp(L"FULL");
                            std::wstring devName = !dev.friendlyName.empty() ? dev.friendlyName : L"PCIe Device";
                            g_sessionWheaHistory.push_back({ fullTs, recId, dev.venDevTag, devName, dev.aerSummary, dev.linkInfo });

                            std::wstring devSummary = devName + L" (" + (!dev.venDevTag.empty() ? dev.venDevTag : L"N/A") + L") | " + dev.aerSummary;
                            AppendLog(L"[" + fullTs + L"] [WHEA ID 17] RecordId " + std::to_wstring(recId) + L" | " + devSummary);
                            UpdateSystemTray(true, L().trayBalloonWheaTitle, devSummary.c_str(), NIIF_ERROR);
                            DispatchFleetAlertAsync(L"WHEA_PCIe_ID17", L"CRITICAL", devSummary, dev.venDevTag,
                                                    g_cpuTemp.current, g_hotspotTempC, g_gpuTemp.current, maxNvmeCur);
                            if (g_cfg.enableBeep) Beep(1000, 300);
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
                    UpdateSystemTray(true, L().trayBalloonWheaTitle, L"System Critical Event (Level 1)", NIIF_ERROR);
                    DispatchFleetAlertAsync(L"SYSTEM_CRITICAL_LEVEL1", L"CRITICAL",
                                            L"Windows System Critical Event (RecordId " + std::to_wstring(recId) + L")",
                                            L"SYSTEM", g_cpuTemp.current, g_hotspotTempC, g_gpuTemp.current, maxNvmeCur);
                    if (g_cfg.enableBeep) Beep(750, 450);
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
    SetWindowTextW(g_btnExport, L().btnExport);
    SetWindowTextW(g_btnLang, L().btnLang);
    InvalidateRect(g_hwndMain, NULL, FALSE);
}

void TickMonitor() {
    double tCpu = 0.0;
    if (ReadCpuTempPawnIo(tCpu)) g_cpuTemp.Add(tCpu);

    double tGpu = 0.0;
    if (ReadDiscreteGpuTemp(tGpu)) {
        g_gpuThermOnline = true;
        g_gpuTemp.Add(tGpu);
    } else {
        g_gpuThermOnline = false;
    }

    PollAllStorageDrives();
    UpdateCpuAndRam();
    UpdatePdhCounters();
    CheckSystemEvents(false);
    g_lastTickTime = GetTimestamp(L"TIME");

    double maxNvmeCur = 0.0;
    for (const auto& d : g_nvmeDrives) {
        if (d.online && d.currentC > maxNvmeCur) maxNvmeCur = d.currentC;
    }

    AppendCsvTelemetryRow(maxNvmeCur);

    bool isOverheating = (g_cpuTemp.hasValue && std::max(g_cpuTemp.current, g_hotspotTempC) >= g_cfg.cpuAlertC) ||
                         (g_gpuTemp.hasValue && g_gpuTemp.current >= g_cfg.gpuAlertC) ||
                         (maxNvmeCur >= g_cfg.nvmeAlertC);
    bool isAlert = (g_novosWhea > 0) || (g_novosCrit > 0) || isOverheating;

    if (isOverheating && !g_thermalBalloonSent) {
        g_thermalBalloonSent = true;
        wchar_t msg[128];
        swprintf_s(msg, L"CPU: %.0f°C (Hotspot %.0f°C) | GPU: %.0f°C", g_cpuTemp.current, g_hotspotTempC, g_gpuTemp.current);
        UpdateSystemTray(true, L().trayBalloonTempTitle, msg, NIIF_WARNING);
        DispatchFleetAlertAsync(L"THERMAL_THRESHOLD_EXCEEDED", L"WARNING", msg, L"THERMAL",
                                g_cpuTemp.current, g_hotspotTempC, g_gpuTemp.current, maxNvmeCur);
    } else {
        if (!isOverheating) g_thermalBalloonSent = false;
        UpdateSystemTray(isAlert);
    }

    if (IsWindowVisible(g_hwndMain)) InvalidateRect(g_hwndMain, NULL, FALSE);
}

void DrawThermometer(HDC hdc, int x, int y, int w, int h, const wchar_t* title, const TempStats& stats, double alertC) {
    HBRUSH brCard = CreateSolidBrush(COL_CARD);
    RECT rcCard = { x, y, x + w, y + h };
    FillRect(hdc, &rcCard, brCard);
    DeleteObject(brCard);

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_DIM);
    TextOutW(hdc, x + 8, y + 5, title, (int)wcslen(title));

    wchar_t statsBuf[80];
    if (stats.hasValue) swprintf_s(statsBuf, L().statsFmt, stats.minVal, stats.Avg(), stats.maxVal);
    else wcscpy_s(statsBuf, L().statsEmpty);

    SetTextColor(hdc, COL_MUTED);
    RECT rcStats = { x + 170, y + 5, x + w - 8, y + 20 };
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
        if (stats.current >= alertC) barCol = COL_RED_TXT;
        else if (stats.current >= (alertC - 10.0)) barCol = COL_ORANGE;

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

    bool allSensorsOk = (g_pawnIoReady && g_gpuThermOnline);
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, allSensorsOk ? COL_GREEN_TXT : COL_ORANGE);
    const wchar_t* modoTxt = allSensorsOk ? L().sensorsFull : L().sensorsPartial;
    RECT rcModo = { 200, 13, W - 12, 28 };
    DrawTextW(hdc, modoTxt, -1, &rcModo, DT_RIGHT | DT_SINGLELINE);

    SelectObject(hdc, g_fontReg);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 12, 36, L"CPU / RAM:", 10);

    wchar_t cpuBuf[96];
    if (g_cpuTemp.hasValue) swprintf_s(cpuBuf, L"%d%% (%.0f °C)  |  %.1f / %.1f GB", g_cpuLoad, g_cpuTemp.current, g_ramUsedGB, g_ramTotalGB);
    else swprintf_s(cpuBuf, L"%d%%  |  %.1f / %.1f GB", g_cpuLoad, g_ramUsedGB, g_ramTotalGB);

    SelectObject(hdc, g_fontBold);
    COLORREF cpuCol = COL_TEXT;
    if (g_cpuTemp.hasValue && std::max(g_cpuTemp.current, g_hotspotTempC) >= g_cfg.cpuAlertC) cpuCol = COL_RED_TXT;
    else if (g_cpuTemp.hasValue && std::max(g_cpuTemp.current, g_hotspotTempC) >= (g_cfg.cpuAlertC - 10.0)) cpuCol = COL_ORANGE;
    SetTextColor(hdc, cpuCol);
    TextOutW(hdc, 165, 36, cpuBuf, (int)wcslen(cpuBuf));

    wchar_t cpuThermTitle[96];
    const wchar_t* baseCpuTitle = (g_cpuVendor == CpuVendor::AMD) ? L().cpuThermAmd : L().cpuThermIntel;
    if (!g_hotspotCoreLabel.empty() && g_hotspotTempC > 0.0) {
        swprintf_s(cpuThermTitle, L"%s [%s: %.0f°]", baseCpuTitle, g_hotspotCoreLabel.c_str(), g_hotspotTempC);
    } else {
        wcscpy_s(cpuThermTitle, baseCpuTitle);
    }
    DrawThermometer(hdc, 12, 58, W - 24, 50, cpuThermTitle, g_cpuTemp, g_cfg.cpuAlertC);

    for (size_t idx = 0; idx < g_gpus.size() && idx < 2; ++idx) {
        int yPos = (idx == 0) ? 116 : 138;
        SelectObject(hdc, g_fontReg);
        SetTextColor(hdc, COL_MUTED);
        TextOutW(hdc, 12, yPos, g_gpus[idx].name.c_str(), (int)g_gpus[idx].name.length());

        wchar_t gpuBuf[48];
        bool isMonitoredDiscrete = (g_gpus[idx].vendorId == g_discreteGpuVendor && g_gpuTemp.hasValue);
        if (isMonitoredDiscrete) swprintf_s(gpuBuf, L"%d%% (%.0f °C)", g_gpus[idx].loadPct, g_gpuTemp.current);
        else swprintf_s(gpuBuf, L"%d%%", g_gpus[idx].loadPct);

        SelectObject(hdc, g_fontBold);
        bool hot = (isMonitoredDiscrete && g_gpuTemp.current >= g_cfg.gpuAlertC);
        SetTextColor(hdc, hot ? COL_RED_TXT : COL_TEXT);
        TextOutW(hdc, 165, yPos, gpuBuf, (int)wcslen(gpuBuf));
    }

    wchar_t gpuThermTitle[64];
    const wchar_t* gpuFmt = (g_gpuBackend == GpuThermBackend::NVIDIA_NVML) ? L().gpuThermNvmlFmt : L().gpuThermAdlFmt;
    swprintf_s(gpuThermTitle, gpuFmt, g_discreteGpuShortName.c_str());
    DrawThermometer(hdc, 12, 160, W - 24, 50, gpuThermTitle, g_gpuTemp, g_cfg.gpuAlertC);

    RECT rcNvme = { 12, 218, W - 12, 240 };
    HBRUSH brNvme = CreateSolidBrush(COL_CARD);
    FillRect(hdc, &rcNvme, brNvme);
    DeleteObject(brNvme);

    SelectObject(hdc, g_fontSmall);
    wchar_t nvmeBuf[112];
    if (!g_nvmeDrives.empty()) {
        double peakCur = 0.0, peakMax = 0.0;
        for (const auto& d : g_nvmeDrives) {
            if (d.currentC > peakCur) peakCur = d.currentC;
            if (d.maxC > peakMax) peakMax = d.maxC;
        }
        if (g_nvmeDrives.size() == 1) {
            std::wstring shortModel = g_nvmeDrives[0].modelName.substr(0, 16);
            swprintf_s(nvmeBuf, L().nvmeSingleFmt, shortModel.c_str(), peakCur, peakMax);
        } else {
            swprintf_s(nvmeBuf, L().nvmeMultiFmt, (int)g_nvmeDrives.size(), peakCur, peakMax);
        }
        SetTextColor(hdc, peakCur >= g_cfg.nvmeAlertC ? COL_RED_TXT : (peakCur >= (g_cfg.nvmeAlertC - 10.0) ? COL_ORANGE : COL_GREEN_TXT));
    } else {
        wcscpy_s(nvmeBuf, L().nvmeNa);
        SetTextColor(hdc, COL_DIM);
    }
    TextOutW(hdc, 20, 222, nvmeBuf, (int)wcslen(nvmeBuf));

    RECT rcWhea = { 12, 248, W - 12, 296 };
    HBRUSH brWhea = CreateSolidBrush(g_novosWhea > 0 ? COL_RED_BG : COL_GREEN_BG);
    FillRect(hdc, &rcWhea, brWhea);
    DeleteObject(brWhea);

    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, g_novosWhea > 0 ? COL_RED_TXT : COL_GREEN_TXT);
    wchar_t wheaTitle[96];
    if (g_novosWhea > 0) swprintf_s(wheaTitle, L().wheaAlertFmt, g_novosWhea);
    else wcscpy_s(wheaTitle, L().wheaOkTitle);
    TextOutW(hdc, 20, 255, wheaTitle, (int)wcslen(wheaTitle));

    wchar_t wheaSub[160];
    if (g_wheaState == StatusState::Event) {
        if (!g_wheaLastDev.friendlyName.empty()) {
            std::wstring shortDev = g_wheaLastDev.friendlyName.substr(0, 26);
            swprintf_s(wheaSub, L().wheaEventDevFmt, g_wheaTimeStr.c_str(), shortDev.c_str(), g_wheaLastDev.venDevTag.c_str());
        } else if (!g_wheaLastDev.venDevTag.empty()) {
            swprintf_s(wheaSub, L().wheaEventDevFmt, g_wheaTimeStr.c_str(), L"PCIe Device", g_wheaLastDev.venDevTag.c_str());
        } else {
            swprintf_s(wheaSub, L().wheaEventFallbackFmt, g_wheaTimeStr.c_str(), g_wheaLastRecId);
        }
    } else if (g_wheaState == StatusState::Cleared) {
        swprintf_s(wheaSub, L().wheaClearedFmt, g_wheaTimeStr.c_str());
    } else {
        wcscpy_s(wheaSub, L().wheaStableSub);
    }
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 20, 274, wheaSub, (int)wcslen(wheaSub));

    RECT rcCrit = { 12, 304, W - 12, 352 };
    HBRUSH brCrit = CreateSolidBrush(g_novosCrit > 0 ? COL_RED_BG : COL_GREEN_BG);
    FillRect(hdc, &rcCrit, brCrit);
    DeleteObject(brCrit);

    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, g_novosCrit > 0 ? COL_RED_TXT : COL_GREEN_TXT);
    wchar_t critTitle[96];
    if (g_novosCrit > 0) swprintf_s(critTitle, L().critAlertFmt, g_novosCrit);
    else wcscpy_s(critTitle, L().critOkTitle);
    TextOutW(hdc, 20, 311, critTitle, (int)wcslen(critTitle));

    wchar_t critSub[128];
    if (g_critState == StatusState::Event) swprintf_s(critSub, L().critEventFmt, g_critTimeStr.c_str(), g_critLastRecId);
    else if (g_critState == StatusState::Cleared) wcscpy_s(critSub, L().critClearedSub);
    else wcscpy_s(critSub, L().critStableSub);

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 20, 330, critSub, (int)wcslen(critSub));

    if (!g_cfg.osdMode) {
        wchar_t footerBuf[80];
        if (!g_lastTickTime.empty()) {
            bool fleetOn = (g_cfg.enableWebhook || g_cfg.enableSyslog);
            swprintf_s(footerBuf, L"%s%s%s", L().updatedFmt, g_cfg.enableCsvLog ? L" [CSV]" : L"", fleetOn ? L" [NET]" : L"");
            wchar_t finalFooter[80];
            swprintf_s(finalFooter, footerBuf, g_lastTickTime.c_str());
            SetTextColor(hdc, COL_DIM);
            TextOutW(hdc, 12, H - 26, finalFooter, (int)wcslen(finalFooter));
        } else {
            SetTextColor(hdc, COL_DIM);
            TextOutW(hdc, 12, H - 26, L().startingTxt, (int)wcslen(L().startingTxt));
        }
    }

    BitBlt(hdcWin, 0, 0, W, H, hdc, 0, 0, SRCCOPY);
    SelectObject(hdc, oldBm);
    DeleteObject(hbm);
    DeleteDC(hdc);
    EndPaint(hwnd, &ps);
}

void ClearAllAlerts(HWND hwnd) {
    g_novosWhea = 0;
    g_novosCrit = 0;
    g_cpuTemp.Reset();
    g_gpuTemp.Reset();
    for (auto& c : g_cpuCores) c.maxC = c.currentC;
    for (auto& d : g_nvmeDrives) d.maxC = d.currentC;
    g_thermalBalloonSent = false;
    CheckSystemEvents(true);
    g_wheaState = StatusState::Cleared;
    g_wheaTimeStr = GetTimestamp(L"TIME");
    g_critState = StatusState::Cleared;
    g_critTimeStr = g_wheaTimeStr;
    UpdateSystemTray(false);
    InvalidateRect(hwnd, NULL, FALSE);
}

void OpenEventLogFile() {
    if (GetFileAttributesW(LOG_PATH) == INVALID_FILE_ATTRIBUTES) {
        AppendLog(L"[" + GetTimestamp(L"FULL") + L"] " + std::wstring(L().logCreatedMsg));
    }
    ShellExecuteW(NULL, L"open", L"notepad.exe", LOG_PATH, NULL, SW_SHOWNORMAL);
}

void ToggleWindowVisibility(HWND hwnd) {
    if (IsWindowVisible(hwnd)) ShowWindow(hwnd, SW_HIDE);
    else { ShowWindow(hwnd, SW_SHOW); SetForegroundWindow(hwnd); InvalidateRect(hwnd, NULL, FALSE); }
}

void ShowTrayContextMenu(HWND hwnd) {
    POINT pt;
    GetCursorPos(&pt);
    HMENU hMenu = CreatePopupMenu();
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_SHOW, L().trayShowHide);
    AppendMenuW(hMenu, MF_STRING | (g_cfg.osdMode ? MF_CHECKED : MF_UNCHECKED), ID_TRAY_OSD, L().trayOsdToggle);
    AppendMenuW(hMenu, MF_STRING | (g_cfg.enableCsvLog ? MF_CHECKED : MF_UNCHECKED), ID_TRAY_CSV, L().trayCsvToggle);
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_CLEAR, L().trayClear);
    if (!g_wheaLastDev.venDevTag.empty() && !IsWheaDeviceIgnored(g_wheaLastDev.venDevTag)) {
        wchar_t ignBuf[96];
        swprintf_s(ignBuf, L().trayIgnoreDevFmt, g_wheaLastDev.venDevTag.c_str());
        AppendMenuW(hMenu, MF_STRING, ID_TRAY_IGNORE, ignBuf);
    }
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXPORT,    L().trayExport);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_TESTFLEET, L().trayTestFleet);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_CONFIG,    L().trayConfig);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_RELOAD,    L().trayReload);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_LOG,       L().trayLog);
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT,      L().trayExit);

    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(hMenu);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_fontBold  = CreateFontW(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fontReg   = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_fontSmall = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

            g_btnLang   = CreateWindowW(L"BUTTON", L().btnLang, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                        146, 364, 34, 26, hwnd, (HMENU)ID_BTN_LANG, NULL, NULL);
            g_btnExport = CreateWindowW(L"BUTTON", L().btnExport, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                        186, 364, 78, 26, hwnd, (HMENU)ID_BTN_EXPORT, NULL, NULL);
            g_btnLog    = CreateWindowW(L"BUTTON", L().btnLog, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                        270, 364, 50, 26, hwnd, (HMENU)ID_BTN_LOG, NULL, NULL);
            g_btnZerar  = CreateWindowW(L"BUTTON", L().btnClear, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                        326, 364, 58, 26, hwnd, (HMENU)ID_BTN_ZERAR, NULL, NULL);

            SendMessageW(g_btnLang,   WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
            SendMessageW(g_btnExport, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
            SendMessageW(g_btnLog,    WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
            SendMessageW(g_btnZerar,  WM_SETFONT, (WPARAM)g_fontSmall, TRUE);

            InitSystemTray(hwnd);
            SetTimer(hwnd, ID_TIMER, (UINT)g_cfg.pollIntervalMs, NULL);
            TickMonitor();
            return 0;
        }
        case WM_TIMER:
            if (wParam == ID_TIMER) TickMonitor();
            return 0;

        case WM_TRAYICON:
            if (lParam == WM_LBUTTONDBLCLK) ToggleWindowVisibility(hwnd);
            else if (lParam == WM_RBUTTONUP) ShowTrayContextMenu(hwnd);
            return 0;

        case WM_SYSCOMMAND:
            if ((wParam & 0xFFF0) == SC_MINIMIZE) { ShowWindow(hwnd, SW_HIDE); return 0; }
            break;

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_BTN_LANG:
                    g_lang = (g_lang == AppLang::PT) ? AppLang::EN : AppLang::PT;
                    SaveLangPref(g_lang);
                    ApplyLanguageUI();
                    break;
                case ID_TRAY_OSD:
                    g_cfg.osdMode = !g_cfg.osdMode;
                    WriteIniInt(L"Display", L"OsdMode", g_cfg.osdMode ? 1 : 0, GetConfigIniPath());
                    ApplyWindowMode(hwnd);
                    ShowWindow(hwnd, SW_SHOW);
                    break;
                case ID_TRAY_CSV:
                    g_cfg.enableCsvLog = !g_cfg.enableCsvLog;
                    WriteIniInt(L"Telemetry", L"EnableCsvLog", g_cfg.enableCsvLog ? 1 : 0, GetConfigIniPath());
                    g_lastCsvTickMs = 0;
                    InvalidateRect(hwnd, NULL, FALSE);
                    break;
                case ID_BTN_EXPORT:
                case ID_TRAY_EXPORT:
                    ExportComplianceHtmlReport();
                    break;
                case ID_TRAY_TESTFLEET: {
                    double maxNv = 0.0;
                    for (const auto& d : g_nvmeDrives) if (d.online && d.currentC > maxNv) maxNv = d.currentC;
                    DispatchFleetAlertAsync(L"FLEET_TEST_PING", L"INFO",
                                            L"WheaSentinel v2.0.0 connectivity test alert",
                                            L"TEST_OK", g_cpuTemp.current, g_hotspotTempC, g_gpuTemp.current, maxNv);
                    break;
                }
                case ID_TRAY_CONFIG:
                    ShellExecuteW(NULL, L"open", L"notepad.exe", GetConfigIniPath().c_str(), NULL, SW_SHOWNORMAL);
                    break;
                case ID_TRAY_RELOAD:
                    LoadOrCreateConfig();
                    KillTimer(hwnd, ID_TIMER);
                    SetTimer(hwnd, ID_TIMER, (UINT)g_cfg.pollIntervalMs, NULL);
                    ApplyWindowMode(hwnd);
                    TickMonitor();
                    break;
                case ID_BTN_LOG:
                case ID_TRAY_LOG:
                    OpenEventLogFile();
                    break;
                case ID_BTN_ZERAR:
                case ID_TRAY_CLEAR:
                    ClearAllAlerts(hwnd);
                    break;
                case ID_TRAY_IGNORE:
                    if (!g_wheaLastDev.venDevTag.empty()) {
                        AddDeviceToIgnoreList(g_wheaLastDev.venDevTag, g_wheaLastDev.friendlyName);
                        g_wheaLastDev = {};
                        ClearAllAlerts(hwnd);
                    }
                    break;
                case ID_TRAY_SHOW:
                    ToggleWindowVisibility(hwnd);
                    break;
                case ID_TRAY_EXIT:
                    SaveWindowPositionToConfig(hwnd);
                    DestroyWindow(hwnd);
                    break;
            }
            return 0;

        case WM_PAINT:
            PaintWindow(hwnd);
            return 0;

        case WM_DESTROY:
            SaveWindowPositionToConfig(hwnd);
            KillTimer(hwnd, ID_TIMER);
            RemoveSystemTray();
            if (g_pdhQuery) PdhCloseQuery(g_pdhQuery);
            ShutdownGpuTelemetry();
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
    LoadOrCreateConfig();

    HANDLE hMutex = CreateMutexW(NULL, TRUE, L"Global\\WheaSentinelCppMutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;

    DiscoverSystemGpus();
    InitPawnIoCpuTelemetry();
    InitGpuThermTelemetry();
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
        g_cfg.windowX, g_cfg.windowY, 412, 436,
        NULL, NULL, hInstance, NULL
    );

    ApplyWindowMode(g_hwndMain);
    ShowWindow(g_hwndMain, g_cfg.startMinimized ? SW_HIDE : nCmdShow);
    UpdateWindow(g_hwndMain);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (hMutex) CloseHandle(hMutex);
    return 0;
}
