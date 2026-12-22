// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 Victor Hugo Manata Pontes — M-Labs (Powered by MANATA)
// Licensed under the Apache License, Version 2.0; see LICENSE and THIRD_PARTY_NOTICES.md.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <windowsx.h>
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
#include <cstdint>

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
    bool showDayCharts  = true;   // v2.1.0: 24h charts under each item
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
    // [Logs] (v2.3.0)
    int logRetentionDays = 30;   // daily event log files kept; 0 = keep forever
    int reportLogDays    = 14;   // days of event log embedded in the Compliance report
    // [Compliance] (v2.4.0)
    int bundleHours      = 24;   // evidence bundle window, 1-168 h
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
        WriteIniInt(L"Display", L"ShowDayCharts",  1,   iniPath);

        WriteIniInt(L"Alerts", L"EnableBeep",         1, iniPath);
        WriteIniInt(L"Alerts", L"EnableTrayBalloons", 1, iniPath);

        WriteIniInt(L"Telemetry", L"EnableCsvLog",   0, iniPath);
        WriteIniInt(L"Telemetry", L"CsvIntervalSec", 5, iniPath);

        WriteIniInt(L"Fleet", L"EnableWebhook", 0, iniPath);
        WritePrivateProfileStringW(L"Fleet", L"WebhookUrl", L"", iniPath.c_str());
        WriteIniInt(L"Fleet", L"EnableSyslog", 0, iniPath);
        WritePrivateProfileStringW(L"Fleet", L"SyslogHost", L"127.0.0.1", iniPath.c_str());
        WriteIniInt(L"Fleet", L"SyslogPort", 514, iniPath);

        WriteIniInt(L"Logs", L"RetentionDays",  30, iniPath);
        WriteIniInt(L"Logs", L"ReportDays",     14, iniPath);

        WriteIniInt(L"Compliance", L"BundleHours", 24, iniPath);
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
    g_cfg.showDayCharts  = (GetPrivateProfileIntW(L"Display", L"ShowDayCharts", 1, iniPath.c_str()) != 0);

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

    int keepDays = GetPrivateProfileIntW(L"Logs", L"RetentionDays", 30, iniPath.c_str());
    g_cfg.logRetentionDays = std::max(0, std::min(3650, keepDays));
    int repDays = GetPrivateProfileIntW(L"Logs", L"ReportDays", 14, iniPath.c_str());
    g_cfg.reportLogDays = std::max(1, std::min(90, repDays));
    int bHours = GetPrivateProfileIntW(L"Compliance", L"BundleHours", 24, iniPath.c_str());
    g_cfg.bundleHours = std::max(1, std::min(168, bHours));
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
            HINTERNET hSess = WinHttpOpen(L"WheaSentinel/2.4.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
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
        "{\"source\":\"WheaSentinel\",\"version\":\"2.4.0\",\"host\":\"%s\",\"timestamp\":\"%s\","
        "\"event_type\":\"%s\",\"severity\":\"%s\",\"hardware_id\":\"%s\",\"summary\":\"%s\","
        "\"telemetry\":{\"cpu_pkg_c\":%.1f,\"cpu_hotspot_c\":%.1f,\"gpu_c\":%.1f,\"nvme_max_c\":%.1f},"
        "\"content\":\"[WheaSentinel | %s] %s: %s\"}",
        hostUtf8.c_str(), isoTs, typeUtf8.c_str(), sevUtf8.c_str(), hwUtf8.c_str(), sumUtf8.c_str(),
        cpuPkgC, cpuHotC, gpuC, nvmeC, hostUtf8.c_str(), typeUtf8.c_str(), sumUtf8.c_str());

    // Syslog PRI 10 (auth/kernel facility=1, severity=2 critical)
    char syslogBuf[1024];
    snprintf(syslogBuf, sizeof(syslogBuf), "<10>%s %s WheaSentinel[2.4.0]: [%s] [%s] %s (CPU=%.1fC, Hot=%.1fC, GPU=%.1fC, NVMe=%.1fC)",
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
// v2.1.0: Intel thermal throttling / PROCHOT currently asserted (IA32_THERM_STATUS / IA32_PACKAGE_THERM_STATUS bits 0 and 2)
bool g_cpuThrottling = false;
bool g_cpuThrottleSupported = false;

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
        bool throttling = false;
        bool throttleRead = false;
        const ULONG64 THROTTLE_BITS = (1ULL << 0) | (1ULL << 2);  // thermal status | PROCHOT# / FORCEPR# (current, not the sticky logs)
        for (auto& core : g_cpuCores) {
            DWORD_PTR prevMask = SetThreadAffinityMask(hThread, core.affinityMask);
            if (prevMask != 0) {
                ULONG64 coreMsr = 0;
                bool coreOk = PawnIoReadIntelMsr(0x19C, coreMsr);
                if (coreOk) {
                    throttleRead = true;
                    if (coreMsr & THROTTLE_BITS) throttling = true;
                }
                if (coreOk && (coreMsr & (1ULL << 31))) {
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
        bool pkgOk = PawnIoReadIntelMsr(0x1B1, pkgMsr);
        if (pkgOk) {
            throttleRead = true;
            if (pkgMsr & THROTTLE_BITS) throttling = true;
        }
        g_cpuThrottleSupported = throttleRead;
        g_cpuThrottling = throttleRead && throttling;
        if (pkgOk && (pkgMsr & (1ULL << 31))) {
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
// v2.5.0: current clock throttle reasons (bitmask). Renamed "ClocksEventReasons" in newer NVML; both are tried.
typedef int (*PFN_nvmlDeviceGetThrottleReasons)(void* device, unsigned long long* reasons);

HMODULE g_hNvmlDll = NULL;
PFN_nvmlInit_v2 g_nvmlInit = NULL;
PFN_nvmlShutdown g_nvmlShutdown = NULL;
PFN_nvmlDeviceGetCount_v2 g_nvmlGetCount = NULL;
PFN_nvmlDeviceGetHandleByIndex_v2 g_nvmlGetHandle = NULL;
PFN_nvmlDeviceGetName g_nvmlGetName = NULL;
PFN_nvmlDeviceGetTemperature g_nvmlGetTemp = NULL;
PFN_nvmlDeviceGetThrottleReasons g_nvmlGetThrottle = NULL;
// v2.5.0: NVIDIA GPU thermal slowdown currently asserted (NVML clock throttle reasons)
bool g_gpuThrottling = false;
bool g_gpuThrottleSupported = false;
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
    g_nvmlGetThrottle = (PFN_nvmlDeviceGetThrottleReasons)GetProcAddress(g_hNvmlDll, "nvmlDeviceGetCurrentClocksEventReasons");
    if (!g_nvmlGetThrottle) g_nvmlGetThrottle = (PFN_nvmlDeviceGetThrottleReasons)GetProcAddress(g_hNvmlDll, "nvmlDeviceGetCurrentClocksThrottleReasons");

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

// v2.5.0: NVIDIA only (NVML). Thermal slowdown = HW slowdown (0x08), SW thermal slowdown (0x20)
// or HW thermal slowdown (0x40). Power brake (0x80), power caps and idle are NOT counted.
// The function is optional: if NVML does not export it, g_gpuThrottleSupported stays false.
void ReadGpuThrottle() {
    g_gpuThrottling = false;
    g_gpuThrottleSupported = false;
    if (g_gpuBackend != GpuThermBackend::NVIDIA_NVML || !g_nvmlDevice || !g_nvmlGetThrottle) return;
    unsigned long long reasons = 0;
    if (g_nvmlGetThrottle(g_nvmlDevice, &reasons) != 0) return;
    g_gpuThrottleSupported = true;
    const unsigned long long THERMAL_MASK = 0x08ULL | 0x20ULL | 0x40ULL;
    g_gpuThrottling = (reasons & THERMAL_MASK) != 0;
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
        tQuery.PropertyId = 52;  // StorageDeviceTemperatureProperty (54 is StorageDevicePhysicalTopologyProperty)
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
#define ID_BTN_SETTINGS  105
#define ID_LANG_BASE     500   // ADR-015: language popup items (ID_LANG_BASE + AppLang index)
#define ID_TIMER         201
#define IDI_APP_ICON     1      // WheaSentinel.rc: 1 ICON "WheaSentinel.ico" (v2.0.2)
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
#define ID_TRAY_SETTINGS 312
#define ID_TRAY_BUNDLE   313   // v2.4.0: compliance evidence bundle (ZIP)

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

// ADR-015: PT/EN first (legacy registry values), then ES FR DE ZH JA RU.
// The order must match LANG_PACKS / CHART_PACKS / CHARTDET_PACKS / SETTINGS_PACKS and LANG_INFO.
enum class AppLang { PT = 0, EN, ES, FR, DE, ZH, JA, RU, COUNT };
const int LANG_COUNT = (int)AppLang::COUNT;
struct LangInfo { const wchar_t* code; const wchar_t* nativeName; const wchar_t* uiFont; };
// uiFont: face for the Win32 UI; CJK gets an explicit face so GDI never falls back to a bitmap font.
const LangInfo LANG_INFO[LANG_COUNT] = {
    { L"PT", L"Portugu\u00eas",                   L"Segoe UI" },
    { L"EN", L"English",                           L"Segoe UI" },
    { L"ES", L"Espa\u00f1ol",                     L"Segoe UI" },
    { L"FR", L"Fran\u00e7ais",                    L"Segoe UI" },
    { L"DE", L"Deutsch",                           L"Segoe UI" },
    { L"ZH", L"\u7b80\u4f53\u4e2d\u6587",      L"Microsoft YaHei UI" },
    { L"JA", L"\u65e5\u672c\u8a9e",             L"Yu Gothic UI" },
    { L"RU", L"\u0420\u0443\u0441\u0441\u043a\u0438\u0439", L"Segoe UI" },
};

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
    const wchar_t* btnSettings;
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
    const wchar_t* traySettings;
    const wchar_t* trayConfig;
    const wchar_t* trayReload;
    const wchar_t* trayLog;
    const wchar_t* trayExit;
    const wchar_t* trayBalloonWheaTitle;
    const wchar_t* trayBalloonTempTitle;
    const wchar_t* trayBundle;       // v2.4.0
    const wchar_t* bundleTitle;
    const wchar_t* bundleDoneFmt;    // path, hours, events, csv rows, sha256
    const wchar_t* bundleFailMsg;
};

const LangPack LANG_PT = {
    L"WheaSentinel — Telemetria, Compliance & Fleet (v2.4.0)",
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
    L"Config",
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
    L"Configura\u00e7\u00f5es (Modal)",
    L"Editar Configuração (config.ini)",
    L"Recarregar config.ini",
    L"Abrir Log de Eventos",
    L"Sair",
    L"WheaSentinel — Alerta de Barramento PCIe!",
    L"WheaSentinel — Alerta Térmico Crítico!",
    L"Exportar Pacote de Evid\u00eancias (ZIP)",
    L"WheaSentinel \u2014 Pacote de Evid\u00eancias",
    L"Pacote de evid\u00eancias gerado:\n%s\n\nJanela: \u00faltimas %d h\nEventos do sistema: %d\nLinhas de telemetria CSV: %d\n\nSHA-256 do ZIP:\n%s",
    L"N\u00e3o foi poss\u00edvel gravar o pacote de evid\u00eancias em C:\\tmp."
};

const LangPack LANG_EN = {
    L"WheaSentinel — Telemetry, Compliance & Fleet (v2.4.0)",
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
    L"Cfg",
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
    L"Settings (Modal)",
    L"Edit Configuration (config.ini)",
    L"Reload config.ini",
    L"Open Event Log",
    L"Exit",
    L"WheaSentinel — PCIe Bus Error Detected!",
    L"WheaSentinel — Critical Thermal Alert!",
    L"Export Evidence Bundle (ZIP)",
    L"WheaSentinel \u2014 Evidence Bundle",
    L"Evidence bundle created:\n%s\n\nWindow: last %d h\nSystem events: %d\nCSV telemetry rows: %d\n\nZIP SHA-256:\n%s",
    L"Could not write the evidence bundle to C:\\tmp."
};

const LangPack LANG_ES = {
    L"WheaSentinel \u2014 Telemetr\u00eda, Cumplimiento y Flota (v2.4.0)",
    L"MONITOR DE RENDIMIENTO",
    L"Sensores: Kernel + GPU",
    L"Sensores: Parcial",
    L"CPU Intel MSR",
    L"CPU AMD SMU",
    L"Term\u00f3metro %s (ADL)",
    L"Term\u00f3metro %s (NVML)",
    L"M\u00edn: %.0f\u00b0  |  Prom: %.1f\u00b0  |  M\u00e1x: %.0f\u00b0",
    L"Esperando al controlador...",
    L"SSD NVMe (%s):   %.0f \u00b0C  (M\u00e1x: %.0f \u00b0C)",
    L"SSD NVMe (%d unidades):   Pico %.0f \u00b0C  (M\u00e1x: %.0f \u00b0C)",
    L"Almacenamiento NVMe:   Sin sensor t\u00e9rmico S.M.A.R.T.",
    L"ALERTA WHEA: \u00a1%d error(es) detectado(s)!",
    L"WHEA PCIe (ID 17): 0 errores nuevos",
    L"Bus estable (DEV_AAE0 filtrado)",
    L"CR\u00cdTICO: \u00a1%d fallo(s) del sistema!",
    L"Sistema (Cr\u00edticos): 0 incidencias",
    L"Sin fallos de Kernel-Power ni BugCheck",
    L"Actualizado: %s",
    L"Iniciando...",
    L"Log",
    L"Borrar",
    L"Cumplim.",
    L"ES",
    L"Config",
    L"Alertas borradas a las %s",
    L"Monitorizaci\u00f3n limpia",
    L"[%s] %s (%s)",
    L"[%s] Error PCIe detectado (RecordId %llu)",
    L"[%s] Fallo cr\u00edtico (RecordId %llu)",
    L"[INFO] Archivo de registro creado.",
    L"Mostrar / Ocultar panel",
    L"Superposici\u00f3n OSD transparente (clic a trav\u00e9s)",
    L"Registro CSV continuo de telemetr\u00eda",
    L"Borrar alertas",
    L"Ignorar dispositivo (%s)",
    L"Exportar informe de cumplimiento (HTML)",
    L"Probar alerta de flota (Webhook / Syslog)",
    L"Configuraci\u00f3n (ventana)",
    L"Editar configuraci\u00f3n (config.ini)",
    L"Recargar config.ini",
    L"Abrir registro de eventos",
    L"Salir",
    L"WheaSentinel \u2014 \u00a1Error de bus PCIe detectado!",
    L"WheaSentinel \u2014 \u00a1Alerta t\u00e9rmica cr\u00edtica!",
    L"Exportar paquete de evidencias (ZIP)",
    L"WheaSentinel \u2014 Paquete de evidencias",
    L"Paquete de evidencias creado:\n%s\n\nVentana: \u00faltimas %d h\nEventos del sistema: %d\nFilas de telemetr\u00eda CSV: %d\n\nSHA-256 del ZIP:\n%s",
    L"No se pudo escribir el paquete de evidencias en C:\\tmp."
};

const LangPack LANG_FR = {
    L"WheaSentinel \u2014 T\u00e9l\u00e9m\u00e9trie, Conformit\u00e9 et Flotte (v2.4.0)",
    L"MONITEUR DE PERFORMANCE",
    L"Capteurs : Noyau + GPU",
    L"Capteurs : Partiel",
    L"CPU Intel MSR",
    L"CPU AMD SMU",
    L"Thermom\u00e8tre %s (ADL)",
    L"Thermom\u00e8tre %s (NVML)",
    L"Min : %.0f\u00b0  |  Moy : %.1f\u00b0  |  Max : %.0f\u00b0",
    L"En attente du pilote...",
    L"SSD NVMe (%s) :   %.0f \u00b0C  (Max : %.0f \u00b0C)",
    L"SSD NVMe (%d disques) :   Pic %.0f \u00b0C  (Max : %.0f \u00b0C)",
    L"Stockage NVMe :   Aucun capteur thermique S.M.A.R.T.",
    L"ALERTE WHEA : %d erreur(s) d\u00e9tect\u00e9e(s) !",
    L"WHEA PCIe (ID 17) : 0 nouvelle erreur",
    L"Bus stable (DEV_AAE0 filtr\u00e9)",
    L"CRITIQUE : %d d\u00e9faillance(s) syst\u00e8me !",
    L"Syst\u00e8me (Critiques) : 0 occurrence",
    L"Aucune d\u00e9faillance Kernel-Power ou BugCheck",
    L"Mis \u00e0 jour : %s",
    L"D\u00e9marrage...",
    L"Log",
    L"Effacer",
    L"Conform.",
    L"FR",
    L"Config",
    L"Alertes effac\u00e9es \u00e0 %s",
    L"Surveillance propre",
    L"[%s] %s (%s)",
    L"[%s] Erreur PCIe d\u00e9tect\u00e9e (RecordId %llu)",
    L"[%s] D\u00e9faillance critique (RecordId %llu)",
    L"[INFO] Fichier journal cr\u00e9\u00e9.",
    L"Afficher / Masquer le panneau",
    L"Surimpression OSD transparente (clic traversant)",
    L"Journal CSV de t\u00e9l\u00e9m\u00e9trie continu",
    L"Effacer les alertes",
    L"Ignorer le p\u00e9riph\u00e9rique (%s)",
    L"Exporter le rapport de conformit\u00e9 (HTML)",
    L"Tester l'alerte de flotte (Webhook / Syslog)",
    L"Param\u00e8tres (fen\u00eatre)",
    L"Modifier la configuration (config.ini)",
    L"Recharger config.ini",
    L"Ouvrir le journal d'\u00e9v\u00e9nements",
    L"Quitter",
    L"WheaSentinel \u2014 Erreur de bus PCIe d\u00e9tect\u00e9e !",
    L"WheaSentinel \u2014 Alerte thermique critique !",
    L"Exporter le dossier de preuves (ZIP)",
    L"WheaSentinel \u2014 Dossier de preuves",
    L"Dossier de preuves cr\u00e9\u00e9 :\n%s\n\nFen\u00eatre : %d derni\u00e8res h\n\u00c9v\u00e9nements syst\u00e8me : %d\nLignes de t\u00e9l\u00e9m\u00e9trie CSV : %d\n\nSHA-256 du ZIP :\n%s",
    L"Impossible d'\u00e9crire le dossier de preuves dans C:\\tmp."
};

const LangPack LANG_DE = {
    L"WheaSentinel \u2014 Telemetrie, Compliance & Flotte (v2.4.0)",
    L"LEISTUNGSMONITOR",
    L"Sensoren: Kernel + GPU",
    L"Sensoren: Teilweise",
    L"CPU Intel MSR",
    L"CPU AMD SMU",
    L"%s-Thermometer (ADL)",
    L"%s-Thermometer (NVML)",
    L"Min: %.0f\u00b0  |  \u00d8: %.1f\u00b0  |  Max: %.0f\u00b0",
    L"Warte auf Treiber...",
    L"NVMe-SSD (%s):   %.0f \u00b0C  (Max: %.0f \u00b0C)",
    L"NVMe-SSDs (%d Laufwerke):   Spitze %.0f \u00b0C  (Max: %.0f \u00b0C)",
    L"NVMe-Speicher:   Kein S.M.A.R.T.-Temperatursensor",
    L"WHEA-ALARM: %d Fehler erkannt!",
    L"WHEA PCIe (ID 17): 0 neue Fehler",
    L"Bus stabil (DEV_AAE0 gefiltert)",
    L"KRITISCH: %d Systemfehler!",
    L"System (Kritisch): 0 Vorf\u00e4lle",
    L"Keine Kernel-Power- oder BugCheck-Fehler",
    L"Aktualisiert: %s",
    L"Starte...",
    L"Log",
    L"Reset",
    L"Compliance",
    L"DE",
    L"Config",
    L"Alarme um %s zur\u00fcckgesetzt",
    L"\u00dcberwachung sauber",
    L"[%s] %s (%s)",
    L"[%s] PCIe-Fehler erkannt (RecordId %llu)",
    L"[%s] Kritischer Fehler (RecordId %llu)",
    L"[INFO] Protokolldatei erstellt.",
    L"Panel anzeigen / ausblenden",
    L"Transparentes OSD-Overlay (Click-Through)",
    L"Kontinuierliches CSV-Telemetrieprotokoll",
    L"Alarme zur\u00fccksetzen",
    L"Ger\u00e4t ignorieren (%s)",
    L"Compliance-Bericht exportieren (HTML)",
    L"Flottenalarm testen (Webhook / Syslog)",
    L"Einstellungen (Dialog)",
    L"Konfiguration bearbeiten (config.ini)",
    L"config.ini neu laden",
    L"Ereignisprotokoll \u00f6ffnen",
    L"Beenden",
    L"WheaSentinel \u2014 PCIe-Busfehler erkannt!",
    L"WheaSentinel \u2014 Kritischer Temperaturalarm!",
    L"Beweispaket exportieren (ZIP)",
    L"WheaSentinel \u2014 Beweispaket",
    L"Beweispaket erstellt:\n%s\n\nZeitfenster: letzte %d h\nSystemereignisse: %d\nCSV-Telemetriezeilen: %d\n\nSHA-256 der ZIP:\n%s",
    L"Das Beweispaket konnte nicht nach C:\\tmp geschrieben werden."
};

const LangPack LANG_ZH = {
    L"WheaSentinel \u2014 \u9065\u6d4b\u3001\u5408\u89c4\u4e0e\u8bbe\u5907\u7fa4 (v2.4.0)",
    L"\u6027\u80fd\u76d1\u89c6\u5668",
    L"\u4f20\u611f\u5668\uff1a\u5185\u6838 + GPU",
    L"\u4f20\u611f\u5668\uff1a\u90e8\u5206\u53ef\u7528",
    L"CPU Intel MSR",
    L"CPU AMD SMU",
    L"%s \u6e29\u5ea6\u8ba1 (ADL)",
    L"%s \u6e29\u5ea6\u8ba1 (NVML)",
    L"\u6700\u4f4e\uff1a%.0f\u00b0  |  \u5e73\u5747\uff1a%.1f\u00b0  |  \u6700\u9ad8\uff1a%.0f\u00b0",
    L"\u6b63\u5728\u7b49\u5f85\u9a71\u52a8\u7a0b\u5e8f...",
    L"NVMe \u56fa\u6001\u786c\u76d8 (%s)\uff1a   %.0f \u00b0C  (\u6700\u9ad8\uff1a%.0f \u00b0C)",
    L"NVMe \u56fa\u6001\u786c\u76d8\uff08%d \u4e2a\uff09\uff1a   \u5cf0\u503c %.0f \u00b0C  (\u6700\u9ad8\uff1a%.0f \u00b0C)",
    L"NVMe \u5b58\u50a8\uff1a   \u65e0 S.M.A.R.T. \u6e29\u5ea6\u4f20\u611f\u5668",
    L"WHEA \u8b66\u62a5\uff1a\u68c0\u6d4b\u5230 %d \u4e2a\u9519\u8bef\uff01",
    L"WHEA PCIe (ID 17)\uff1a0 \u4e2a\u65b0\u9519\u8bef",
    L"\u603b\u7ebf\u7a33\u5b9a\uff08\u5df2\u8fc7\u6ee4 DEV_AAE0\uff09",
    L"\u4e25\u91cd\uff1a%d \u4e2a\u7cfb\u7edf\u6545\u969c\uff01",
    L"\u7cfb\u7edf\uff08\u4e25\u91cd\uff09\uff1a0 \u6b21",
    L"\u65e0 Kernel-Power \u6216 BugCheck \u6545\u969c",
    L"\u66f4\u65b0\u65f6\u95f4\uff1a%s",
    L"\u6b63\u5728\u542f\u52a8...",
    L"\u65e5\u5fd7",
    L"\u6e05\u96f6",
    L"\u5408\u89c4",
    L"ZH",
    L"\u8bbe\u7f6e",
    L"\u8b66\u62a5\u5df2\u4e8e %s \u6e05\u96f6",
    L"\u76d1\u63a7\u6b63\u5e38",
    L"[%s] %s (%s)",
    L"[%s] \u68c0\u6d4b\u5230 PCIe \u9519\u8bef (RecordId %llu)",
    L"[%s] \u4e25\u91cd\u6545\u969c (RecordId %llu)",
    L"[INFO] \u5df2\u521b\u5efa\u65e5\u5fd7\u6587\u4ef6\u3002",
    L"\u663e\u793a / \u9690\u85cf\u9762\u677f",
    L"\u900f\u660e OSD \u53e0\u52a0\u5c42\uff08\u70b9\u51fb\u7a7f\u900f\uff09",
    L"\u8fde\u7eed CSV \u9065\u6d4b\u8bb0\u5f55",
    L"\u6e05\u9664\u8b66\u62a5",
    L"\u5ffd\u7565\u8bbe\u5907 (%s)",
    L"\u5bfc\u51fa\u5408\u89c4\u62a5\u544a (HTML)",
    L"\u6d4b\u8bd5\u8bbe\u5907\u7fa4\u8b66\u62a5 (Webhook / Syslog)",
    L"\u8bbe\u7f6e\uff08\u5bf9\u8bdd\u6846\uff09",
    L"\u7f16\u8f91\u914d\u7f6e (config.ini)",
    L"\u91cd\u65b0\u52a0\u8f7d config.ini",
    L"\u6253\u5f00\u4e8b\u4ef6\u65e5\u5fd7",
    L"\u9000\u51fa",
    L"WheaSentinel \u2014 \u68c0\u6d4b\u5230 PCIe \u603b\u7ebf\u9519\u8bef\uff01",
    L"WheaSentinel \u2014 \u4e25\u91cd\u6e29\u5ea6\u8b66\u62a5\uff01",
    L"\u5bfc\u51fa\u8bc1\u636e\u5305 (ZIP)",
    L"WheaSentinel \u2014 \u8bc1\u636e\u5305",
    L"\u8bc1\u636e\u5305\u5df2\u521b\u5efa\uff1a\n%s\n\n\u65f6\u95f4\u7a97\u53e3\uff1a\u6700\u8fd1 %d \u5c0f\u65f6\n\u7cfb\u7edf\u4e8b\u4ef6\uff1a%d\nCSV \u9065\u6d4b\u884c\u6570\uff1a%d\n\nZIP \u7684 SHA-256\uff1a\n%s",
    L"\u65e0\u6cd5\u5c06\u8bc1\u636e\u5305\u5199\u5165 C:\\tmp\u3002"
};

const LangPack LANG_JA = {
    L"WheaSentinel \u2014 \u30c6\u30ec\u30e1\u30c8\u30ea\u30fb\u30b3\u30f3\u30d7\u30e9\u30a4\u30a2\u30f3\u30b9\u30fb\u30d5\u30ea\u30fc\u30c8 (v2.4.0)",
    L"\u30d1\u30d5\u30a9\u30fc\u30de\u30f3\u30b9\u30e2\u30cb\u30bf\u30fc",
    L"\u30bb\u30f3\u30b5\u30fc: \u30ab\u30fc\u30cd\u30eb + GPU",
    L"\u30bb\u30f3\u30b5\u30fc: \u4e00\u90e8\u306e\u307f",
    L"CPU Intel MSR",
    L"CPU AMD SMU",
    L"%s \u6e29\u5ea6\u8a08 (ADL)",
    L"%s \u6e29\u5ea6\u8a08 (NVML)",
    L"\u6700\u5c0f: %.0f\u00b0  |  \u5e73\u5747: %.1f\u00b0  |  \u6700\u5927: %.0f\u00b0",
    L"\u30c9\u30e9\u30a4\u30d0\u30fc\u3092\u5f85\u6a5f\u4e2d...",
    L"NVMe SSD (%s):   %.0f \u00b0C  (\u6700\u5927: %.0f \u00b0C)",
    L"NVMe SSD (%d \u53f0):   \u30d4\u30fc\u30af %.0f \u00b0C  (\u6700\u5927: %.0f \u00b0C)",
    L"NVMe \u30b9\u30c8\u30ec\u30fc\u30b8:   S.M.A.R.T. \u6e29\u5ea6\u30bb\u30f3\u30b5\u30fc\u306a\u3057",
    L"WHEA \u8b66\u544a: %d \u4ef6\u306e\u30a8\u30e9\u30fc\u3092\u691c\u51fa\u3057\u307e\u3057\u305f!",
    L"WHEA PCIe (ID 17): \u65b0\u898f\u30a8\u30e9\u30fc 0 \u4ef6",
    L"\u30d0\u30b9\u5b89\u5b9a (DEV_AAE0 \u3092\u9664\u5916)",
    L"\u91cd\u5927: \u30b7\u30b9\u30c6\u30e0\u969c\u5bb3 %d \u4ef6!",
    L"\u30b7\u30b9\u30c6\u30e0 (\u91cd\u5927): 0 \u4ef6",
    L"Kernel-Power / BugCheck \u306e\u969c\u5bb3\u306a\u3057",
    L"\u66f4\u65b0: %s",
    L"\u8d77\u52d5\u4e2d...",
    L"\u30ed\u30b0",
    L"\u30ea\u30bb\u30c3\u30c8",
    L"\u30b3\u30f3\u30d7\u30e9",
    L"JA",
    L"\u8a2d\u5b9a",
    L"%s \u306b\u30a2\u30e9\u30fc\u30c8\u3092\u30ea\u30bb\u30c3\u30c8\u3057\u307e\u3057\u305f",
    L"\u76e3\u8996\u306f\u6b63\u5e38\u3067\u3059",
    L"[%s] %s (%s)",
    L"[%s] PCIe \u30a8\u30e9\u30fc\u3092\u691c\u51fa (RecordId %llu)",
    L"[%s] \u91cd\u5927\u306a\u969c\u5bb3 (RecordId %llu)",
    L"[INFO] \u30ed\u30b0\u30d5\u30a1\u30a4\u30eb\u3092\u4f5c\u6210\u3057\u307e\u3057\u305f\u3002",
    L"\u30d1\u30cd\u30eb\u306e\u8868\u793a / \u975e\u8868\u793a",
    L"\u900f\u904e OSD \u30aa\u30fc\u30d0\u30fc\u30ec\u30a4 (\u30af\u30ea\u30c3\u30af\u30b9\u30eb\u30fc)",
    L"\u9023\u7d9a CSV \u30c6\u30ec\u30e1\u30c8\u30ea\u30ed\u30b0",
    L"\u30a2\u30e9\u30fc\u30c8\u3092\u30ea\u30bb\u30c3\u30c8",
    L"\u30c7\u30d0\u30a4\u30b9\u3092\u7121\u8996 (%s)",
    L"\u30b3\u30f3\u30d7\u30e9\u30a4\u30a2\u30f3\u30b9\u30ec\u30dd\u30fc\u30c8\u3092\u51fa\u529b (HTML)",
    L"\u30d5\u30ea\u30fc\u30c8\u30a2\u30e9\u30fc\u30c8\u3092\u30c6\u30b9\u30c8 (Webhook / Syslog)",
    L"\u8a2d\u5b9a (\u30c0\u30a4\u30a2\u30ed\u30b0)",
    L"\u69cb\u6210\u3092\u7de8\u96c6 (config.ini)",
    L"config.ini \u3092\u518d\u8aad\u307f\u8fbc\u307f",
    L"\u30a4\u30d9\u30f3\u30c8\u30ed\u30b0\u3092\u958b\u304f",
    L"\u7d42\u4e86",
    L"WheaSentinel \u2014 PCIe \u30d0\u30b9\u30a8\u30e9\u30fc\u3092\u691c\u51fa!",
    L"WheaSentinel \u2014 \u91cd\u5927\u306a\u6e29\u5ea6\u8b66\u544a!",
    L"\u8a3c\u62e0\u30d1\u30c3\u30b1\u30fc\u30b8\u3092\u51fa\u529b (ZIP)",
    L"WheaSentinel \u2014 \u8a3c\u62e0\u30d1\u30c3\u30b1\u30fc\u30b8",
    L"\u8a3c\u62e0\u30d1\u30c3\u30b1\u30fc\u30b8\u3092\u4f5c\u6210\u3057\u307e\u3057\u305f:\n%s\n\n\u5bfe\u8c61\u671f\u9593: \u76f4\u8fd1 %d \u6642\u9593\n\u30b7\u30b9\u30c6\u30e0\u30a4\u30d9\u30f3\u30c8: %d\nCSV \u30c6\u30ec\u30e1\u30c8\u30ea\u884c\u6570: %d\n\nZIP \u306e SHA-256:\n%s",
    L"\u8a3c\u62e0\u30d1\u30c3\u30b1\u30fc\u30b8\u3092 C:\\tmp \u306b\u66f8\u304d\u8fbc\u3081\u307e\u305b\u3093\u3067\u3057\u305f\u3002"
};

const LangPack LANG_RU = {
    L"WheaSentinel \u2014 \u0422\u0435\u043b\u0435\u043c\u0435\u0442\u0440\u0438\u044f, \u0441\u043e\u043e\u0442\u0432\u0435\u0442\u0441\u0442\u0432\u0438\u0435 \u0438 \u043f\u0430\u0440\u043a (v2.4.0)",
    L"\u041c\u041e\u041d\u0418\u0422\u041e\u0420 \u041f\u0420\u041e\u0418\u0417\u0412\u041e\u0414\u0418\u0422\u0415\u041b\u042c\u041d\u041e\u0421\u0422\u0418",
    L"\u0414\u0430\u0442\u0447\u0438\u043a\u0438: \u044f\u0434\u0440\u043e + GPU",
    L"\u0414\u0430\u0442\u0447\u0438\u043a\u0438: \u0447\u0430\u0441\u0442\u0438\u0447\u043d\u043e",
    L"CPU Intel MSR",
    L"CPU AMD SMU",
    L"\u0422\u0435\u0440\u043c\u043e\u043c\u0435\u0442\u0440 %s (ADL)",
    L"\u0422\u0435\u0440\u043c\u043e\u043c\u0435\u0442\u0440 %s (NVML)",
    L"\u041c\u0438\u043d: %.0f\u00b0  |  \u0421\u0440\u0435\u0434: %.1f\u00b0  |  \u041c\u0430\u043a\u0441: %.0f\u00b0",
    L"\u041e\u0436\u0438\u0434\u0430\u043d\u0438\u0435 \u0434\u0440\u0430\u0439\u0432\u0435\u0440\u0430...",
    L"NVMe SSD (%s):   %.0f \u00b0C  (\u041c\u0430\u043a\u0441: %.0f \u00b0C)",
    L"NVMe SSD (%d \u0448\u0442.):   \u041f\u0438\u043a %.0f \u00b0C  (\u041c\u0430\u043a\u0441: %.0f \u00b0C)",
    L"\u041d\u0430\u043a\u043e\u043f\u0438\u0442\u0435\u043b\u044c NVMe:   \u043d\u0435\u0442 \u0434\u0430\u0442\u0447\u0438\u043a\u0430 \u0442\u0435\u043c\u043f\u0435\u0440\u0430\u0442\u0443\u0440\u044b S.M.A.R.T.",
    L"\u0422\u0420\u0415\u0412\u041e\u0413\u0410 WHEA: \u043e\u0431\u043d\u0430\u0440\u0443\u0436\u0435\u043d\u043e \u043e\u0448\u0438\u0431\u043e\u043a: %d!",
    L"WHEA PCIe (ID 17): 0 \u043d\u043e\u0432\u044b\u0445 \u043e\u0448\u0438\u0431\u043e\u043a",
    L"\u0428\u0438\u043d\u0430 \u0441\u0442\u0430\u0431\u0438\u043b\u044c\u043d\u0430 (DEV_AAE0 \u043e\u0442\u0444\u0438\u043b\u044c\u0442\u0440\u043e\u0432\u0430\u043d)",
    L"\u041a\u0420\u0418\u0422\u0418\u0427\u041d\u041e: \u0441\u0438\u0441\u0442\u0435\u043c\u043d\u044b\u0445 \u0441\u0431\u043e\u0435\u0432: %d!",
    L"\u0421\u0438\u0441\u0442\u0435\u043c\u0430 (\u043a\u0440\u0438\u0442\u0438\u0447\u0435\u0441\u043a\u0438\u0435): 0 \u0441\u043b\u0443\u0447\u0430\u0435\u0432",
    L"\u041d\u0435\u0442 \u0441\u0431\u043e\u0435\u0432 Kernel-Power \u0438 BugCheck",
    L"\u041e\u0431\u043d\u043e\u0432\u043b\u0435\u043d\u043e: %s",
    L"\u0417\u0430\u043f\u0443\u0441\u043a...",
    L"\u041b\u043e\u0433",
    L"\u0421\u0431\u0440\u043e\u0441",
    L"\u041e\u0442\u0447\u0451\u0442",
    L"RU",
    L"\u041d\u0430\u0441\u0442\u0440.",
    L"\u0422\u0440\u0435\u0432\u043e\u0433\u0438 \u0441\u0431\u0440\u043e\u0448\u0435\u043d\u044b \u0432 %s",
    L"\u041c\u043e\u043d\u0438\u0442\u043e\u0440\u0438\u043d\u0433 \u0447\u0438\u0441\u0442",
    L"[%s] %s (%s)",
    L"[%s] \u041e\u0431\u043d\u0430\u0440\u0443\u0436\u0435\u043d\u0430 \u043e\u0448\u0438\u0431\u043a\u0430 PCIe (RecordId %llu)",
    L"[%s] \u041a\u0440\u0438\u0442\u0438\u0447\u0435\u0441\u043a\u0438\u0439 \u0441\u0431\u043e\u0439 (RecordId %llu)",
    L"[INFO] \u0424\u0430\u0439\u043b \u0436\u0443\u0440\u043d\u0430\u043b\u0430 \u0441\u043e\u0437\u0434\u0430\u043d.",
    L"\u041f\u043e\u043a\u0430\u0437\u0430\u0442\u044c / \u0441\u043a\u0440\u044b\u0442\u044c \u043f\u0430\u043d\u0435\u043b\u044c",
    L"\u041f\u0440\u043e\u0437\u0440\u0430\u0447\u043d\u044b\u0439 OSD-\u043e\u0432\u0435\u0440\u043b\u0435\u0439 (\u0441\u043a\u0432\u043e\u0437\u043d\u044b\u0435 \u043a\u043b\u0438\u043a\u0438)",
    L"\u041d\u0435\u043f\u0440\u0435\u0440\u044b\u0432\u043d\u044b\u0439 CSV-\u0436\u0443\u0440\u043d\u0430\u043b \u0442\u0435\u043b\u0435\u043c\u0435\u0442\u0440\u0438\u0438",
    L"\u0421\u0431\u0440\u043e\u0441\u0438\u0442\u044c \u0442\u0440\u0435\u0432\u043e\u0433\u0438",
    L"\u0418\u0433\u043d\u043e\u0440\u0438\u0440\u043e\u0432\u0430\u0442\u044c \u0443\u0441\u0442\u0440\u043e\u0439\u0441\u0442\u0432\u043e (%s)",
    L"\u042d\u043a\u0441\u043f\u043e\u0440\u0442 \u043e\u0442\u0447\u0451\u0442\u0430 \u0441\u043e\u043e\u0442\u0432\u0435\u0442\u0441\u0442\u0432\u0438\u044f (HTML)",
    L"\u041f\u0440\u043e\u0432\u0435\u0440\u0438\u0442\u044c \u043e\u043f\u043e\u0432\u0435\u0449\u0435\u043d\u0438\u0435 \u043f\u0430\u0440\u043a\u0430 (Webhook / Syslog)",
    L"\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 (\u043e\u043a\u043d\u043e)",
    L"\u0418\u0437\u043c\u0435\u043d\u0438\u0442\u044c \u043a\u043e\u043d\u0444\u0438\u0433\u0443\u0440\u0430\u0446\u0438\u044e (config.ini)",
    L"\u041f\u0435\u0440\u0435\u0437\u0430\u0433\u0440\u0443\u0437\u0438\u0442\u044c config.ini",
    L"\u041e\u0442\u043a\u0440\u044b\u0442\u044c \u0436\u0443\u0440\u043d\u0430\u043b \u0441\u043e\u0431\u044b\u0442\u0438\u0439",
    L"\u0412\u044b\u0445\u043e\u0434",
    L"WheaSentinel \u2014 \u043e\u0431\u043d\u0430\u0440\u0443\u0436\u0435\u043d\u0430 \u043e\u0448\u0438\u0431\u043a\u0430 \u0448\u0438\u043d\u044b PCIe!",
    L"WheaSentinel \u2014 \u043a\u0440\u0438\u0442\u0438\u0447\u0435\u0441\u043a\u0430\u044f \u0442\u0435\u043c\u043f\u0435\u0440\u0430\u0442\u0443\u0440\u043d\u0430\u044f \u0442\u0440\u0435\u0432\u043e\u0433\u0430!",
    L"\u042d\u043a\u0441\u043f\u043e\u0440\u0442 \u043f\u0430\u043a\u0435\u0442\u0430 \u0434\u043e\u043a\u0430\u0437\u0430\u0442\u0435\u043b\u044c\u0441\u0442\u0432 (ZIP)",
    L"WheaSentinel \u2014 \u041f\u0430\u043a\u0435\u0442 \u0434\u043e\u043a\u0430\u0437\u0430\u0442\u0435\u043b\u044c\u0441\u0442\u0432",
    L"\u041f\u0430\u043a\u0435\u0442 \u0434\u043e\u043a\u0430\u0437\u0430\u0442\u0435\u043b\u044c\u0441\u0442\u0432 \u0441\u043e\u0437\u0434\u0430\u043d:\n%s\n\n\u041f\u0435\u0440\u0438\u043e\u0434: \u043f\u043e\u0441\u043b\u0435\u0434\u043d\u0438\u0435 %d \u0447\n\u0421\u043e\u0431\u044b\u0442\u0438\u0439 \u0441\u0438\u0441\u0442\u0435\u043c\u044b: %d\n\u0421\u0442\u0440\u043e\u043a CSV-\u0442\u0435\u043b\u0435\u043c\u0435\u0442\u0440\u0438\u0438: %d\n\nSHA-256 \u0430\u0440\u0445\u0438\u0432\u0430 ZIP:\n%s",
    L"\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u0437\u0430\u043f\u0438\u0441\u0430\u0442\u044c \u043f\u0430\u043a\u0435\u0442 \u0434\u043e\u043a\u0430\u0437\u0430\u0442\u0435\u043b\u044c\u0441\u0442\u0432 \u0432 C:\\tmp."
};

const LangPack* const LANG_PACKS[] = { &LANG_PT, &LANG_EN, &LANG_ES, &LANG_FR, &LANG_DE, &LANG_ZH, &LANG_JA, &LANG_RU };

AppLang g_lang = AppLang::EN;
const LangPack& L() { return *LANG_PACKS[(int)g_lang]; }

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
HWND g_hwndMain = NULL, g_btnLog = NULL, g_btnZerar = NULL, g_btnExport = NULL, g_btnLang = NULL, g_btnSettings = NULL;
HWND g_hwndSettings = NULL;

NOTIFYICONDATAW g_nid = {};
HICON g_iconGreen = NULL;
HICON g_iconRed = NULL;
bool g_trayIsAlert = false;
bool g_thermalBalloonSent = false;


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
        const wchar_t* val = LANG_INFO[(int)lang].code;
        RegSetValueExW(hKey, L"Language", 0, REG_SZ, reinterpret_cast<const BYTE*>(val), (DWORD)((wcslen(val) + 1) * sizeof(wchar_t)));
        RegCloseKey(hKey);
    }
}

bool LangFromCode(const wchar_t* code, AppLang* out) {
    for (int i = 0; i < LANG_COUNT; ++i) {
        if (_wcsicmp(code, LANG_INFO[i].code) == 0) { *out = (AppLang)i; return true; }
    }
    return false;
}

// First run (no registry value): follow the Windows UI language, English if unsupported.
AppLang DetectSystemLang() {
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
        case LANG_PORTUGUESE: return AppLang::PT;
        case LANG_SPANISH:    return AppLang::ES;
        case LANG_FRENCH:     return AppLang::FR;
        case LANG_GERMAN:     return AppLang::DE;
        case LANG_CHINESE:    return AppLang::ZH;
        case LANG_JAPANESE:   return AppLang::JA;
        case LANG_RUSSIAN:    return AppLang::RU;
        default:              return AppLang::EN;
    }
}

AppLang LoadLangPref() {
    HKEY hKey = NULL;
    AppLang result = DetectSystemLang();
    bool found = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\WheaSentinel", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        wchar_t buf[16] = {};
        DWORD bufSize = sizeof(buf);
        if (RegQueryValueExW(hKey, L"Language", NULL, NULL, reinterpret_cast<LPBYTE>(buf), &bufSize) == ERROR_SUCCESS) {
            AppLang parsed;
            if (LangFromCode(buf, &parsed)) { found = true; result = parsed; }
            else { found = true; result = AppLang::EN; }   // unknown value: legacy behaviour (EN)
        }
        RegCloseKey(hKey);
    }
    if (!found) SaveLangPref(result);
    return result;
}

// ============================================================================
// Daily Event Log (v2.3.0)
// One append-only file per local day: C:\tmp\WheaSentinel_Events_YYYYMMDD.log
// Line format (UTF-8, CRLF):  YYYY-MM-DD HH:MM:SS | LEVEL | TYPE | message
//   LEVEL: INFO, WARN, ERROR, CRIT     TYPE: APP, WHEA, SYSTEM, THERMAL, THROTTLE,
//   USER, CONFIG, FLEET, REPORT. The file is never truncated; [Logs] RetentionDays
//   deletes whole days older than the limit (0 = keep forever).
// The pre-v2.3.0 C:\tmp\historico_erros.log is no longer written but is left untouched.
// ============================================================================
const wchar_t* EVENT_LOG_DIR    = L"C:\\tmp";
const wchar_t* EVENT_LOG_PREFIX = L"WheaSentinel_Events_";

int SystemTimeToYmd(const SYSTEMTIME& st) { return st.wYear * 10000 + st.wMonth * 100 + st.wDay; }

std::wstring EventLogPath(int ymd) {
    wchar_t buf[96];
    swprintf_s(buf, L"%s\\%s%08d.log", EVENT_LOG_DIR, EVENT_LOG_PREFIX, ymd);
    return buf;
}

// Whole days since 1601-01-01 for a YYYYMMDD value (used for retention arithmetic).
long long YmdToDayNumber(int ymd) {
    SYSTEMTIME st = {};
    st.wYear = (WORD)(ymd / 10000); st.wMonth = (WORD)((ymd / 100) % 100); st.wDay = (WORD)(ymd % 100);
    FILETIME ft;
    if (!SystemTimeToFileTime(&st, &ft)) return 0;
    ULONGLONG t = ((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    return (long long)(t / (10000000ULL * 86400ULL));
}

int TodayYmd() { SYSTEMTIME st; GetLocalTime(&st); return SystemTimeToYmd(st); }

bool IsDayWithinRetention(int ymd) {
    if (g_cfg.logRetentionDays <= 0) return true;
    return (YmdToDayNumber(TodayYmd()) - YmdToDayNumber(ymd)) < g_cfg.logRetentionDays;
}

void LogEventAt(const SYSTEMTIME& st, const wchar_t* level, const wchar_t* type, const std::wstring& msg) {
    int ymd = SystemTimeToYmd(st);
    if (!IsDayWithinRetention(ymd)) return;  // e.g. an old offline event about to be purged
    std::wstring clean = msg;
    for (auto& c : clean) if (c == L'\r' || c == L'\n' || c == L'\t') c = L' ';
    wchar_t head[80];
    swprintf_s(head, L"%04d-%02d-%02d %02d:%02d:%02d | %-5s | %-8s | ",
               st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, level, type);
    CreateDirectoryW(EVENT_LOG_DIR, NULL);
    std::ofstream f(WideToUtf8(EventLogPath(ymd)).c_str(), std::ios::app | std::ios::binary);
    if (f.is_open()) f << WideToUtf8(std::wstring(head) + clean) << "\r\n";
}

void LogEvent(const wchar_t* level, const wchar_t* type, const std::wstring& msg) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    LogEventAt(st, level, type, msg);
}

// YYYYMMDD of every WheaSentinel_Events_*.log in C:\tmp, newest first.
std::vector<int> ListEventLogDays() {
    std::vector<int> days;
    WIN32_FIND_DATAW fd;
    std::wstring pattern = std::wstring(EVENT_LOG_DIR) + L"\\" + EVENT_LOG_PREFIX + L"*.log";
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return days;
    size_t pre = wcslen(EVENT_LOG_PREFIX);
    do {
        std::wstring name = fd.cFileName;
        if (name.size() != pre + 12) continue;   // prefix + 8 digits + ".log"
        std::wstring digits = name.substr(pre, 8);
        if (std::all_of(digits.begin(), digits.end(), [](wchar_t c) { return c >= L'0' && c <= L'9'; }))
            days.push_back(_wtoi(digits.c_str()));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(days.rbegin(), days.rend());
    return days;
}

int g_lastPurgeYmd = 0;

// Deletes whole daily event logs older than [Logs] RetentionDays; runs at startup and at midnight.
void PurgeOldEventLogs() {
    g_lastPurgeYmd = TodayYmd();
    if (g_cfg.logRetentionDays <= 0) return;
    int removed = 0;
    for (int ymd : ListEventLogDays()) {
        if (!IsDayWithinRetention(ymd) && DeleteFileW(EventLogPath(ymd).c_str())) removed++;
    }
    if (removed > 0) {
        LogEvent(L"INFO", L"APP", L"Retention: removed " + std::to_wstring(removed) +
                 L" daily event log file(s) older than " + std::to_wstring(g_cfg.logRetentionDays) + L" days");
    }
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

HFONT g_fontTiny = NULL;

// ============================================================================
// 24h Day Charts & Minute History (v2.1.0)
// One bucket per minute of the current day (00:00-23:59), per monitored series.
// Completed minutes are appended to C:\tmp\WheaSentinel_History_YYYYMMDD.csv and
// reloaded at startup, so closing or restarting the app keeps the day's chart.
// ============================================================================
enum HistSlot {
    HS_CPU_LOAD = 0, HS_RAM_PCT, HS_CPU_TEMP, HS_GPU0_LOAD, HS_GPU1_LOAD, HS_GPU_TEMP,
    HS_NVME0, HS_NVME_LAST = HS_NVME0 + 7, HS_COUNT
};
const int HIST_MINUTES = 1440;
const BYTE HIST_EV_WHEA = 0x01, HIST_EV_CRIT = 0x02, HIST_EV_THROTTLE = 0x04, HIST_EV_GPU_THROTTLE = 0x08;

struct HistMinute {
    float sum[HS_COUNT];
    float maxV[HS_COUNT];
    unsigned short cnt[HS_COUNT];
    BYTE events;
};

std::vector<HistMinute> g_hist(HIST_MINUTES);
int g_histDay = 0;          // YYYYMMDD of the buckets in g_hist
int g_histOpenMinute = -1;  // minute still being accumulated (not yet written to disk)

const COLORREF COL_PURPLE = RGB(186, 104, 200);
const int CHART_H    = 46;  // chart card height
const int CHART_STEP = 52;  // card + gap between stacked items

void ResetHistoryBuckets() {
    for (auto& m : g_hist) {
        for (int s = 0; s < HS_COUNT; ++s) { m.sum[s] = 0.0f; m.maxV[s] = 0.0f; m.cnt[s] = 0; }
        m.events = 0;
    }
    g_histOpenMinute = -1;
}

int TodayYmd(SYSTEMTIME& st) {
    GetLocalTime(&st);
    return st.wYear * 10000 + st.wMonth * 100 + st.wDay;
}

std::wstring HistoryCsvPath(int ymd) {
    wchar_t buf[96];
    swprintf_s(buf, L"C:\\tmp\\WheaSentinel_History_%08d.csv", ymd);
    return buf;
}

const char* HIST_SLOT_NAMES[HS_COUNT] = {
    "CPU_Load_Pct", "RAM_Used_Pct", "CPU_Temp_C", "GPU0_Load_Pct", "GPU1_Load_Pct", "GPU_Temp_C",
    "NVMe0_Temp_C", "NVMe1_Temp_C", "NVMe2_Temp_C", "NVMe3_Temp_C",
    "NVMe4_Temp_C", "NVMe5_Temp_C", "NVMe6_Temp_C", "NVMe7_Temp_C"
};

void FlushHistoryMinute(int minute) {
    if (minute < 0 || minute >= HIST_MINUTES || g_histDay == 0) return;
    const HistMinute& m = g_hist[minute];
    bool any = (m.events != 0);
    for (int s = 0; s < HS_COUNT && !any; ++s) any = (m.cnt[s] > 0);
    if (!any) return;

    CreateDirectoryW(L"C:\\tmp", NULL);
    std::wstring path = HistoryCsvPath(g_histDay);
    bool needHeader = (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES);
    std::ofstream f(WideToUtf8(path).c_str(), std::ios::app | std::ios::binary);
    if (!f.is_open()) return;
    if (needHeader) {
        f << "Time";
        for (int s = 0; s < HS_COUNT; ++s) f << "," << HIST_SLOT_NAMES[s] << "_Avg," << HIST_SLOT_NAMES[s] << "_Max";
        f << ",Events\r\n";
    }
    char cell[48];
    snprintf(cell, sizeof(cell), "%02d:%02d", minute / 60, minute % 60);
    f << cell;
    for (int s = 0; s < HS_COUNT; ++s) {
        if (m.cnt[s] > 0) {
            snprintf(cell, sizeof(cell), ",%.1f,%.1f", m.sum[s] / m.cnt[s], m.maxV[s]);
            f << cell;
        } else {
            f << ",,";
        }
    }
    snprintf(cell, sizeof(cell), ",%u\r\n", (unsigned)m.events);
    f << cell;
}

void ClearHistoryBuckets(std::vector<HistMinute>& v) {
    v.assign(HIST_MINUTES, HistMinute());
    for (auto& m : v) {
        for (int s = 0; s < HS_COUNT; ++s) { m.sum[s] = 0.0f; m.maxV[s] = 0.0f; m.cnt[s] = 0; }
        m.events = 0;
    }
}

// Reads a day's history file into 'out'. If a minute appears twice (app restarted
// inside the same minute) the averages are merged and the larger peak is kept.
bool ParseHistoryFile(int ymd, std::vector<HistMinute>& out) {
    std::ifstream f(WideToUtf8(HistoryCsvPath(ymd)).c_str(), std::ios::binary);
    if (!f.is_open()) return false;
    std::string line;
    bool header = true;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (header) { header = false; continue; }
        if (line.size() < 5 || line[2] != ':') continue;
        int hh = atoi(line.substr(0, 2).c_str());
        int mm = atoi(line.substr(3, 2).c_str());
        if (hh < 0 || hh > 23 || mm < 0 || mm > 59) continue;
        HistMinute& m = out[hh * 60 + mm];

        std::vector<std::string> cols;
        size_t start = 0;
        while (true) {
            size_t comma = line.find(',', start);
            cols.push_back(line.substr(start, comma == std::string::npos ? std::string::npos : comma - start));
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
        for (int s = 0; s < HS_COUNT; ++s) {
            size_t ia = 1 + s * 2, im = ia + 1;
            if (im >= cols.size() || cols[ia].empty()) continue;
            float avg = (float)atof(cols[ia].c_str());
            float mx  = cols[im].empty() ? avg : (float)atof(cols[im].c_str());
            if (m.cnt[s] > 0) {
                float prevAvg = m.sum[s] / m.cnt[s];
                m.sum[s] = (prevAvg + avg) / 2.0f;
                m.maxV[s] = std::max(m.maxV[s], mx);
            } else {
                m.sum[s] = avg;
                m.maxV[s] = mx;
            }
            m.cnt[s] = 1;
        }
        size_t ie = 1 + HS_COUNT * 2;
        if (ie < cols.size()) m.events |= (BYTE)atoi(cols[ie].c_str());
    }
    return true;
}

void LoadHistoryForDay(int ymd) {
    ResetHistoryBuckets();
    g_histDay = ymd;
    ParseHistoryFile(ymd, g_hist);
}

void InitDayHistory() {
    SYSTEMTIME st;
    LoadHistoryForDay(TodayYmd(st));
}

void ShutdownDayHistory() {
    FlushHistoryMinute(g_histOpenMinute);
    g_histOpenMinute = -1;
}

void HistAdd(HistMinute& m, int slot, double v) {
    if (slot < 0 || slot >= HS_COUNT) return;
    float fv = (float)v;
    if (m.cnt[slot] == 0 || fv > m.maxV[slot]) m.maxV[slot] = fv;
    m.sum[slot] += fv;
    if (m.cnt[slot] < 65535) m.cnt[slot]++;
}

// Called once per poll tick, after all sensors were refreshed.
void RecordDayHistory(BYTE newEvents) {
    SYSTEMTIME st;
    int ymd = TodayYmd(st);
    if (ymd != g_histDay) {           // midnight (or clock change): close the old day
        FlushHistoryMinute(g_histOpenMinute);
        LoadHistoryForDay(ymd);
    }
    int minute = st.wHour * 60 + st.wMinute;
    if (minute != g_histOpenMinute) {
        FlushHistoryMinute(g_histOpenMinute);
        g_histOpenMinute = minute;
    }
    HistMinute& m = g_hist[minute];

    static bool cpuLoadPrimed = false;   // the first GetSystemTimes() delta is not available yet
    if (cpuLoadPrimed) HistAdd(m, HS_CPU_LOAD, g_cpuLoad);
    cpuLoadPrimed = true;
    if (g_ramTotalGB > 0.0) HistAdd(m, HS_RAM_PCT, g_ramUsedGB * 100.0 / g_ramTotalGB);
    if (g_cpuTemp.hasValue) HistAdd(m, HS_CPU_TEMP, std::max(g_cpuTemp.current, g_hotspotTempC));
    if (!g_gpus.empty())    HistAdd(m, HS_GPU0_LOAD, g_gpus[0].loadPct);
    if (g_gpus.size() > 1)  HistAdd(m, HS_GPU1_LOAD, g_gpus[1].loadPct);
    if (g_gpuThermOnline && g_gpuTemp.hasValue) HistAdd(m, HS_GPU_TEMP, g_gpuTemp.current);
    for (size_t i = 0; i < g_nvmeDrives.size() && i < 8; ++i) {
        const auto& d = g_nvmeDrives[i];  // slot follows \\.\PhysicalDriveN, stable across restarts
        if (d.online && d.driveIndex >= 0 && d.driveIndex < 8) HistAdd(m, HS_NVME0 + d.driveIndex, d.currentC);
    }
    m.events |= newEvents;
}

// ---- Rendering --------------------------------------------------------------
bool DayChartsVisible() { return g_cfg.showDayCharts && !g_cfg.osdMode; }

int DayChartCount() {
    if (!DayChartsVisible()) return 0;
    return 4 + (int)std::min<size_t>(g_nvmeDrives.size(), 8);
}

int DayChartsExtraHeight() { return DayChartCount() * CHART_STEP; }

COLORREF BlendColor(COLORREF a, COLORREF b, double t) {
    return RGB((int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t),
               (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t),
               (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t));
}

struct ChartText {
    const wchar_t* cpuLoad;
    const wchar_t* cpuTemp;
    const wchar_t* gpuLoad;
    const wchar_t* gpuTemp;
    const wchar_t* nvmeFmt;
    const wchar_t* peakFmtTemp;
    const wchar_t* peakFmtPct;
    const wchar_t* noData;
};

const ChartText CHART_PT = {
    L"CPU % (\u00e1rea) / RAM % (linha) \u2014 hoje",
    L"Temperatura da CPU \u2014 hoje",
    L"Carga das GPUs \u2014 hoje",
    L"Temperatura da GPU \u2014 hoje",
    L"NVMe %d: %s \u2014 hoje",
    L"pico %.0f\u00b0C",
    L"pico %.0f%%",
    L"sem dados ainda"
};

const ChartText CHART_EN = {
    L"CPU % (area) / RAM % (line) \u2014 today",
    L"CPU temperature \u2014 today",
    L"GPU load \u2014 today",
    L"GPU temperature \u2014 today",
    L"NVMe %d: %s \u2014 today",
    L"peak %.0f\u00b0C",
    L"peak %.0f%%",
    L"no data yet"
};

const ChartText CHART_ES = {
    L"CPU % (\u00e1rea) / RAM % (l\u00ednea) \u2014 hoy",
    L"Temperatura de la CPU \u2014 hoy",
    L"Carga de la GPU \u2014 hoy",
    L"Temperatura de la GPU \u2014 hoy",
    L"NVMe %d: %s \u2014 hoy",
    L"pico %.0f\u00b0C",
    L"pico %.0f%%",
    L"a\u00fan sin datos"
};

const ChartText CHART_FR = {
    L"CPU % (aire) / RAM % (ligne) \u2014 aujourd'hui",
    L"Temp\u00e9rature du CPU \u2014 aujourd'hui",
    L"Charge du GPU \u2014 aujourd'hui",
    L"Temp\u00e9rature du GPU \u2014 aujourd'hui",
    L"NVMe %d : %s \u2014 aujourd'hui",
    L"pic %.0f\u00b0C",
    L"pic %.0f%%",
    L"pas encore de donn\u00e9es"
};

const ChartText CHART_DE = {
    L"CPU % (Fl\u00e4che) / RAM % (Linie) \u2014 heute",
    L"CPU-Temperatur \u2014 heute",
    L"GPU-Auslastung \u2014 heute",
    L"GPU-Temperatur \u2014 heute",
    L"NVMe %d: %s \u2014 heute",
    L"Spitze %.0f\u00b0C",
    L"Spitze %.0f%%",
    L"noch keine Daten"
};

const ChartText CHART_ZH = {
    L"CPU %\uff08\u9762\u79ef\uff09/ \u5185\u5b58 %\uff08\u6298\u7ebf\uff09\u2014 \u4eca\u5929",
    L"CPU \u6e29\u5ea6 \u2014 \u4eca\u5929",
    L"GPU \u8d1f\u8f7d \u2014 \u4eca\u5929",
    L"GPU \u6e29\u5ea6 \u2014 \u4eca\u5929",
    L"NVMe %d\uff1a%s \u2014 \u4eca\u5929",
    L"\u5cf0\u503c %.0f\u00b0C",
    L"\u5cf0\u503c %.0f%%",
    L"\u6682\u65e0\u6570\u636e"
};

const ChartText CHART_JA = {
    L"CPU % (\u9762) / RAM % (\u7dda) \u2014 \u4eca\u65e5",
    L"CPU \u6e29\u5ea6 \u2014 \u4eca\u65e5",
    L"GPU \u8ca0\u8377 \u2014 \u4eca\u65e5",
    L"GPU \u6e29\u5ea6 \u2014 \u4eca\u65e5",
    L"NVMe %d: %s \u2014 \u4eca\u65e5",
    L"\u30d4\u30fc\u30af %.0f\u00b0C",
    L"\u30d4\u30fc\u30af %.0f%%",
    L"\u30c7\u30fc\u30bf\u306a\u3057"
};

const ChartText CHART_RU = {
    L"CPU % (\u043e\u0431\u043b\u0430\u0441\u0442\u044c) / RAM % (\u043b\u0438\u043d\u0438\u044f) \u2014 \u0441\u0435\u0433\u043e\u0434\u043d\u044f",
    L"\u0422\u0435\u043c\u043f\u0435\u0440\u0430\u0442\u0443\u0440\u0430 CPU \u2014 \u0441\u0435\u0433\u043e\u0434\u043d\u044f",
    L"\u0417\u0430\u0433\u0440\u0443\u0437\u043a\u0430 GPU \u2014 \u0441\u0435\u0433\u043e\u0434\u043d\u044f",
    L"\u0422\u0435\u043c\u043f\u0435\u0440\u0430\u0442\u0443\u0440\u0430 GPU \u2014 \u0441\u0435\u0433\u043e\u0434\u043d\u044f",
    L"NVMe %d: %s \u2014 \u0441\u0435\u0433\u043e\u0434\u043d\u044f",
    L"\u043f\u0438\u043a %.0f\u00b0C",
    L"\u043f\u0438\u043a %.0f%%",
    L"\u0434\u0430\u043d\u043d\u044b\u0445 \u043f\u043e\u043a\u0430 \u043d\u0435\u0442"
};

const ChartText* const CHART_PACKS[] = { &CHART_PT, &CHART_EN, &CHART_ES, &CHART_FR, &CHART_DE, &CHART_ZH, &CHART_JA, &CHART_RU };

const ChartText& CT() { return *CHART_PACKS[(int)g_lang]; }

void RegisterChartHit(int x, int y, int w, int h, const wchar_t* title, int areaSlot, int lineSlot,
                      double lo, double hi, double threshold, COLORREF areaCol, COLORREF lineCol, bool isTemp);

// Draws one 24h chart card. areaSlot is filled (per-minute average) with its
// per-minute peak as a brighter line; lineSlot (optional) is drawn as a second line.
void DrawDayChart(HDC hdc, int x, int y, int w, int h, const wchar_t* title,
                  int areaSlot, int lineSlot, double lo, double hi, double threshold,
                  COLORREF areaCol, COLORREF lineCol, bool isTemp) {
    RegisterChartHit(x, y, w, h, title, areaSlot, lineSlot, lo, hi, threshold, areaCol, lineCol, isTemp);  // click to expand
    HBRUSH brCard = CreateSolidBrush(COL_CARD);
    RECT rcCard = { x, y, x + w, y + h };
    FillRect(hdc, &rcCard, brCard);
    DeleteObject(brCard);

    const int px = x + 6, pw = w - 12;
    const int py = y + 15, ph = h - 27;        // plot area
    const int labelY = py + ph + 1;
    auto valToY = [&](double v) {
        double t = (v - lo) / (hi - lo);
        t = std::max(0.0, std::min(1.0, t));
        return py + ph - (int)std::lround(t * ph);
    };

    // Plot background + 3h grid
    HBRUSH brPlot = CreateSolidBrush(BlendColor(COL_CARD, COL_BG, 0.6));
    RECT rcPlot = { px, py, px + pw, py + ph };
    FillRect(hdc, &rcPlot, brPlot);
    DeleteObject(brPlot);

    HPEN penGrid = CreatePen(PS_SOLID, 1, COL_TRACK);
    HPEN oldPen = (HPEN)SelectObject(hdc, penGrid);
    for (int hr = 3; hr < 24; hr += 3) {
        int gx = px + hr * pw / 24;
        MoveToEx(hdc, gx, py, NULL);
        LineTo(hdc, gx, py + ph);
    }

    // Aggregate minutes into pixel columns
    double dayPeak = -1.0;
    bool anyData = false;
    std::vector<int> colAvgY(pw, -1), colMaxY(pw, -1), colLineY(pw, -1);
    std::vector<BYTE> colEv(pw, 0);
    for (int c = 0; c < pw; ++c) {
        int m0 = c * HIST_MINUTES / pw;
        int m1 = std::max(m0 + 1, (c + 1) * HIST_MINUTES / pw);
        double aSum = 0.0, aMax = -1e9, lSum = 0.0;
        int aN = 0, lN = 0;
        for (int mi = m0; mi < m1 && mi < HIST_MINUTES; ++mi) {
            const HistMinute& m = g_hist[mi];
            colEv[c] |= m.events;
            if (m.cnt[areaSlot] > 0) {
                aSum += m.sum[areaSlot] / m.cnt[areaSlot];
                aMax = std::max(aMax, (double)m.maxV[areaSlot]);
                aN++;
            }
            if (lineSlot >= 0 && m.cnt[lineSlot] > 0) {
                lSum += m.sum[lineSlot] / m.cnt[lineSlot];
                lN++;
            }
        }
        if (aN > 0) {
            anyData = true;
            colAvgY[c] = valToY(aSum / aN);
            colMaxY[c] = valToY(aMax);
            dayPeak = std::max(dayPeak, aMax);
        }
        if (lN > 0) colLineY[c] = valToY(lSum / lN);
    }

    // Event markers (behind the data): WHEA red, critical purple, throttling orange
    for (int c = 0; c < pw; ++c) {
        if (!colEv[c]) continue;
        COLORREF ec = (colEv[c] & HIST_EV_WHEA) ? COL_RED_TXT : ((colEv[c] & HIST_EV_CRIT) ? COL_PURPLE : COL_ORANGE);
        HPEN pe = CreatePen(PS_SOLID, 1, BlendColor(COL_CARD, ec, 0.7));
        SelectObject(hdc, pe);
        MoveToEx(hdc, px + c, py, NULL);
        LineTo(hdc, px + c, py + ph);
        SelectObject(hdc, penGrid);
        DeleteObject(pe);
    }

    // Area (average)
    HPEN penArea = CreatePen(PS_SOLID, 1, BlendColor(COL_CARD, areaCol, 0.45));
    SelectObject(hdc, penArea);
    for (int c = 0; c < pw; ++c) {
        if (colAvgY[c] < 0) continue;
        MoveToEx(hdc, px + c, py + ph, NULL);
        LineTo(hdc, px + c, colAvgY[c]);
    }

    // Peak line + secondary line, broken where there is no data
    auto drawSeries = [&](const std::vector<int>& ys, COLORREF col) {
        HPEN pen = CreatePen(PS_SOLID, 1, col);
        SelectObject(hdc, pen);
        bool down = false;
        for (int c = 0; c < pw; ++c) {
            if (ys[c] < 0) { down = false; continue; }
            if (!down) { MoveToEx(hdc, px + c, ys[c], NULL); down = true; }
            LineTo(hdc, px + c + 1, ys[c]);
        }
        SelectObject(hdc, penGrid);
        DeleteObject(pen);
    };
    drawSeries(colMaxY, areaCol);
    if (lineSlot >= 0) drawSeries(colLineY, lineCol);

    // Alert threshold (dashed)
    if (threshold > lo && threshold < hi) {
        HPEN penThr = CreatePen(PS_DOT, 1, COL_RED_TXT);
        SelectObject(hdc, penThr);
        SetBkMode(hdc, TRANSPARENT);
        int ty = valToY(threshold);
        MoveToEx(hdc, px, ty, NULL);
        LineTo(hdc, px + pw, ty);
        SelectObject(hdc, penGrid);
        DeleteObject(penThr);
    }

    // "Now" marker
    SYSTEMTIME st;
    GetLocalTime(&st);
    int nowX = px + (st.wHour * 60 + st.wMinute) * pw / HIST_MINUTES;
    HPEN penNow = CreatePen(PS_SOLID, 1, COL_BLUE);
    SelectObject(hdc, penNow);
    MoveToEx(hdc, nowX, py, NULL);
    LineTo(hdc, nowX, py + ph);
    SelectObject(hdc, oldPen);
    DeleteObject(penNow);
    DeleteObject(penArea);
    DeleteObject(penGrid);

    // Labels
    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, g_fontTiny ? g_fontTiny : g_fontSmall);
    SetTextColor(hdc, COL_DIM);
    TextOutW(hdc, px, y + 2, title, (int)wcslen(title));

    wchar_t peakBuf[48];
    if (anyData) swprintf_s(peakBuf, isTemp ? CT().peakFmtTemp : CT().peakFmtPct, dayPeak);
    else wcscpy_s(peakBuf, CT().noData);
    bool peakHot = anyData && threshold > 0.0 && dayPeak >= threshold;
    SetTextColor(hdc, peakHot ? COL_RED_TXT : COL_MUTED);
    RECT rcPeak = { px, y + 2, px + pw, y + 14 };
    DrawTextW(hdc, peakBuf, -1, &rcPeak, DT_RIGHT | DT_SINGLELINE);

    SetTextColor(hdc, COL_DIM);
    const wchar_t* hourLbl[5] = { L"0h", L"6h", L"12h", L"18h", L"24h" };
    for (int i = 0; i < 5; ++i) {
        int lx = px + i * 6 * pw / 24;
        RECT rcL = { lx - 14, labelY, lx + 14, labelY + 11 };
        UINT fmt = DT_SINGLELINE | DT_CENTER;
        if (i == 0) { rcL.left = lx; fmt = DT_SINGLELINE | DT_LEFT; }
        if (i == 4) { rcL.right = lx; rcL.left = lx - 28; fmt = DT_SINGLELINE | DT_RIGHT; }
        DrawTextW(hdc, hourLbl[i], -1, &rcL, fmt);
    }
}

double TempChartTop(double alertC) { return std::max(100.0, alertC + 10.0); }

// ============================================================================
// Expanded Chart Window (v2.2.0)
// Clicking a 24h chart opens a larger, resizable window for that series with
// value / time axes, hover read-out, mouse-wheel zoom, drag-to-pan and
// navigation to previous days (read from the history CSV files).
// ============================================================================
struct ChartSpec {
    std::wstring title;
    int areaSlot = 0;
    int lineSlot = -1;
    double lo = 0.0, hi = 100.0, threshold = 0.0;
    COLORREF areaCol = 0, lineCol = 0;
    bool isTemp = false;
};

struct ChartHit {
    RECT rc;
    ChartSpec spec;
};

std::vector<ChartHit> g_chartHits;      // rebuilt on every PaintWindow()
HWND g_hwndChart = NULL;
HWND g_btnChartPrev = NULL, g_btnChartNext = NULL, g_btnChartToday = NULL;
ChartSpec g_detailSpec;
int g_detailDay = 0;                    // YYYYMMDD shown in the window
std::vector<HistMinute> g_detailPast(HIST_MINUTES);  // buckets of a past day
bool g_detailPastHasFile = false;
double g_viewStart = 0.0, g_viewEnd = (double)HIST_MINUTES;
int g_hoverX = -1, g_hoverY = -1;
bool g_chartDragging = false;
int g_dragLastX = 0;

#define ID_CHART_PREV  401
#define ID_CHART_NEXT  402
#define ID_CHART_TODAY 403
const double CHART_MIN_SPAN = 30.0;

struct ChartDetailText {
    const wchar_t* winTitle;
    const wchar_t* today;
    const wchar_t* hint;
    const wchar_t* noFile;
    const wchar_t* noDataMin;
    const wchar_t* avg;
    const wchar_t* peak;
    const wchar_t* dayStatsFmt;   // average, peak
    const wchar_t* evWhea;
    const wchar_t* evCrit;
    const wchar_t* evThrottle;
    const wchar_t* evGpuThrottle;
    const wchar_t* threshold;
};

const ChartDetailText CHARTDET_PT = {
    L"Gr\u00e1fico \u2014 WheaSentinel",
    L"Hoje",
    L"Roda do mouse: zoom  \u00b7  Arrastar: mover  \u00b7  Duplo clique: dia inteiro  \u00b7  Esc: fechar",
    L"Sem hist\u00f3rico para este dia",
    L"sem dados neste minuto",
    L"m\u00e9dia",
    L"pico",
    L"M\u00e9dia do dia %s  |  Pico do dia %s",
    L"WHEA PCIe (ID 17)",
    L"Evento cr\u00edtico",
    L"Throttling / PROCHOT",
    L"Throttling t\u00e9rmico da GPU",
    L"limiar"
};

const ChartDetailText CHARTDET_EN = {
    L"Chart \u2014 WheaSentinel",
    L"Today",
    L"Mouse wheel: zoom  \u00b7  Drag: pan  \u00b7  Double-click: whole day  \u00b7  Esc: close",
    L"No history for this day",
    L"no data in this minute",
    L"avg",
    L"peak",
    L"Day average %s  |  Day peak %s",
    L"WHEA PCIe (ID 17)",
    L"Critical event",
    L"Throttling / PROCHOT",
    L"GPU thermal throttling",
    L"threshold"
};

const ChartDetailText CHARTDET_ES = {
    L"Gr\u00e1fico \u2014 WheaSentinel",
    L"Hoy",
    L"Rueda del rat\u00f3n: zoom  \u00b7  Arrastrar: mover  \u00b7  Doble clic: d\u00eda completo  \u00b7  Esc: cerrar",
    L"Sin historial para este d\u00eda",
    L"sin datos en este minuto",
    L"prom.",
    L"pico",
    L"Promedio del d\u00eda %s  |  Pico del d\u00eda %s",
    L"WHEA PCIe (ID 17)",
    L"Evento cr\u00edtico",
    L"Throttling / PROCHOT",
    L"umbral"
};

const ChartDetailText CHARTDET_FR = {
    L"Graphique \u2014 WheaSentinel",
    L"Aujourd'hui",
    L"Molette : zoom  \u00b7  Glisser : d\u00e9placer  \u00b7  Double-clic : journ\u00e9e enti\u00e8re  \u00b7  \u00c9chap : fermer",
    L"Aucun historique pour ce jour",
    L"aucune donn\u00e9e \u00e0 cette minute",
    L"moy.",
    L"pic",
    L"Moyenne du jour %s  |  Pic du jour %s",
    L"WHEA PCIe (ID 17)",
    L"\u00c9v\u00e9nement critique",
    L"Throttling / PROCHOT",
    L"seuil"
};

const ChartDetailText CHARTDET_DE = {
    L"Diagramm \u2014 WheaSentinel",
    L"Heute",
    L"Mausrad: Zoom  \u00b7  Ziehen: Verschieben  \u00b7  Doppelklick: ganzer Tag  \u00b7  Esc: Schlie\u00dfen",
    L"Kein Verlauf f\u00fcr diesen Tag",
    L"keine Daten in dieser Minute",
    L"\u00d8",
    L"Spitze",
    L"Tagesdurchschnitt %s  |  Tagesspitze %s",
    L"WHEA PCIe (ID 17)",
    L"Kritisches Ereignis",
    L"Throttling / PROCHOT",
    L"Schwellwert"
};

const ChartDetailText CHARTDET_ZH = {
    L"\u56fe\u8868 \u2014 WheaSentinel",
    L"\u4eca\u5929",
    L"\u9f20\u6807\u6eda\u8f6e\uff1a\u7f29\u653e  \u00b7  \u62d6\u52a8\uff1a\u5e73\u79fb  \u00b7  \u53cc\u51fb\uff1a\u6574\u5929  \u00b7  Esc\uff1a\u5173\u95ed",
    L"\u8be5\u65e5\u65e0\u5386\u53f2\u8bb0\u5f55",
    L"\u8be5\u5206\u949f\u65e0\u6570\u636e",
    L"\u5e73\u5747",
    L"\u5cf0\u503c",
    L"\u5f53\u65e5\u5e73\u5747 %s  |  \u5f53\u65e5\u5cf0\u503c %s",
    L"WHEA PCIe (ID 17)",
    L"\u4e25\u91cd\u4e8b\u4ef6",
    L"\u964d\u9891 / PROCHOT",
    L"\u9608\u503c"
};

const ChartDetailText CHARTDET_JA = {
    L"\u30b0\u30e9\u30d5 \u2014 WheaSentinel",
    L"\u4eca\u65e5",
    L"\u30de\u30a6\u30b9\u30db\u30a4\u30fc\u30eb: \u30ba\u30fc\u30e0  \u00b7  \u30c9\u30e9\u30c3\u30b0: \u79fb\u52d5  \u00b7  \u30c0\u30d6\u30eb\u30af\u30ea\u30c3\u30af: 1\u65e5\u5168\u4f53  \u00b7  Esc: \u9589\u3058\u308b",
    L"\u3053\u306e\u65e5\u306e\u5c65\u6b74\u306f\u3042\u308a\u307e\u305b\u3093",
    L"\u3053\u306e\u5206\u306e\u30c7\u30fc\u30bf\u306a\u3057",
    L"\u5e73\u5747",
    L"\u30d4\u30fc\u30af",
    L"\u5f53\u65e5\u5e73\u5747 %s  |  \u5f53\u65e5\u30d4\u30fc\u30af %s",
    L"WHEA PCIe (ID 17)",
    L"\u91cd\u5927\u30a4\u30d9\u30f3\u30c8",
    L"\u30b9\u30ed\u30c3\u30c8\u30ea\u30f3\u30b0 / PROCHOT",
    L"\u3057\u304d\u3044\u5024"
};

const ChartDetailText CHARTDET_RU = {
    L"\u0413\u0440\u0430\u0444\u0438\u043a \u2014 WheaSentinel",
    L"\u0421\u0435\u0433\u043e\u0434\u043d\u044f",
    L"\u041a\u043e\u043b\u0435\u0441\u043e \u043c\u044b\u0448\u0438: \u043c\u0430\u0441\u0448\u0442\u0430\u0431  \u00b7  \u041f\u0435\u0440\u0435\u0442\u0430\u0441\u043a\u0438\u0432\u0430\u043d\u0438\u0435: \u0441\u0434\u0432\u0438\u0433  \u00b7  \u0414\u0432\u043e\u0439\u043d\u043e\u0439 \u0449\u0435\u043b\u0447\u043e\u043a: \u0432\u0435\u0441\u044c \u0434\u0435\u043d\u044c  \u00b7  Esc: \u0437\u0430\u043a\u0440\u044b\u0442\u044c",
    L"\u041d\u0435\u0442 \u0438\u0441\u0442\u043e\u0440\u0438\u0438 \u0437\u0430 \u044d\u0442\u043e\u0442 \u0434\u0435\u043d\u044c",
    L"\u043d\u0435\u0442 \u0434\u0430\u043d\u043d\u044b\u0445 \u0437\u0430 \u044d\u0442\u0443 \u043c\u0438\u043d\u0443\u0442\u0443",
    L"\u0441\u0440\u0435\u0434.",
    L"\u043f\u0438\u043a",
    L"\u0421\u0440\u0435\u0434\u043d\u0435\u0435 \u0437\u0430 \u0434\u0435\u043d\u044c %s  |  \u041f\u0438\u043a \u0437\u0430 \u0434\u0435\u043d\u044c %s",
    L"WHEA PCIe (ID 17)",
    L"\u041a\u0440\u0438\u0442\u0438\u0447\u0435\u0441\u043a\u043e\u0435 \u0441\u043e\u0431\u044b\u0442\u0438\u0435",
    L"\u0422\u0440\u043e\u0442\u0442\u043b\u0438\u043d\u0433 / PROCHOT",
    L"\u043f\u043e\u0440\u043e\u0433"
};

const ChartDetailText* const CHARTDET_PACKS[] = { &CHARTDET_PT, &CHARTDET_EN, &CHARTDET_ES, &CHARTDET_FR, &CHARTDET_DE, &CHARTDET_ZH, &CHARTDET_JA, &CHARTDET_RU };

const ChartDetailText& CDT() { return *CHARTDET_PACKS[(int)g_lang]; }

void RegisterChartHit(int x, int y, int w, int h, const wchar_t* title, int areaSlot, int lineSlot,
                      double lo, double hi, double threshold, COLORREF areaCol, COLORREF lineCol, bool isTemp) {
    ChartHit hit;
    hit.rc = { x, y, x + w, y + h };
    std::wstring t = title;
    size_t cut = t.find(L" \u2014 ");          // drop the " - today" suffix
    if (cut != std::wstring::npos) t = t.substr(0, cut);
    hit.spec.title = t;
    hit.spec.areaSlot = areaSlot;
    hit.spec.lineSlot = lineSlot;
    hit.spec.lo = lo; hit.spec.hi = hi; hit.spec.threshold = threshold;
    hit.spec.areaCol = areaCol; hit.spec.lineCol = lineCol;
    hit.spec.isTemp = isTemp;
    g_chartHits.push_back(hit);
}

const ChartHit* FindChartHit(int x, int y) {
    POINT pt = { x, y };
    for (const auto& h : g_chartHits) if (PtInRect(&h.rc, pt)) return &h;
    return nullptr;
}

int ShiftYmd(int ymd, int days) {
    SYSTEMTIME st = {};
    st.wYear = (WORD)(ymd / 10000); st.wMonth = (WORD)((ymd / 100) % 100); st.wDay = (WORD)(ymd % 100);
    FILETIME ft;
    if (!SystemTimeToFileTime(&st, &ft)) return ymd;
    ULARGE_INTEGER u; u.LowPart = ft.dwLowDateTime; u.HighPart = ft.dwHighDateTime;
    u.QuadPart += (LONGLONG)days * 24LL * 3600LL * 10000000LL;
    ft.dwLowDateTime = u.LowPart; ft.dwHighDateTime = u.HighPart;
    if (!FileTimeToSystemTime(&ft, &st)) return ymd;
    return st.wYear * 10000 + st.wMonth * 100 + st.wDay;
}

bool DetailIsToday() { return g_detailDay == g_histDay; }
const std::vector<HistMinute>& DetailData() { return DetailIsToday() ? g_hist : g_detailPast; }

void UpdateChartWindowTitle() {
    if (!g_hwndChart) return;
    wchar_t buf[256];
    swprintf_s(buf, L"%s  \u2014  %04d-%02d-%02d  \u2014  WheaSentinel", g_detailSpec.title.c_str(),
               g_detailDay / 10000, (g_detailDay / 100) % 100, g_detailDay % 100);
    SetWindowTextW(g_hwndChart, buf);
    if (g_btnChartNext)  EnableWindow(g_btnChartNext, !DetailIsToday());
    if (g_btnChartToday) EnableWindow(g_btnChartToday, !DetailIsToday());
}

void SetDetailDay(int ymd) {
    SYSTEMTIME st;
    int today = TodayYmd(st);
    if (ymd > today) ymd = today;
    g_detailDay = ymd;
    if (!DetailIsToday()) {
        ClearHistoryBuckets(g_detailPast);
        g_detailPastHasFile = ParseHistoryFile(ymd, g_detailPast);
    }
    UpdateChartWindowTitle();
    if (g_hwndChart) InvalidateRect(g_hwndChart, NULL, FALSE);
}

void ClampChartView() {
    double span = g_viewEnd - g_viewStart;
    span = std::max(CHART_MIN_SPAN, std::min((double)HIST_MINUTES, span));
    if (g_viewStart < 0.0) g_viewStart = 0.0;
    if (g_viewStart + span > HIST_MINUTES) g_viewStart = HIST_MINUTES - span;
    g_viewEnd = g_viewStart + span;
}

// Plot rectangle inside the chart window client area.
RECT ChartPlotRect(HWND hwnd) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    RECT p = { rc.left + 58, rc.top + 66, rc.right - 18, rc.bottom - 46 };
    if (p.right < p.left + 50) p.right = p.left + 50;
    if (p.bottom < p.top + 40) p.bottom = p.top + 40;
    return p;
}

std::wstring FormatChartValue(double v, bool isTemp) {
    wchar_t b[32];
    if (isTemp) swprintf_s(b, L"%.1f \u00b0C", v);
    else swprintf_s(b, L"%.0f%%", v);
    return b;
}

std::wstring MinuteLabel(int m) {
    wchar_t b[8];
    m = std::max(0, std::min(HIST_MINUTES, m));
    swprintf_s(b, L"%02d:%02d", m / 60, m % 60);
    return b;
}

void PaintChartWindow(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdcWin = BeginPaint(hwnd, &ps);
    RECT rcClient;
    GetClientRect(hwnd, &rcClient);
    int W = rcClient.right, H = rcClient.bottom;
    HDC hdc = CreateCompatibleDC(hdcWin);
    HBITMAP hbm = CreateCompatibleBitmap(hdcWin, std::max(1, W), std::max(1, H));
    HBITMAP oldBm = (HBITMAP)SelectObject(hdc, hbm);
    HBRUSH brBg = CreateSolidBrush(COL_BG);
    FillRect(hdc, &rcClient, brBg);
    DeleteObject(brBg);
    SetBkMode(hdc, TRANSPARENT);

    const ChartSpec& sp = g_detailSpec;
    const std::vector<HistMinute>& data = DetailData();
    const ChartDetailText& t = CDT();
    RECT pr = ChartPlotRect(hwnd);
    const int px = pr.left, py = pr.top, pw = pr.right - pr.left, ph = pr.bottom - pr.top;
    const double span = g_viewEnd - g_viewStart;
    auto valToY = [&](double v) {
        double k = (v - sp.lo) / (sp.hi - sp.lo);
        k = std::max(0.0, std::min(1.0, k));
        return py + ph - (int)std::lround(k * ph);
    };
    auto minToX = [&](double m) { return px + (int)std::lround((m - g_viewStart) * pw / span); };

    // Title + day statistics
    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, COL_BLUE);
    TextOutW(hdc, 14, 10, sp.title.c_str(), (int)sp.title.size());

    double daySum = 0.0, dayPeak = -1e9;
    int dayN = 0;
    for (const auto& m : data) {
        if (m.cnt[sp.areaSlot] == 0) continue;
        daySum += m.sum[sp.areaSlot] / m.cnt[sp.areaSlot];
        dayPeak = std::max(dayPeak, (double)m.maxV[sp.areaSlot]);
        dayN++;
    }
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    wchar_t stats[160];
    if (dayN > 0) {
        swprintf_s(stats, t.dayStatsFmt, FormatChartValue(daySum / dayN, sp.isTemp).c_str(),
                   FormatChartValue(dayPeak, sp.isTemp).c_str());
    } else {
        wcscpy_s(stats, (!DetailIsToday() && !g_detailPastHasFile) ? t.noFile : CT().noData);
    }
    TextOutW(hdc, 14, 32, stats, (int)wcslen(stats));

    // Plot background
    HBRUSH brPlot = CreateSolidBrush(BlendColor(COL_CARD, COL_BG, 0.4));
    FillRect(hdc, &pr, brPlot);
    DeleteObject(brPlot);

    // Horizontal grid + value labels
    HPEN penGrid = CreatePen(PS_SOLID, 1, COL_TRACK);
    HPEN oldPen = (HPEN)SelectObject(hdc, penGrid);
    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_DIM);
    for (int i = 0; i <= 5; ++i) {
        double v = sp.lo + (sp.hi - sp.lo) * i / 5.0;
        int gy = valToY(v);
        MoveToEx(hdc, px, gy, NULL);
        LineTo(hdc, px + pw, gy);
        wchar_t lb[16];
        if (sp.isTemp) swprintf_s(lb, L"%.0f\u00b0", v); else swprintf_s(lb, L"%.0f%%", v);
        RECT rl = { 0, gy - 8, px - 6, gy + 8 };
        DrawTextW(hdc, lb, -1, &rl, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
    }

    // Vertical grid + time labels (step adapts to the zoom level)
    const int steps[] = { 5, 10, 15, 30, 60, 120, 180, 240 };
    int step = 240;
    for (int s : steps) { if (span / s <= std::max(4, pw / 70)) { step = s; break; } }
    int firstTick = ((int)std::ceil(g_viewStart / step)) * step;
    for (int m = firstTick; m <= (int)g_viewEnd; m += step) {
        int gx = minToX(m);
        MoveToEx(hdc, gx, py, NULL);
        LineTo(hdc, gx, py + ph);
        std::wstring lb = (m >= HIST_MINUTES) ? L"24:00" : MinuteLabel(m);
        RECT rl = { gx - 24, py + ph + 4, gx + 24, py + ph + 20 };
        DrawTextW(hdc, lb.c_str(), -1, &rl, DT_CENTER | DT_SINGLELINE);
    }

    // Aggregate minutes into pixel columns for the visible range
    std::vector<int> avgY(pw, -1), maxY(pw, -1), lineY(pw, -1);
    std::vector<BYTE> ev(pw, 0);
    for (int c = 0; c < pw; ++c) {
        int m0 = (int)std::floor(g_viewStart + c * span / pw);
        int m1 = std::max(m0 + 1, (int)std::floor(g_viewStart + (c + 1) * span / pw));
        double aS = 0.0, aM = -1e9, lS = 0.0;
        int aN = 0, lN = 0;
        for (int mi = std::max(0, m0); mi < m1 && mi < HIST_MINUTES; ++mi) {
            const HistMinute& m = data[mi];
            ev[c] |= m.events;
            if (m.cnt[sp.areaSlot] > 0) {
                aS += m.sum[sp.areaSlot] / m.cnt[sp.areaSlot];
                aM = std::max(aM, (double)m.maxV[sp.areaSlot]);
                aN++;
            }
            if (sp.lineSlot >= 0 && m.cnt[sp.lineSlot] > 0) { lS += m.sum[sp.lineSlot] / m.cnt[sp.lineSlot]; lN++; }
        }
        if (aN > 0) { avgY[c] = valToY(aS / aN); maxY[c] = valToY(aM); }
        if (lN > 0) lineY[c] = valToY(lS / lN);
    }

    for (int c = 0; c < pw; ++c) {
        if (!ev[c]) continue;
        COLORREF ec = (ev[c] & HIST_EV_WHEA) ? COL_RED_TXT : ((ev[c] & HIST_EV_CRIT) ? COL_PURPLE : COL_ORANGE);
        HPEN pe = CreatePen(PS_SOLID, 1, BlendColor(COL_CARD, ec, 0.6));
        SelectObject(hdc, pe);
        MoveToEx(hdc, px + c, py, NULL);
        LineTo(hdc, px + c, py + ph);
        SelectObject(hdc, penGrid);
        DeleteObject(pe);
    }

    HPEN penArea = CreatePen(PS_SOLID, 1, BlendColor(COL_CARD, sp.areaCol, 0.45));
    SelectObject(hdc, penArea);
    for (int c = 0; c < pw; ++c) {
        if (avgY[c] < 0) continue;
        MoveToEx(hdc, px + c, py + ph, NULL);
        LineTo(hdc, px + c, avgY[c]);
    }
    auto drawSeries = [&](const std::vector<int>& ys, COLORREF col, int width) {
        HPEN pen = CreatePen(PS_SOLID, width, col);
        SelectObject(hdc, pen);
        bool down = false;
        for (int c = 0; c < pw; ++c) {
            if (ys[c] < 0) { down = false; continue; }
            if (!down) { MoveToEx(hdc, px + c, ys[c], NULL); down = true; }
            LineTo(hdc, px + c + 1, ys[c]);
        }
        SelectObject(hdc, penGrid);
        DeleteObject(pen);
    };
    drawSeries(maxY, sp.areaCol, 1);
    if (sp.lineSlot >= 0) drawSeries(lineY, sp.lineCol, 2);

    if (sp.threshold > sp.lo && sp.threshold < sp.hi) {
        HPEN penThr = CreatePen(PS_DOT, 1, COL_RED_TXT);
        SelectObject(hdc, penThr);
        int ty = valToY(sp.threshold);
        MoveToEx(hdc, px, ty, NULL);
        LineTo(hdc, px + pw, ty);
        SelectObject(hdc, penGrid);
        DeleteObject(penThr);
        SetTextColor(hdc, COL_RED_TXT);
        std::wstring tl = std::wstring(t.threshold) + L" " + FormatChartValue(sp.threshold, sp.isTemp);
        RECT rt = { px, ty - 16, px + pw - 4, ty - 2 };
        DrawTextW(hdc, tl.c_str(), -1, &rt, DT_RIGHT | DT_SINGLELINE);
    }

    if (DetailIsToday()) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        double nowM = st.wHour * 60 + st.wMinute;
        if (nowM >= g_viewStart && nowM <= g_viewEnd) {
            HPEN penNow = CreatePen(PS_SOLID, 1, COL_BLUE);
            SelectObject(hdc, penNow);
            int nx = minToX(nowM);
            MoveToEx(hdc, nx, py, NULL);
            LineTo(hdc, nx, py + ph);
            SelectObject(hdc, penGrid);
            DeleteObject(penNow);
        }
    }

    // Hover read-out
    if (g_hoverX >= px && g_hoverX < px + pw && g_hoverY >= py && g_hoverY < py + ph && !g_chartDragging) {
        int mi = (int)std::floor(g_viewStart + (g_hoverX - px) * span / pw);
        mi = std::max(0, std::min(HIST_MINUTES - 1, mi));
        HPEN penHover = CreatePen(PS_SOLID, 1, COL_TEXT);
        SelectObject(hdc, penHover);
        MoveToEx(hdc, g_hoverX, py, NULL);
        LineTo(hdc, g_hoverX, py + ph);
        SelectObject(hdc, penGrid);
        DeleteObject(penHover);

        const HistMinute& m = data[mi];
        std::vector<std::wstring> lines;
        lines.push_back(MinuteLabel(mi));
        if (m.cnt[sp.areaSlot] > 0) {
            std::wstring l = std::wstring(t.avg) + L" " + FormatChartValue(m.sum[sp.areaSlot] / m.cnt[sp.areaSlot], sp.isTemp) +
                             L"   " + t.peak + L" " + FormatChartValue(m.maxV[sp.areaSlot], sp.isTemp);
            lines.push_back(l);
        } else {
            lines.push_back(t.noDataMin);
        }
        if (sp.lineSlot >= 0 && m.cnt[sp.lineSlot] > 0) {
            const wchar_t* lname = (sp.lineSlot == HS_RAM_PCT) ? L"RAM" : (sp.lineSlot == HS_GPU1_LOAD ? L"GPU 1" : L"");
            lines.push_back(std::wstring(lname) + L" " + FormatChartValue(m.sum[sp.lineSlot] / m.cnt[sp.lineSlot], sp.isTemp));
        }
        if (m.events & HIST_EV_WHEA)     lines.push_back(t.evWhea);
        if (m.events & HIST_EV_CRIT)     lines.push_back(t.evCrit);
        if (m.events & HIST_EV_THROTTLE) lines.push_back(t.evThrottle);
        if (m.events & HIST_EV_GPU_THROTTLE) lines.push_back(t.evGpuThrottle);

        SelectObject(hdc, g_fontSmall);
        int boxW = 0;
        for (const auto& l : lines) {
            SIZE sz;
            GetTextExtentPoint32W(hdc, l.c_str(), (int)l.size(), &sz);
            boxW = std::max(boxW, (int)sz.cx);
        }
        boxW += 16;
        int boxH = (int)lines.size() * 16 + 10;
        int bx = g_hoverX + 12, by = std::max(py + 4, g_hoverY - boxH - 8);
        if (bx + boxW > px + pw) bx = g_hoverX - 12 - boxW;
        RECT rb = { bx, by, bx + boxW, by + boxH };
        HBRUSH brTip = CreateSolidBrush(COL_CARD);
        FillRect(hdc, &rb, brTip);
        DeleteObject(brTip);
        HBRUSH brEdge = CreateSolidBrush(COL_TRACK);
        FrameRect(hdc, &rb, brEdge);
        DeleteObject(brEdge);
        for (size_t i = 0; i < lines.size(); ++i) {
            bool isEvent = (lines[i] == t.evWhea || lines[i] == t.evCrit || lines[i] == t.evThrottle || lines[i] == t.evGpuThrottle);
            SetTextColor(hdc, i == 0 ? COL_BLUE : (isEvent ? COL_ORANGE : COL_TEXT));
            TextOutW(hdc, bx + 8, by + 5 + (int)i * 16, lines[i].c_str(), (int)lines[i].size());
        }
    }

    SelectObject(hdc, oldPen);
    DeleteObject(penArea);
    DeleteObject(penGrid);

    SelectObject(hdc, g_fontTiny ? g_fontTiny : g_fontSmall);
    SetTextColor(hdc, COL_DIM);
    TextOutW(hdc, 14, H - 18, t.hint, (int)wcslen(t.hint));

    BitBlt(hdcWin, 0, 0, W, H, hdc, 0, 0, SRCCOPY);
    SelectObject(hdc, oldBm);
    DeleteObject(hbm);
    DeleteDC(hdc);
    EndPaint(hwnd, &ps);
}

void LayoutChartButtons(HWND hwnd) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int x = rc.right - 14;
    if (g_btnChartToday) { x -= 56; SetWindowPos(g_btnChartToday, NULL, x, 12, 56, 26, SWP_NOZORDER); }
    if (g_btnChartNext)  { x -= 34; SetWindowPos(g_btnChartNext,  NULL, x, 12, 30, 26, SWP_NOZORDER); }
    if (g_btnChartPrev)  { x -= 34; SetWindowPos(g_btnChartPrev,  NULL, x, 12, 30, 26, SWP_NOZORDER); }
}

LRESULT CALLBACK ChartWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HINSTANCE hi = GetModuleHandleW(NULL);
            g_btnChartPrev  = CreateWindowW(L"BUTTON", L"\u25c0", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 30, 26, hwnd, (HMENU)ID_CHART_PREV, hi, NULL);
            g_btnChartNext  = CreateWindowW(L"BUTTON", L"\u25b6", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 30, 26, hwnd, (HMENU)ID_CHART_NEXT, hi, NULL);
            g_btnChartToday = CreateWindowW(L"BUTTON", CDT().today, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 56, 26, hwnd, (HMENU)ID_CHART_TODAY, hi, NULL);
            SendMessageW(g_btnChartPrev,  WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
            SendMessageW(g_btnChartNext,  WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
            SendMessageW(g_btnChartToday, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
            LayoutChartButtons(hwnd);
            return 0;
        }
        case WM_SIZE:
            LayoutChartButtons(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        case WM_GETMINMAXINFO: {
            auto mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 520;
            mmi->ptMinTrackSize.y = 300;
            return 0;
        }
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_CHART_PREV:  SetDetailDay(ShiftYmd(g_detailDay, -1)); break;
                case ID_CHART_NEXT:  SetDetailDay(ShiftYmd(g_detailDay, +1)); break;
                case ID_CHART_TODAY: { SYSTEMTIME st; SetDetailDay(TodayYmd(st)); break; }
            }
            SetFocus(hwnd);  // keep Esc / wheel on the chart, not on the button
            return 0;
        case WM_MOUSEWHEEL: {
            POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(hwnd, &pt);
            RECT pr = ChartPlotRect(hwnd);
            int pw = pr.right - pr.left;
            double span = g_viewEnd - g_viewStart;
            double frac = std::max(0.0, std::min(1.0, (double)(pt.x - pr.left) / std::max(1, pw)));
            double anchor = g_viewStart + frac * span;
            double factor = (GET_WHEEL_DELTA_WPARAM(wParam) > 0) ? 0.75 : (1.0 / 0.75);
            double newSpan = std::max(CHART_MIN_SPAN, std::min((double)HIST_MINUTES, span * factor));
            g_viewStart = anchor - frac * newSpan;
            g_viewEnd = g_viewStart + newSpan;
            ClampChartView();
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_LBUTTONDOWN:
            g_chartDragging = true;
            g_dragLastX = GET_X_LPARAM(lParam);
            SetCapture(hwnd);
            SetFocus(hwnd);
            return 0;
        case WM_LBUTTONUP:
            if (g_chartDragging) { g_chartDragging = false; ReleaseCapture(); InvalidateRect(hwnd, NULL, FALSE); }
            return 0;
        case WM_LBUTTONDBLCLK:
            g_viewStart = 0.0;
            g_viewEnd = (double)HIST_MINUTES;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
            if (g_chartDragging) {
                RECT pr = ChartPlotRect(hwnd);
                double span = g_viewEnd - g_viewStart;
                double dm = (double)(x - g_dragLastX) * span / std::max(1L, pr.right - pr.left);
                g_viewStart -= dm;
                g_viewEnd -= dm;
                ClampChartView();
                g_dragLastX = x;
            }
            g_hoverX = x;
            g_hoverY = y;
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_MOUSELEAVE:
            g_hoverX = g_hoverY = -1;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
            if (wParam == VK_LEFT)  { SetDetailDay(ShiftYmd(g_detailDay, -1)); return 0; }
            if (wParam == VK_RIGHT) { SetDetailDay(ShiftYmd(g_detailDay, +1)); return 0; }
            break;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            PaintChartWindow(hwnd);
            return 0;
        case WM_DESTROY:
            g_hwndChart = NULL;
            g_btnChartPrev = g_btnChartNext = g_btnChartToday = NULL;
            g_chartDragging = false;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ShowChartDetail(HWND owner, const ChartSpec& spec) {
    g_detailSpec = spec;
    g_viewStart = 0.0;
    g_viewEnd = (double)HIST_MINUTES;
    g_hoverX = g_hoverY = -1;
    SYSTEMTIME st;
    int today = TodayYmd(st);

    if (!g_hwndChart) {
        static bool registered = false;
        HINSTANCE hInst = GetModuleHandleW(NULL);
        if (!registered) {
            WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
            wc.style         = CS_DBLCLKS;
            wc.lpfnWndProc   = ChartWndProc;
            wc.hInstance     = hInst;
            wc.lpszClassName = L"WheaSentinelChartClass";
            wc.hCursor       = LoadCursor(NULL, IDC_CROSS);
            wc.hIcon         = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON));
            wc.hIconSm       = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, 0);
            wc.hbrBackground = NULL;
            registered = (RegisterClassExW(&wc) != 0);
        }
        RECT work = {};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        int w = std::min(1000L, (work.right - work.left) - 40);
        int h = std::min(520L, (work.bottom - work.top) - 40);
        int x = work.left + ((work.right - work.left) - w) / 2;
        int y = work.top + ((work.bottom - work.top) - h) / 2;
        // Owned by the panel (stays above it) but not modal: the panel keeps updating.
        g_hwndChart = CreateWindowExW(WS_EX_TOPMOST, L"WheaSentinelChartClass", CDT().winTitle,
                                      WS_OVERLAPPEDWINDOW, x, y, w, h, owner, NULL, hInst, NULL);
        if (!g_hwndChart) return;
    }
    SetDetailDay(today);
    ShowWindow(g_hwndChart, SW_SHOW);
    SetForegroundWindow(g_hwndChart);
    SetFocus(g_hwndChart);
}


void PositionBottomButtons(int extra) {
    const int by = 364 + extra;
    if (g_btnSettings) SetWindowPos(g_btnSettings, NULL, 146, by, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (g_btnLang)     SetWindowPos(g_btnLang,     NULL, 196, by, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (g_btnExport)   SetWindowPos(g_btnExport,   NULL, 230, by, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (g_btnLog)      SetWindowPos(g_btnLog,      NULL, 306, by, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (g_btnZerar)    SetWindowPos(g_btnZerar,    NULL, 346, by, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

int g_layoutChartCount = -1;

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
        if (g_btnSettings) ShowWindow(g_btnSettings, SW_HIDE);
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
        if (g_btnSettings) ShowWindow(g_btnSettings, SW_SHOW);
        HWND zOrder = g_cfg.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST;
        int extra = DayChartsExtraHeight();
        PositionBottomButtons(extra);
        SetWindowPos(hwnd, zOrder, g_cfg.windowX, g_cfg.windowY, 412, 436 + extra, SWP_FRAMECHANGED | SWP_NOACTIVATE);
    }
    g_layoutChartCount = DayChartCount();
    InvalidateRect(hwnd, NULL, TRUE);
}

// Grows / shrinks the panel in place when the number of charts changes (e.g. a drive appears).
void RelayoutDayChartsIfNeeded(HWND hwnd) {
    if (!hwnd || g_cfg.osdMode || DayChartCount() == g_layoutChartCount) return;
    g_layoutChartCount = DayChartCount();
    int extra = DayChartsExtraHeight();
    PositionBottomButtons(extra);
    SetWindowPos(hwnd, NULL, 0, 0, 412, 436 + extra, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    InvalidateRect(hwnd, NULL, TRUE);
}

void SaveRecordIdFile(const char* path, ULONGLONG id) {
    CreateDirectoryW(L"C:\\tmp", NULL);
    std::ofstream f(path, std::ios::trunc);
    if (f.is_open()) f << id;
}

ULONGLONG LoadRecordIdFile(const char* path) {
    std::ifstream f(path);
    ULONGLONG id = 0;
    if (f.is_open()) f >> id;
    return id;
}

void SaveWheaRecordId(ULONGLONG id) { SaveRecordIdFile("C:\\tmp\\ultimo_recordid_whea.txt", id); }
ULONGLONG LoadWheaRecordId()        { return LoadRecordIdFile("C:\\tmp\\ultimo_recordid_whea.txt"); }
// v2.3.0: the Level 1 cut-off is persisted too, so critical events (e.g. Kernel-Power 41)
// raised while the app was closed are written to the daily event log at the next start.
void SaveCritRecordId(ULONGLONG id) { SaveRecordIdFile("C:\\tmp\\ultimo_recordid_crit.txt", id); }
ULONGLONG LoadCritRecordId()        { return LoadRecordIdFile("C:\\tmp\\ultimo_recordid_crit.txt"); }

// ============================================================================
// Compliance report: "Event Log" tab (v2.3.0)
// The last [Logs] ReportDays daily event logs are embedded as JSON so the report stays a single,
// offline, SHA-256 sealed file. Day navigation, time range, level / type / text filters, hourly
// timeline and CSV export run in plain JavaScript inside the report.
// ============================================================================
std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), NULL, 0);
    if (len <= 0) return L"";
    std::wstring out(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], len);
    return out;
}

// JSON string literal that is also safe inside <script> (no "</script>" break-out).
std::wstring JsStringLiteral(const std::wstring& s) {
    std::wstring out = L"\"";
    for (wchar_t c : s) {
        switch (c) {
            case L'"':  out += L"\\\""; break;
            case L'\\': out += L"\\\\"; break;
            case L'<':  out += L"\\u003c"; break;
            case L'>':  out += L"\\u003e"; break;
            case L'&':  out += L"\\u0026"; break;
            case 0x2028: out += L"\\u2028"; break;
            case 0x2029: out += L"\\u2029"; break;
            default:
                if (c < 0x20) { wchar_t b[8]; swprintf_s(b, L"\\u%04x", (unsigned)c); out += b; }
                else out += c;
        }
    }
    return out + L"\"";
}

std::wstring TrimW(const std::wstring& s) {
    size_t a = s.find_first_not_of(L' '), b = s.find_last_not_of(L' ');
    return (a == std::wstring::npos) ? L"" : s.substr(a, b - a + 1);
}

// window.WS_LOG_DAYS = [{d:"YYYYMMDD", e:[["HH:MM:SS","LEVEL","TYPE","message"], ...]}, ...] (newest day first)
std::wstring BuildEventLogDaysScript(int maxDays, int& dayCount, size_t& eventCount) {
    const size_t MAX_EVENTS_PER_DAY = 20000;
    dayCount = 0; eventCount = 0;
    std::wstring js = L"window.WS_LOG_DAYS=[";
    for (int ymd : ListEventLogDays()) {
        if (dayCount >= maxDays) break;
        std::ifstream f(WideToUtf8(EventLogPath(ymd)).c_str(), std::ios::binary);
        if (!f.is_open()) continue;
        std::vector<std::wstring> rows;
        std::string line;
        while (std::getline(f, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) continue;
            std::wstring w = Utf8ToWide(line);
            std::wstring t = L"00:00:00", lv = L"INFO", ty = L"APP", msg = w;
            if (w.size() >= 19 && w[4] == L'-' && w[10] == L' ' && w[13] == L':' && w[16] == L':') {
                t = w.substr(11, 8);
                size_t p1 = w.find(L" | ", 19);
                size_t p2 = (p1 == std::wstring::npos) ? p1 : w.find(L" | ", p1 + 3);
                size_t p3 = (p2 == std::wstring::npos) ? p2 : w.find(L" | ", p2 + 3);
                if (p3 != std::wstring::npos) {
                    lv  = TrimW(w.substr(p1 + 3, p2 - p1 - 3));
                    ty  = TrimW(w.substr(p2 + 3, p3 - p2 - 3));
                    msg = w.substr(p3 + 3);
                    if (lv != L"CRIT" && lv != L"ERROR" && lv != L"WARN") lv = L"INFO";
                } else {
                    msg = TrimW(w.substr(19));
                }
            }
            rows.push_back(L"[" + JsStringLiteral(t) + L"," + JsStringLiteral(lv) + L"," +
                           JsStringLiteral(ty) + L"," + JsStringLiteral(msg) + L"]");
        }
        if (rows.size() > MAX_EVENTS_PER_DAY) rows.erase(rows.begin(), rows.end() - MAX_EVENTS_PER_DAY);
        js += (dayCount ? L",\n" : L"\n");
        js += L"{\"d\":\"" + std::to_wstring(ymd) + L"\",\"e\":[";
        for (size_t i = 0; i < rows.size(); ++i) { if (i) js += L",\n"; js += rows[i]; }
        js += L"]}";
        dayCount++;
        eventCount += rows.size();
    }
    js += L"];\n";
    return js;
}

const wchar_t* LOG_TAB_CSS = LR"WSCSS(
.tabs{display:flex;gap:4px;margin:22px 0 0;border-bottom:1px solid #333}
.tab{background:#1e1e1e;color:#9e9e9e;border:1px solid #333;border-bottom:none;padding:8px 18px;font:600 14px 'Segoe UI',sans-serif;cursor:pointer;border-radius:6px 6px 0 0}
.tab.active{background:#252526;color:#4fc3f7}
.tab .cnt{background:#4a1818;color:#ff5252;border-radius:9px;padding:0 7px;margin-left:6px;font-size:12px}
.bar{display:flex;flex-wrap:wrap;align-items:center;gap:8px;margin:14px 0 6px}
.bar label{color:#9e9e9e;font-size:13px}
.bar input,.bar select,.bar button{background:#1e1e1e;color:#eaeaea;border:1px solid #3a3a3a;border-radius:4px;padding:5px 8px;font:13px 'Segoe UI',sans-serif}
.bar button{cursor:pointer}.bar button:hover{border-color:#4fc3f7}
.bar button.on{background:#123247;border-color:#4fc3f7;color:#4fc3f7}
.bar input[type=search]{min-width:220px}
.chk{display:inline-flex;align-items:center;gap:4px;padding:4px 8px;border:1px solid #3a3a3a;border-radius:4px;cursor:pointer;font-size:12.5px}
.chk input{margin:0}
.cards{display:flex;flex-wrap:wrap;gap:10px;margin:10px 0}
.card{background:#1e1e1e;border:1px solid #2e2e2e;border-radius:6px;padding:8px 14px;min-width:92px}
.card b{display:block;font-size:20px}.card span{color:#9e9e9e;font-size:12px}
.tl{display:flex;align-items:flex-end;gap:2px;height:90px;background:#1a1a1a;border:1px solid #2e2e2e;padding:6px 6px 0;margin-top:6px}
.tl .h{flex:1;display:flex;flex-direction:column-reverse;height:100%;cursor:pointer;position:relative}
.tl .h:hover{background:#252526}.tl .h.sel{background:#123247}
.tl .h i{display:block;width:100%}
.tlx{display:flex;gap:2px;padding:0 6px;font-size:10.5px;color:#777}.tlx span{flex:1;text-align:center}
.lv-CRIT{color:#ce93d8}.lv-ERROR{color:#ff5252}.lv-WARN{color:#ffb74d}.lv-INFO{color:#9e9e9e}
.bg-CRIT{background:#ba68c8}.bg-ERROR{background:#ff5252}.bg-WARN{background:#ffb74d}.bg-INFO{background:#455a64}
#logTable td{font-size:13px;vertical-align:top}#logTable td.t{font-family:Consolas,monospace;white-space:nowrap}
#logTable tr.whea td{background:#2a1414}#logTable tr.whea td:first-child{box-shadow:inset 3px 0 #ff5252}
#logTable tr.r-CRIT td{background:#24172a}
#logTable mark{background:#5d4a00;color:#fff}
.note{color:#9e9e9e;font-size:12.5px;margin:6px 0}
)WSCSS";

const wchar_t* LOG_TAB_HTML = LR"WSHTML(
<div id='logEmpty' class='note' hidden>No daily event log files were found in C:\tmp (WheaSentinel_Events_YYYYMMDD.log). They are written from v2.3.0 on.</div>
<div id='logUi'>
<div class='bar'><button id='logPrev' title='Older day (Left arrow)'>&#9664;</button><select id='logDay'></select><button id='logNext' title='Newer day (Right arrow)'>&#9654;</button><button id='logCsv' title='Download the rows that match the filters'>Export filtered CSV</button></div>
<div class='bar'><label>From</label><input type='time' id='logFrom' step='1' value='00:00:00'><label>To</label><input type='time' id='logTo' step='1' value='23:59:59'><button data-range='00:00:00-23:59:59'>Whole day</button><button data-range='00:00:00-05:59:59'>00-06h</button><button data-range='06:00:00-11:59:59'>06-12h</button><button data-range='12:00:00-17:59:59'>12-18h</button><button data-range='18:00:00-23:59:59'>18-24h</button></div>
<div class='bar'><label class='chk lv-CRIT'><input type='checkbox' id='lvCRIT' checked>CRIT</label><label class='chk lv-ERROR'><input type='checkbox' id='lvERROR' checked>ERROR</label><label class='chk lv-WARN'><input type='checkbox' id='lvWARN' checked>WARN</label><label class='chk lv-INFO'><input type='checkbox' id='lvINFO' checked>INFO</label><select id='logType'></select><input type='search' id='logQ' placeholder='Search text (device, VEN_/DEV_, RecordId...)'></div>
<div id='logCards' class='cards'></div>
<div class='tl' id='logTl' title='Click an hour to filter it'></div><div class='tlx' id='logTlx'></div>
<p class='note' id='logCount'></p>
<table id='logTable'></table>
</div>
)WSHTML";

const wchar_t* LOG_TAB_JS = LR"WSJS(
(function () {
  var DAYS = window.WS_LOG_DAYS || [];
  var LEVELS = ['CRIT', 'ERROR', 'WARN', 'INFO'];
  var MAX_ROWS = 5000;
  var $ = function (id) { return document.getElementById(id); };
  var state = { day: 0, from: '00:00:00', to: '23:59:59', levels: { CRIT: 1, ERROR: 1, WARN: 1, INFO: 1 }, type: '', q: '', hour: -1 };

  function showTab(name) {
    var tabs = document.querySelectorAll('.tab');
    for (var i = 0; i < tabs.length; i++) tabs[i].classList.toggle('active', tabs[i].getAttribute('data-tab') === name);
    $('tab-rep').hidden = (name !== 'rep');
    $('tab-log').hidden = (name !== 'log');
    if (history.replaceState) history.replaceState(null, '', name === 'log' ? '#log' : '#');
  }
  var tabBtns = document.querySelectorAll('.tab');
  for (var i = 0; i < tabBtns.length; i++) tabBtns[i].onclick = function () { showTab(this.getAttribute('data-tab')); };

  function esc(s) { return String(s).replace(/[&<>"']/g, function (c) { return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]; }); }
  function fmtDay(d) { return d.substr(0, 4) + '-' + d.substr(4, 2) + '-' + d.substr(6, 2); }
  function weekday(d) { var w = new Date(+d.substr(0, 4), +d.substr(4, 2) - 1, +d.substr(6, 2)).getDay(); return ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'][w]; }
  function isWhea(e) { return e[2] === 'WHEA' && e[1] !== 'INFO'; }
  function countLv(ev) { var c = { CRIT: 0, ERROR: 0, WARN: 0, INFO: 0 }; ev.forEach(function (e) { if (c[e[1]] !== undefined) c[e[1]]++; }); return c; }
  function norm(t) { if (!t) return ''; return t.length === 5 ? t + ':00' : t; }

  if (!DAYS.length) {
    $('logEmpty').hidden = false;
    $('logUi').hidden = true;
    if (location.hash === '#log') showTab('log');
    return;
  }

  // Day selector
  var sel = $('logDay');
  DAYS.forEach(function (d, i) {
    var c = countLv(d.e), o = document.createElement('option');
    o.value = i;
    o.textContent = fmtDay(d.d) + ' (' + weekday(d.d) + ') - ' + d.e.length + ' events' +
      (c.CRIT + c.ERROR ? ', ' + (c.CRIT + c.ERROR) + ' errors' : '') + (c.WARN ? ', ' + c.WARN + ' warnings' : '');
    sel.appendChild(o);
  });
  var totalErr = 0;
  DAYS.forEach(function (d) { var c = countLv(d.e); totalErr += c.CRIT + c.ERROR; });
  if (totalErr) $('logTabCnt').textContent = totalErr, $('logTabCnt').hidden = false;

  function setDay(i) {
    if (i < 0 || i >= DAYS.length) return;
    state.day = i; sel.value = i;
    // type list for the selected day
    var types = {}; DAYS[i].e.forEach(function (e) { types[e[2]] = 1; });
    var ts = $('logType'), cur = state.type;
    ts.innerHTML = '<option value="">All types</option>';
    Object.keys(types).sort().forEach(function (t) { var o = document.createElement('option'); o.value = o.textContent = t; ts.appendChild(o); });
    state.type = types[cur] ? cur : ''; ts.value = state.type;
    render();
  }
  sel.onchange = function () { setDay(+sel.value); };
  $('logPrev').onclick = function () { setDay(state.day + 1); };   // older
  $('logNext').onclick = function () { setDay(state.day - 1); };   // newer

  function setRange(from, to, hour) {
    state.from = from; state.to = to; state.hour = (hour === undefined ? -1 : hour);
    $('logFrom').value = from; $('logTo').value = to;
    render();
  }
  $('logFrom').onchange = function () { state.from = norm(this.value) || '00:00:00'; state.hour = -1; render(); };
  $('logTo').onchange = function () { state.to = norm(this.value) || '23:59:59'; state.hour = -1; render(); };
  var presets = document.querySelectorAll('[data-range]');
  for (var p = 0; p < presets.length; p++) presets[p].onclick = function () {
    var r = this.getAttribute('data-range').split('-');
    setRange(r[0], r[1]);
  };
  LEVELS.forEach(function (l) {
    var cb = $('lv' + l);
    cb.onchange = function () { state.levels[l] = cb.checked ? 1 : 0; render(); };
  });
  $('logType').onchange = function () { state.type = this.value; render(); };
  var qTimer = null;
  $('logQ').oninput = function () { var v = this.value; clearTimeout(qTimer); qTimer = setTimeout(function () { state.q = v.trim().toLowerCase(); render(); }, 150); };

  function filtered() {
    var d = DAYS[state.day], out = [];
    for (var i = 0; i < d.e.length; i++) {
      var e = d.e[i];
      if (e[0] < state.from || e[0] > state.to) continue;
      if (!state.levels[e[1]]) continue;
      if (state.type && e[2] !== state.type) continue;
      if (state.q && (e[3] + ' ' + e[2]).toLowerCase().indexOf(state.q) < 0) continue;
      out.push(e);
    }
    return out;
  }

  function hi(text) {
    var t = esc(text);
    if (!state.q) return t;
    var q = esc(state.q).replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
    return t.replace(new RegExp('(' + q + ')', 'ig'), '<mark>$1</mark>');
  }

  function renderCards(d) {
    var c = countLv(d.e), whea = d.e.filter(isWhea);
    var html = '<div class="card"><b>' + d.e.length + '</b><span>events this day</span></div>';
    LEVELS.forEach(function (l) { html += '<div class="card"><b class="lv-' + l + '">' + c[l] + '</b><span>' + l + '</span></div>'; });
    html += '<div class="card"><b class="' + (whea.length ? 'lv-ERROR' : 'ok') + '">' + whea.length + '</b><span>WHEA ID 17' +
      (whea.length ? ' (first ' + whea[0][0] + ', last ' + whea[whea.length - 1][0] + ')' : '') + '</span></div>';
    var th = d.e.filter(function (e) { return e[2] === 'THERMAL' && e[1] === 'WARN'; }).length;
    var pr = d.e.filter(function (e) { return e[2] === 'THROTTLE' && e[1] === 'WARN'; }).length;
    html += '<div class="card"><b class="' + (th ? 'lv-WARN' : 'ok') + '">' + th + '</b><span>thermal alerts</span></div>';
    html += '<div class="card"><b class="' + (pr ? 'lv-WARN' : 'ok') + '">' + pr + '</b><span>throttling episodes</span></div>';
    $('logCards').innerHTML = html;
  }

  function renderTimeline(d) {
    var hours = [];
    for (var h = 0; h < 24; h++) hours.push({ CRIT: 0, ERROR: 0, WARN: 0, INFO: 0, n: 0 });
    d.e.forEach(function (e) { var h = +e[0].substr(0, 2); if (hours[h] && hours[h][e[1]] !== undefined) { hours[h][e[1]]++; hours[h].n++; } });
    var max = 1; hours.forEach(function (x) { if (x.n > max) max = x.n; });
    var html = '', lbl = '';
    hours.forEach(function (x, h) {
      var tip = (h < 10 ? '0' : '') + h + ':00-' + (h < 10 ? '0' : '') + h + ':59 | ' + x.n + ' events' +
        (x.CRIT ? ' | CRIT ' + x.CRIT : '') + (x.ERROR ? ' | ERROR ' + x.ERROR : '') + (x.WARN ? ' | WARN ' + x.WARN : '');
      html += '<div class="h' + (state.hour === h ? ' sel' : '') + '" data-h="' + h + '" title="' + tip + '">';
      LEVELS.slice().reverse().forEach(function (l) { if (x[l]) html += '<i class="bg-' + l + '" style="height:' + Math.max(2, x[l] / max * 100) + '%"></i>'; });
      html += '</div>';
      lbl += '<span>' + (h % 3 === 0 ? h + 'h' : '') + '</span>';
    });
    $('logTl').innerHTML = html; $('logTlx').innerHTML = lbl;
    var cols = $('logTl').children;
    for (var i = 0; i < cols.length; i++) cols[i].onclick = function () {
      var h = +this.getAttribute('data-h'), hh = (h < 10 ? '0' : '') + h;
      if (state.hour === h) setRange('00:00:00', '23:59:59');
      else setRange(hh + ':00:00', hh + ':59:59', h);
    };
  }

  function render() {
    var d = DAYS[state.day];
    $('logPrev').disabled = state.day >= DAYS.length - 1;
    $('logNext').disabled = state.day <= 0;
    renderCards(d);
    renderTimeline(d);
    var rows = filtered(), shown = rows.length > MAX_ROWS ? rows.slice(rows.length - MAX_ROWS) : rows;
    var html = '<tr><th>Time</th><th>Level</th><th>Type</th><th>Message</th></tr>';
    for (var i = 0; i < shown.length; i++) {
      var e = shown[i];
      html += '<tr class="r-' + e[1] + (isWhea(e) ? ' whea' : '') + '"><td class="t">' + e[0] + '</td><td class="lv-' + e[1] + '">' + e[1] +
        '</td><td>' + esc(e[2]) + '</td><td>' + hi(e[3]) + '</td></tr>';
    }
    if (!shown.length) html += '<tr><td colspan="4" class="note">No events match the current filters.</td></tr>';
    $('logTable').innerHTML = html;
    $('logCount').textContent = 'Showing ' + shown.length + ' of ' + d.e.length + ' events on ' + fmtDay(d.d) +
      ' (' + state.from.substr(0, 5) + ' - ' + state.to.substr(0, 5) + ')' + (rows.length > shown.length ? ' - only the last ' + MAX_ROWS + ' matches are listed, narrow the filters' : '');
    var pr = document.querySelectorAll('[data-range]');
    for (var j = 0; j < pr.length; j++) pr[j].classList.toggle('on', pr[j].getAttribute('data-range') === state.from + '-' + state.to);
  }

  $('logCsv').onclick = function () {
    var d = DAYS[state.day], rows = filtered();
    var q = function (s) { s = String(s); return /[",\r\n]/.test(s) ? '"' + s.replace(/"/g, '""') + '"' : s; };
    var csv = '\ufeffDate,Time,Level,Type,Message\r\n' + rows.map(function (e) { return [fmtDay(d.d), e[0], e[1], e[2], e[3]].map(q).join(','); }).join('\r\n') + '\r\n';
    var a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob([csv], { type: 'text/csv;charset=utf-8' }));
    a.download = 'WheaSentinel_Events_' + d.d + '_' + state.from.replace(/:/g, '').substr(0, 4) + '-' + state.to.replace(/:/g, '').substr(0, 4) + '.csv';
    document.body.appendChild(a); a.click(); a.remove();
  };

  document.addEventListener('keydown', function (ev) {
    if ($('tab-log').hidden || /INPUT|SELECT|TEXTAREA/.test(ev.target.tagName)) return;
    if (ev.key === 'ArrowLeft') setDay(state.day + 1);
    else if (ev.key === 'ArrowRight') setDay(state.day - 1);
  });

  setDay(0);
  if (location.hash === '#log') showTab('log');
})();
)WSJS";

// Builds the sealed HTML compliance report (shared by the HTML export and the v2.4.0 evidence bundle).
// outSeal receives the SHA-256 seal embedded in the page.
std::wstring BuildComplianceHtml(std::wstring* outSeal = nullptr) {
    wchar_t compName[MAX_COMPUTERNAME_LENGTH + 1] = {};
    DWORD compLen = MAX_COMPUTERNAME_LENGTH + 1;
    GetComputerNameW(compName, &compLen);

    ComplianceSnapshot comp = CollectComplianceInfo();
    std::wstring genTs = GetTimestamp(L"FULL");

    std::wstring body;
    body += L"<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'>";
    body += L"<title>WheaSentinel v2.4.0 — Hardware Telemetry &amp; Compliance Audit Report</title>";
    body += L"<style>body{font-family:'Segoe UI',sans-serif;background:#121212;color:#eaeaea;margin:32px;line-height:1.5}"
            L"h1{color:#4fc3f7;margin-bottom:4px}h2{color:#81d4fa;border-bottom:1px solid #333;padding-bottom:6px;margin-top:26px}"
            L".meta{color:#9e9e9e;font-size:13px;margin-bottom:20px}"
            L".badge-ok{background:#1b3b2b;color:#66bb6a;padding:4px 10px;border-radius:4px;font-weight:bold;font-size:13px}"
            L".badge-fail{background:#4a1818;color:#ff5252;padding:4px 10px;border-radius:4px;font-weight:bold;font-size:13px}"
            L"table{width:100%;border-collapse:collapse;background:#1e1e1e;margin-top:10px}"
            L"th,td{padding:9px 12px;border:1px solid #2e2e2e;text-align:left;font-size:13.5px}"
            L"th{background:#252526;color:#4fc3f7}.ok{color:#66bb6a;font-weight:bold}.warn{color:#ff5252;font-weight:bold}"
            L".sha{font-family:Consolas,monospace;background:#1a1a1a;padding:8px 12px;border:1px solid #333;color:#81d4fa;font-size:12px;margin-top:16px}"
            L".footer{margin-top:28px;font-size:12px;color:#888;border-top:1px solid #2e2e2e;padding-top:12px}";
    body += LOG_TAB_CSS;
    body += L"</style></head><body>";

    body += L"<h1>WheaSentinel v2.4.0 — Hardware Telemetry &amp; Compliance Audit Report</h1>";
    body += L"<div class='meta'>Host: <strong>" + std::wstring(compName) + L"</strong> | Generated: <strong>" + genTs + L"</strong> | Uptime: <strong>" + comp.uptimeStr + L"</strong></div>";

    bool compliant = (g_novosWhea == 0 && g_novosCrit == 0);
    body += compliant ? L"<span class='badge-ok'>HARDWARE STABILITY STATUS: COMPLIANT (0 UNRESOLVED FAULTS)</span>"
                      : L"<span class='badge-fail'>HARDWARE STABILITY STATUS: ATTENTION REQUIRED (FAULTS LOGGED)</span>";

    // v2.3.0: two tabs, the audit report and the daily event log
    int logDays = 0;
    size_t logEvents = 0;
    std::wstring logData = BuildEventLogDaysScript(g_cfg.reportLogDays, logDays, logEvents);
    body += L"<nav class='tabs'><button class='tab active' data-tab='rep'>Audit Report</button>"
            L"<button class='tab' data-tab='log'>Event Log<span class='cnt' id='logTabCnt' hidden></span></button></nav>";
    body += L"<section id='tab-rep'>";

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
    body += L"<p class='meta'>Section 4 covers the current session only. Earlier days, including WHEA / Level 1 events raised "
            L"while WheaSentinel was not running, are in the <strong>Event Log</strong> tab.</p>";
    body += L"</section>";

    wchar_t logNote[400];
    swprintf_s(logNote, L"<p class='meta'>Source: <code>C:\\tmp\\WheaSentinel_Events_YYYYMMDD.log</code> | %d day(s), %llu event(s) embedded "
               L"(<code>[Logs] ReportDays=%d</code>) | retention: %s</p>",
               logDays, (unsigned long long)logEvents, g_cfg.reportLogDays,
               g_cfg.logRetentionDays > 0 ? (std::to_wstring(g_cfg.logRetentionDays) + L" days").c_str() : L"keep forever");
    body += L"<section id='tab-log' hidden><h2>5. Daily Event Log</h2>";
    body += logNote;
    body += LOG_TAB_HTML;
    body += L"</section>";
    body += L"<script>" + logData + LOG_TAB_JS + L"</script>";

    std::string utf8Body = WideToUtf8(body);
    std::wstring sha256 = ComputeSha256Hex(utf8Body);
    body += L"<div class='sha'><strong>Evidence Integrity Seal (SHA-256):</strong> " + sha256 + L"</div>";
    body += L"<div class='footer'>Developed by Victor Hugo Manata Pontes — M-Labs (Powered by MANATA) in collaboration with Gemini.</div></body></html>";
    if (outSeal) *outSeal = sha256;
    return body;
}

void ExportComplianceHtmlReport() {
    CreateDirectoryW(L"C:\\tmp", NULL);
    std::wstring filePath = L"C:\\tmp\\WheaSentinel_Compliance_" + GetTimestamp(L"FILE") + L".html";
    std::wstring sha256;
    std::wstring body = BuildComplianceHtml(&sha256);

    std::string utf8Path = WideToUtf8(filePath);
    std::ofstream out(utf8Path.c_str(), std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
        out << WideToUtf8(body);
        out.close();
        LogEvent(L"INFO", L"REPORT", L"Compliance report exported: " + filePath + L" | SHA-256 " + sha256);
        ShellExecuteW(NULL, L"open", filePath.c_str(), NULL, NULL, SW_SHOWNORMAL);
    }
}

// ============================================================================
// Compliance Evidence Bundle (v2.4.0)
// One ZIP with the HTML report, a bundle.json summary, the CSV telemetry slice,
// the 24h minute history, the daily event logs, the filtered System event log
// and a SHA-256 manifest.
// The ZIP is written in "stored" mode (no compression) by a small built-in
// writer, so no zlib / shell COM dependency is needed.
// ============================================================================
struct BundleEntry {
    std::string name;   // path inside the ZIP (UTF-8, forward slashes)
    std::string data;   // raw bytes
};

bool ReadFileBytes(const std::wstring& path, std::string& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz = {};
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart > 512LL * 1024 * 1024) { CloseHandle(h); return false; }
    out.assign((size_t)sz.QuadPart, '\0');
    DWORD total = 0;
    while (total < (DWORD)sz.QuadPart) {
        DWORD got = 0;
        if (!ReadFile(h, &out[total], (DWORD)sz.QuadPart - total, &got, NULL) || got == 0) break;
        total += got;
    }
    CloseHandle(h);
    out.resize(total);
    return true;
}

uint32_t ZipCrc32(const std::string& d) {
    static uint32_t table[256];
    static bool init = false;
    if (!init) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        init = true;
    }
    uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char b : d) crc = table[(crc ^ b) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

static void ZipPut16(std::string& s, uint16_t v) { s += (char)(v & 0xFF); s += (char)(v >> 8); }
static void ZipPut32(std::string& s, uint32_t v) { for (int i = 0; i < 4; ++i) s += (char)((v >> (8 * i)) & 0xFF); }

bool WriteFileBytes(const std::wstring& path, const std::string& data) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = WriteFile(h, data.data(), (DWORD)data.size(), &written, NULL);
    CloseHandle(h);
    return ok && written == (DWORD)data.size();
}

// Builds a ZIP in memory (method 0 = stored, UTF-8 names). Returns false if it would need ZIP64.
bool BuildStoredZip(const std::vector<BundleEntry>& entries, std::string& zip) {
    SYSTEMTIME st; GetLocalTime(&st);
    uint16_t dosTime = (uint16_t)((st.wHour << 11) | (st.wMinute << 5) | (st.wSecond / 2));
    uint16_t dosDate = (uint16_t)(((st.wYear - 1980) << 9) | (st.wMonth << 5) | st.wDay);
    std::string central;
    zip.clear();
    for (const auto& e : entries) {
        if (e.data.size() >= 0xF0000000ull || zip.size() + e.data.size() >= 0xF0000000ull) return false;
        uint32_t crc = ZipCrc32(e.data);
        uint32_t size = (uint32_t)e.data.size();
        uint32_t offset = (uint32_t)zip.size();
        ZipPut32(zip, 0x04034B50); ZipPut16(zip, 20); ZipPut16(zip, 0x0800); ZipPut16(zip, 0);
        ZipPut16(zip, dosTime); ZipPut16(zip, dosDate); ZipPut32(zip, crc); ZipPut32(zip, size); ZipPut32(zip, size);
        ZipPut16(zip, (uint16_t)e.name.size()); ZipPut16(zip, 0);
        zip += e.name;
        zip += e.data;

        ZipPut32(central, 0x02014B50); ZipPut16(central, 20); ZipPut16(central, 20); ZipPut16(central, 0x0800); ZipPut16(central, 0);
        ZipPut16(central, dosTime); ZipPut16(central, dosDate); ZipPut32(central, crc); ZipPut32(central, size); ZipPut32(central, size);
        ZipPut16(central, (uint16_t)e.name.size()); ZipPut16(central, 0); ZipPut16(central, 0); ZipPut16(central, 0); ZipPut16(central, 0);
        ZipPut32(central, 0); ZipPut32(central, offset);
        central += e.name;
    }
    uint32_t cdOffset = (uint32_t)zip.size();
    zip += central;
    ZipPut32(zip, 0x06054B50); ZipPut16(zip, 0); ZipPut16(zip, 0);
    ZipPut16(zip, (uint16_t)entries.size()); ZipPut16(zip, (uint16_t)entries.size());
    ZipPut32(zip, (uint32_t)central.size()); ZipPut32(zip, cdOffset); ZipPut16(zip, 0);
    return true;
}

// Value of attribute `attr` on the first <tag ...> element of an event XML (EvtRender uses single quotes).
std::wstring EvtXmlAttr(const std::wstring& xml, const std::wstring& tag, const std::wstring& attr) {
    size_t p = xml.find(L"<" + tag);
    if (p == std::wstring::npos) return L"";
    size_t close = xml.find(L'>', p);
    size_t a = xml.find(attr + L"=", p);
    if (a == std::wstring::npos || a > close) return L"";
    a += attr.size() + 1;
    if (a >= xml.size()) return L"";
    wchar_t q = xml[a];
    size_t b = xml.find(q, a + 1);
    return (b == std::wstring::npos) ? L"" : xml.substr(a + 1, b - a - 1);
}

// Inner text of the first <tag>...</tag> (attributes on the opening tag are allowed).
std::wstring EvtXmlText(const std::wstring& xml, const std::wstring& tag) {
    size_t p = xml.find(L"<" + tag);
    while (p != std::wstring::npos) {
        wchar_t nx = (p + 1 + tag.size() < xml.size()) ? xml[p + 1 + tag.size()] : L'\0';
        if (nx == L'>' || nx == L' ') break;
        p = xml.find(L"<" + tag, p + 1);
    }
    if (p == std::wstring::npos) return L"";
    size_t s = xml.find(L'>', p);
    if (s == std::wstring::npos || xml[s - 1] == L'/') return L"";
    size_t e = xml.find(L"</" + tag + L">", s);
    return (e == std::wstring::npos) ? L"" : xml.substr(s + 1, e - s - 1);
}

std::string JsonStr(const std::wstring& w) { return "\"" + JsonEscape(WideToUtf8(w)) + "\""; }

std::wstring LocalTimeMinusHours(int hours) {
    FILETIME ft; GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER u; u.LowPart = ft.dwLowDateTime; u.HighPart = ft.dwHighDateTime;
    u.QuadPart -= (ULONGLONG)hours * 3600ULL * 10000000ULL;
    ft.dwLowDateTime = u.LowPart; ft.dwHighDateTime = u.HighPart;
    FILETIME lft; FileTimeToLocalFileTime(&ft, &lft);
    SYSTEMTIME st; FileTimeToSystemTime(&lft, &st);
    wchar_t buf[32];
    swprintf_s(buf, L"%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

int YmdFromTimestamp(const std::wstring& ts) {  // "YYYY-MM-DD ..." -> YYYYMMDD
    if (ts.size() < 10) return 0;
    return _wtoi(ts.substr(0, 4).c_str()) * 10000 + _wtoi(ts.substr(5, 2).c_str()) * 100 + _wtoi(ts.substr(8, 2).c_str());
}

std::wstring UtcIsoNow() {
    SYSTEMTIME st; GetSystemTime(&st);
    wchar_t buf[32];
    swprintf_s(buf, L"%04d-%02d-%02dT%02d:%02d:%02dZ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

struct BundleEventRow {
    std::wstring time, provider, level, device, venDev;
    unsigned long long recordId = 0;
    int eventId = 0;
    bool ignored = false;
};

// Filtered System log for the window: every WHEA-Logger event, Kernel-Power 41,
// BugCheck 1001 and any Level 1 (critical) event. Returns <Events> XML (UTF-8).
std::string CollectFilteredEventLog(int hours, std::vector<BundleEventRow>& rows) {
    wchar_t query[640];
    swprintf_s(query,
        L"*[System[(Provider[@Name='Microsoft-Windows-WHEA-Logger'] or "
        L"(Provider[@Name='Microsoft-Windows-Kernel-Power'] and EventID=41) or "
        L"(Provider[@Name='Microsoft-Windows-WER-SystemErrorReporting'] and EventID=1001) or Level=1) "
        L"and TimeCreated[timediff(@SystemTime) <= %llu]]]",
        (unsigned long long)hours * 3600000ULL);
    std::string out = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n<Events>\r\n";
    EVT_HANDLE hq = EvtQuery(NULL, L"System", query, EvtQueryChannelPath | EvtQueryForwardDirection);
    if (!hq) {
        char note[96];
        snprintf(note, sizeof(note), "<!-- EvtQuery failed: Win32 error %lu -->\r\n", GetLastError());
        return out + note + "</Events>\r\n";
    }
    const size_t MAX_EVENTS = 5000;
    EVT_HANDLE batch[64];
    DWORD got = 0;
    while (rows.size() < MAX_EVENTS && EvtNext(hq, 64, batch, 2000, 0, &got)) {
        for (DWORD i = 0; i < got; ++i) {
            DWORD used = 0, props = 0;
            EvtRender(NULL, batch[i], EvtRenderEventXml, 0, NULL, &used, &props);
            std::vector<wchar_t> buf(used / sizeof(wchar_t) + 1, 0);
            if (rows.size() < MAX_EVENTS && EvtRender(NULL, batch[i], EvtRenderEventXml, used, buf.data(), &used, &props)) {
                std::wstring xml(buf.data());
                out += WideToUtf8(xml) + "\r\n";
                BundleEventRow r;
                r.provider = EvtXmlAttr(xml, L"Provider", L"Name");
                r.eventId  = _wtoi(EvtXmlText(xml, L"EventID").c_str());
                r.level    = EvtXmlText(xml, L"Level");
                r.time     = EvtXmlAttr(xml, L"TimeCreated", L"SystemTime");
                r.recordId = wcstoull(EvtXmlText(xml, L"EventRecordID").c_str(), NULL, 10);
                if (r.provider == L"Microsoft-Windows-WHEA-Logger" && r.eventId == 17) {
                    WheaDeviceInfo dev = ExtractWheaPciDevice(xml);
                    r.venDev  = dev.venDevTag;
                    r.device  = dev.friendlyName;
                    r.ignored = !dev.venDevTag.empty() && IsWheaDeviceIgnored(dev.venDevTag);
                }
                rows.push_back(r);
            }
            EvtClose(batch[i]);
        }
    }
    EvtClose(hq);
    if (rows.size() >= MAX_EVENTS) out += "<!-- truncated at 5000 events -->\r\n";
    return out + "</Events>\r\n";
}

void ExportComplianceBundle(HWND owner) {
    HCURSOR oldCur = SetCursor(LoadCursor(NULL, IDC_WAIT));
    CreateDirectoryW(L"C:\\tmp", NULL);

    wchar_t compName[MAX_COMPUTERNAME_LENGTH + 1] = {};
    DWORD compLen = MAX_COMPUTERNAME_LENGTH + 1;
    GetComputerNameW(compName, &compLen);
    const int hours = g_cfg.bundleHours;
    const std::wstring fileTs   = GetTimestamp(L"FILE");
    const std::wstring genLocal = GetTimestamp(L"FULL");
    const std::wstring genUtc   = UtcIsoNow();
    const std::wstring fromTs   = LocalTimeMinusHours(hours);
    const std::wstring zipPath  = L"C:\\tmp\\WheaSentinel_Evidence_" + std::wstring(compName) + L"_" + fileTs + L".zip";

    std::vector<BundleEntry> entries;

    // 1. HTML compliance report (carries its own SHA-256 seal)
    entries.push_back({ "compliance_report.html", WideToUtf8(BuildComplianceHtml()) });

    // 2. CSV telemetry slice (rows inside the window, from the daily telemetry files)
    std::string slice;
    int sliceRows = 0;
    std::vector<std::string> csvSources;
    const std::string cutoff = WideToUtf8(fromTs);
    SYSTEMTIME nowSt;
    const int todayYmd = TodayYmd(nowSt);
    const int firstYmd = YmdFromTimestamp(fromTs);
    std::vector<int> days;
    for (int d = firstYmd; d != 0 && d <= todayYmd && days.size() < 16; d = ShiftYmd(d, 1)) days.push_back(d);
    for (int d : days) {
        wchar_t p[96];
        swprintf_s(p, L"C:\\tmp\\WheaSentinel_Telemetry_%08d.csv", d);
        std::string raw;
        if (!ReadFileBytes(p, raw)) continue;
        csvSources.push_back(WideToUtf8(p));
        size_t pos = 0;
        bool first = true;
        while (pos < raw.size()) {
            size_t nl = raw.find('\n', pos);
            std::string line = raw.substr(pos, (nl == std::string::npos ? raw.size() : nl) - pos);
            pos = (nl == std::string::npos) ? raw.size() : nl + 1;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) continue;
            if (first) { first = false; if (slice.empty()) slice = line + "\r\n"; continue; }
            if (line.compare(0, 19, cutoff) >= 0) { slice += line + "\r\n"; ++sliceRows; }
        }
    }
    if (slice.empty()) {
        slice = "Timestamp,CPU_Load_Pct,CPU_Pkg_Temp_C,CPU_Hotspot_Core,CPU_Hotspot_Temp_C,GPU0_Load_Pct,GPU1_Load_Pct,"
                "Discrete_GPU_Temp_C,NVMe_Max_Temp_C,RAM_Used_GB,WHEA_Errors,Critical_Errors\r\n";
    }
    entries.push_back({ "telemetry_slice.csv", slice });

    // 3. 24h minute history (whole day files that overlap the window)
    std::vector<std::string> histFiles;
    for (int d : days) {
        std::string raw;
        if (!ReadFileBytes(HistoryCsvPath(d), raw)) continue;
        char nm[64];
        snprintf(nm, sizeof(nm), "history/WheaSentinel_History_%08d.csv", d);
        entries.push_back({ nm, raw });
        histFiles.push_back(nm);
    }

    // 4. Filtered Windows System event log
    std::vector<BundleEventRow> evRows;
    entries.push_back({ "event_log.xml", CollectFilteredEventLog(hours, evRows) });

    // 5. Local context: WheaSentinel's daily event logs (v2.3.0) for the window and the PCIe ignore list
    std::vector<std::string> eventLogFiles;
    for (int d : days) {
        std::string raw;
        if (!ReadFileBytes(EventLogPath(d), raw)) continue;
        char nm[64];
        snprintf(nm, sizeof(nm), "event_logs/WheaSentinel_Events_%08d.log", d);
        entries.push_back({ nm, raw });
        eventLogFiles.push_back(nm);
    }
    std::string extra;
    if (ReadFileBytes(L"C:\\tmp\\whea_ignore.txt", extra)) entries.push_back({ "whea_ignore.txt", extra });

    // 6. bundle.json: machine-readable summary + per-file hashes
    ComplianceSnapshot comp = CollectComplianceInfo();
    int wheaTotal = 0, whea17 = 0, whea17Ignored = 0, kp41 = 0, bugcheck = 0, level1 = 0;
    for (const auto& r : evRows) {
        if (r.provider == L"Microsoft-Windows-WHEA-Logger") {
            ++wheaTotal;
            if (r.eventId == 17) { ++whea17; if (r.ignored) ++whea17Ignored; }
        }
        if (r.provider == L"Microsoft-Windows-Kernel-Power" && r.eventId == 41) ++kp41;
        if (r.eventId == 1001 && r.provider == L"Microsoft-Windows-WER-SystemErrorReporting") ++bugcheck;
        if (r.level == L"1") ++level1;
    }
    bool compliant = (whea17 - whea17Ignored == 0 && kp41 == 0 && bugcheck == 0 && level1 == 0);

    std::string j = "{\r\n";
    j += "  \"schema\": \"wheasentinel.evidence-bundle/1\",\r\n";
    j += "  \"generator\": \"WheaSentinel 2.4.0\",\r\n";
    j += "  \"host\": " + JsonStr(compName) + ",\r\n";
    j += "  \"generated_local\": " + JsonStr(genLocal) + ",\r\n";
    j += "  \"generated_utc\": " + JsonStr(genUtc) + ",\r\n";
    j += "  \"window\": { \"hours\": " + std::to_string(hours) + ", \"from_local\": " + JsonStr(fromTs) + ", \"to_local\": " + JsonStr(genLocal) + " },\r\n";
    j += "  \"status\": " + std::string(compliant ? "\"COMPLIANT\"" : "\"ATTENTION_REQUIRED\"") + ",\r\n";
    j += "  \"system\": {\r\n";
    j += "    \"os\": " + JsonStr(comp.osBuild) + ",\r\n";
    j += "    \"board\": " + JsonStr(comp.boardVendor + L" " + comp.boardProduct) + ",\r\n";
    j += "    \"bios\": " + JsonStr(comp.biosVersion) + ",\r\n";
    j += "    \"secure_boot\": " + JsonStr(comp.secureBootStatus) + ",\r\n";
    j += "    \"uptime\": " + JsonStr(comp.uptimeStr) + ",\r\n";
    j += "    \"cpu\": " + JsonStr(g_cpuBrandStr) + ",\r\n";
    j += "    \"cpu_physical_cores\": " + std::to_string(g_cpuCores.size()) + ",\r\n";
    char num[96];
    snprintf(num, sizeof(num), "%.1f", g_ramTotalGB);
    j += "    \"ram_total_gb\": " + std::string(num) + ",\r\n";
    j += "    \"gpus\": [";
    for (size_t i = 0; i < g_gpus.size(); ++i) j += (i ? ", " : "") + JsonStr(g_gpus[i].fullName);
    j += "]\r\n  },\r\n";
    snprintf(num, sizeof(num), "{ \"cpu_c\": %.0f, \"gpu_c\": %.0f, \"nvme_c\": %.0f }", g_cfg.cpuAlertC, g_cfg.gpuAlertC, g_cfg.nvmeAlertC);
    j += "  \"thresholds\": " + std::string(num) + ",\r\n";
    j += "  \"session\": { \"whea_unignored\": " + std::to_string(g_novosWhea) + ", \"critical\": " + std::to_string(g_novosCrit) + " },\r\n";
    j += "  \"telemetry\": { \"csv_logging_enabled\": " + std::string(g_cfg.enableCsvLog ? "true" : "false") +
         ", \"rows\": " + std::to_string(sliceRows) + ", \"sources\": [";
    for (size_t i = 0; i < csvSources.size(); ++i) j += (i ? ", " : "") + ("\"" + JsonEscape(csvSources[i]) + "\"");
    j += "], \"history_files\": [";
    for (size_t i = 0; i < histFiles.size(); ++i) j += (i ? ", " : "") + ("\"" + histFiles[i] + "\"");
    j += "] },\r\n";
    j += "  \"app_event_logs\": [";
    for (size_t i = 0; i < eventLogFiles.size(); ++i) j += (i ? ", " : "") + ("\"" + eventLogFiles[i] + "\"");
    j += "],\r\n";
    j += "  \"events_summary\": { \"total\": " + std::to_string(evRows.size()) +
         ", \"whea_logger\": " + std::to_string(wheaTotal) +
         ", \"whea_id17\": " + std::to_string(whea17) +
         ", \"whea_id17_ignored\": " + std::to_string(whea17Ignored) +
         ", \"kernel_power_41\": " + std::to_string(kp41) +
         ", \"bugcheck_1001\": " + std::to_string(bugcheck) +
         ", \"level1_critical\": " + std::to_string(level1) + " },\r\n";
    j += "  \"events\": [";
    for (size_t i = 0; i < evRows.size(); ++i) {
        const auto& r = evRows[i];
        j += (i ? ",\r\n    " : "\r\n    ");
        j += "{ \"time_utc\": " + JsonStr(r.time) + ", \"record_id\": " + std::to_string(r.recordId) +
             ", \"provider\": " + JsonStr(r.provider) + ", \"event_id\": " + std::to_string(r.eventId) +
             ", \"level\": " + JsonStr(r.level);
        if (!r.venDev.empty() || !r.device.empty())
            j += ", \"pcie_device\": " + JsonStr(r.venDev) + ", \"device_name\": " + JsonStr(r.device) +
                 ", \"ignored\": " + std::string(r.ignored ? "true" : "false");
        j += " }";
    }
    j += evRows.empty() ? "],\r\n" : "\r\n  ],\r\n";
    j += "  \"files\": [";
    for (size_t i = 0; i < entries.size(); ++i) {
        j += (i ? ",\r\n    " : "\r\n    ");
        j += "{ \"name\": \"" + JsonEscape(entries[i].name) + "\", \"bytes\": " + std::to_string(entries[i].data.size()) +
             ", \"sha256\": \"" + WideToUtf8(ComputeSha256Hex(entries[i].data)) + "\" }";
    }
    j += "\r\n  ],\r\n";
    j += "  \"credits\": \"Victor Hugo Manata Pontes \\u2014 M-Labs (Powered by MANATA)\"\r\n}\r\n";
    entries.push_back({ "bundle.json", j });

    // 7. SHA-256 manifest (sha256sum format) over every file in the bundle
    std::string sums;
    for (const auto& e : entries) sums += WideToUtf8(ComputeSha256Hex(e.data)) + "  " + e.name + "\n";
    entries.push_back({ "SHA256SUMS.txt", sums });

    std::string zipBytes;
    bool ok = BuildStoredZip(entries, zipBytes) && WriteFileBytes(zipPath, zipBytes);
    std::wstring zipSha;
    if (ok) {
        zipSha = ComputeSha256Hex(zipBytes);
        size_t slash = zipPath.find_last_of(L'\\');
        WriteFileBytes(zipPath + L".sha256", WideToUtf8(zipSha) + "  " + WideToUtf8(zipPath.substr(slash + 1)) + "\n");
    }
    SetCursor(oldCur);

    if (!ok) {
        MessageBoxW(owner, L().bundleFailMsg, L().bundleTitle, MB_OK | MB_ICONERROR);
        return;
    }
    LogEvent(L"INFO", L"REPORT", L"Evidence bundle exported: " + zipPath + L" | SHA-256 " + zipSha);
    wchar_t msg[1024];
    swprintf_s(msg, L().bundleDoneFmt, zipPath.c_str(), hours, (int)evRows.size(), sliceRows, zipSha.c_str());
    MessageBoxW(owner, msg, L().bundleTitle, MB_OK | MB_ICONINFORMATION);
    std::wstring sel = L"/select,\"" + zipPath + L"\"";
    ShellExecuteW(NULL, L"open", L"explorer.exe", sel.c_str(), NULL, SW_SHOWNORMAL);
}

// Panel "Compliance" button: choose the HTML report or the evidence bundle.
void ShowExportMenu(HWND hwnd) {
    RECT rc = {};
    GetWindowRect(g_btnExport, &rc);
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, ID_TRAY_EXPORT, L().trayExport);
    AppendMenuW(m, MF_STRING, ID_TRAY_BUNDLE, L().trayBundle);
    TrackPopupMenu(m, TPM_LEFTALIGN | TPM_BOTTOMALIGN | TPM_RIGHTBUTTON, rc.left, rc.top, 0, hwnd, NULL);
    DestroyMenu(m);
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

// Small helpers for the rendered event XML.
std::wstring XmlTagText(const std::wstring& xml, const wchar_t* open, const wchar_t* close) {
    size_t p1 = xml.find(open);
    if (p1 == std::wstring::npos) return L"";
    p1 = xml.find(L'>', p1);
    size_t p2 = (p1 == std::wstring::npos) ? std::wstring::npos : xml.find(close, p1);
    if (p2 == std::wstring::npos) return L"";
    return xml.substr(p1 + 1, p2 - p1 - 1);
}

std::wstring XmlAttr(const std::wstring& xml, const wchar_t* key) {   // key like L"Name="
    size_t p = xml.find(key);
    if (p == std::wstring::npos) return L"";
    p += wcslen(key);
    if (p >= xml.size()) return L"";
    wchar_t q = xml[p];
    size_t e = xml.find(q, p + 1);
    return (e == std::wstring::npos) ? L"" : xml.substr(p + 1, e - p - 1);
}

ULONGLONG XmlRecordId(const std::wstring& xml) {
    std::wstring t = XmlTagText(xml, L"<EventRecordID", L"</EventRecordID>");
    return t.empty() ? 0 : std::wcstoull(t.c_str(), NULL, 10);
}

// <TimeCreated SystemTime='2026-12-14T11:00:00.1234567Z'/> (UTC) -> local SYSTEMTIME.
bool XmlEventLocalTime(const std::wstring& xml, SYSTEMTIME& out) {
    size_t p = xml.find(L"<TimeCreated");
    if (p == std::wstring::npos) return false;
    std::wstring v = XmlAttr(xml.substr(p), L"SystemTime=");
    SYSTEMTIME utc = {};
    int Y, M, D, h, m, sec;
    if (swscanf_s(v.c_str(), L"%d-%d-%dT%d:%d:%d", &Y, &M, &D, &h, &m, &sec) != 6) return false;
    utc.wYear = (WORD)Y; utc.wMonth = (WORD)M; utc.wDay = (WORD)D;
    utc.wHour = (WORD)h; utc.wMinute = (WORD)m; utc.wSecond = (WORD)sec;
    return SystemTimeToTzSpecificLocalTime(NULL, &utc, &out) != 0;
}

std::vector<std::wstring> QueryNewestEventsXml(const wchar_t* xpath, DWORD maxCount) {
    std::vector<std::wstring> out;   // oldest first
    EVT_HANDLE hq = EvtQuery(NULL, L"System", xpath, EvtQueryChannelPath | EvtQueryReverseDirection);
    if (!hq) return out;
    std::vector<EVT_HANDLE> events(maxCount, NULL);
    DWORD returned = 0;
    if (EvtNext(hq, maxCount, events.data(), 500, 0, &returned)) {
        for (int i = (int)returned - 1; i >= 0; i--) {
            DWORD bufUsed = 0, propCount = 0;
            EvtRender(NULL, events[i], EvtRenderEventXml, 0, NULL, &bufUsed, &propCount);
            std::vector<wchar_t> xmlBuf(bufUsed / sizeof(wchar_t) + 1, 0);
            if (EvtRender(NULL, events[i], EvtRenderEventXml, bufUsed, xmlBuf.data(), &bufUsed, &propCount))
                out.emplace_back(xmlBuf.data());
            EvtClose(events[i]);
        }
    }
    EvtClose(hq);
    return out;
}

// initOnly: only advance the cut-offs (startup, "Clear"). catchUp (startup only): events newer
// than the persisted cut-off happened while WheaSentinel was closed; write them to the daily
// event log with their own timestamp, without raising alerts.
void CheckSystemEvents(bool initOnly, bool catchUp = false) {
    double maxNvmeCur = 0.0;
    for (const auto& d : g_nvmeDrives) if (d.online && d.currentC > maxNvmeCur) maxNvmeCur = d.currentC;

    // If the System log was cleared, record IDs restart below the saved cut-off: rebase on the newest.
    auto rebaseCut = [&](const std::vector<std::wstring>& list, ULONGLONG& cut) {
        if (catchUp && !list.empty()) {
            ULONGLONG newest = XmlRecordId(list.back());
            if (newest < cut) cut = newest;
        }
    };

    std::vector<std::wstring> wheaXml = QueryNewestEventsXml(L"*[System[Provider[@Name='Microsoft-Windows-WHEA-Logger'] and (EventID=17)]]", 5);
    rebaseCut(wheaXml, g_corteWheaId);
    for (const std::wstring& xml : wheaXml) {
        ULONGLONG recId = XmlRecordId(xml);
        if (recId <= g_corteWheaId) continue;
        ULONGLONG prevCut = g_corteWheaId;
        g_corteWheaId = recId;
        SaveWheaRecordId(recId);

        if (initOnly) {
            if (catchUp && prevCut != 0) {   // prevCut == 0: first run ever, do not import old history
                WheaDeviceInfo dev = ExtractWheaPciDevice(xml);
                std::wstring devName = !dev.friendlyName.empty() ? dev.friendlyName : L"PCIe Device";
                SYSTEMTIME evSt;
                if (!XmlEventLocalTime(xml, evSt)) GetLocalTime(&evSt);
                bool ign = IsWheaDeviceIgnored(dev.venDevTag);
                LogEventAt(evSt, ign ? L"INFO" : L"ERROR", L"WHEA",
                           std::wstring(ign ? L"[ignored device] " : L"") + L"WHEA ID 17 RecordId " + std::to_wstring(recId) +
                           L" | " + devName + L" (" + (!dev.venDevTag.empty() ? dev.venDevTag : L"N/A") + L") | " +
                           dev.aerSummary + L" | raised while WheaSentinel was not running");
            }
            continue;
        }

        WheaDeviceInfo dev = ExtractWheaPciDevice(xml);
        std::wstring devName = !dev.friendlyName.empty() ? dev.friendlyName : L"PCIe Device";
        std::wstring devSummary = devName + L" (" + (!dev.venDevTag.empty() ? dev.venDevTag : L"N/A") + L") | " + dev.aerSummary;
        if (IsWheaDeviceIgnored(dev.venDevTag)) {
            LogEvent(L"INFO", L"WHEA", L"[ignored device] WHEA ID 17 RecordId " + std::to_wstring(recId) + L" | " + devSummary);
            continue;
        }
        g_novosWhea++;
        g_wheaState = StatusState::Event;
        g_wheaTimeStr = GetTimestamp(L"TIME");
        g_wheaLastRecId = recId;
        g_wheaLastDev = dev;

        std::wstring fullTs = GetTimestamp(L"FULL");
        g_sessionWheaHistory.push_back({ fullTs, recId, dev.venDevTag, devName, dev.aerSummary, dev.linkInfo });
        LogEvent(L"ERROR", L"WHEA", L"WHEA ID 17 RecordId " + std::to_wstring(recId) + L" | " + devSummary +
                 (dev.linkInfo.empty() ? L"" : (L" | " + dev.linkInfo)));
        UpdateSystemTray(true, L().trayBalloonWheaTitle, devSummary.c_str(), NIIF_ERROR);
        DispatchFleetAlertAsync(L"WHEA_PCIe_ID17", L"CRITICAL", devSummary, dev.venDevTag,
                                g_cpuTemp.current, g_hotspotTempC, g_gpuTemp.current, maxNvmeCur);
        if (g_cfg.enableBeep) Beep(1000, 300);
    }

    std::vector<std::wstring> critXml = QueryNewestEventsXml(L"*[System[(Level=1)]]", 10);
    rebaseCut(critXml, g_corteCritId);
    for (const std::wstring& xml : critXml) {
        ULONGLONG recId = XmlRecordId(xml);
        if (recId <= g_corteCritId) continue;
        ULONGLONG prevCut = g_corteCritId;
        g_corteCritId = recId;
        SaveCritRecordId(recId);

        std::wstring provider = XmlAttr(xml, L"Provider Name=");
        std::wstring evId = XmlTagText(xml, L"<EventID", L"</EventID>");
        std::wstring desc = L"Level 1 RecordId " + std::to_wstring(recId) + L" | " +
                            (provider.empty() ? L"Unknown provider" : provider) + L" Event ID " + (evId.empty() ? L"?" : evId);

        if (initOnly) {
            if (catchUp && prevCut != 0) {
                SYSTEMTIME evSt;
                if (!XmlEventLocalTime(xml, evSt)) GetLocalTime(&evSt);
                LogEventAt(evSt, L"CRIT", L"SYSTEM", desc + L" | raised while WheaSentinel was not running");
            }
            continue;
        }

        g_novosCrit++;
        g_critState = StatusState::Event;
        g_critTimeStr = GetTimestamp(L"TIME");
        g_critLastRecId = recId;
        LogEvent(L"CRIT", L"SYSTEM", desc);
        UpdateSystemTray(true, L().trayBalloonWheaTitle, L"System Critical Event (Level 1)", NIIF_ERROR);
        DispatchFleetAlertAsync(L"SYSTEM_CRITICAL_LEVEL1", L"CRITICAL",
                                L"Windows System Critical Event (RecordId " + std::to_wstring(recId) + L")",
                                L"SYSTEM", g_cpuTemp.current, g_hotspotTempC, g_gpuTemp.current, maxNvmeCur);
        if (g_cfg.enableBeep) Beep(750, 450);
    }
}

// ADR-015: (re)create the four UI fonts with the face of the current language
// (Segoe UI, or Microsoft YaHei UI / Yu Gothic UI for ZH / JA). Old handles are
// deleted by the caller only after every control has been given the new ones.
void CreateUiFonts() {
    const wchar_t* face = LANG_INFO[(int)g_lang].uiFont;
    g_fontBold  = CreateFontW(15, 0, 0, 0, FW_BOLD,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
    g_fontReg   = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
    g_fontSmall = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
    g_fontTiny  = CreateFontW(11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
}

void ApplyUiFontsToControls() {
    HWND ctl[] = { g_btnSettings, g_btnLang, g_btnExport, g_btnLog, g_btnZerar, g_btnChartPrev, g_btnChartNext, g_btnChartToday };
    for (HWND h : ctl) if (h) SendMessageW(h, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
}

// Language picker: popup with every language in its own name, current one checked.
void ShowLanguageMenu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    for (int i = 0; i < LANG_COUNT; ++i) {
        std::wstring label = std::wstring(LANG_INFO[i].nativeName) + L"  (" + LANG_INFO[i].code + L")";
        AppendMenuW(menu, MF_STRING | ((int)g_lang == i ? MF_CHECKED : 0), ID_LANG_BASE + i, label.c_str());
    }
    RECT rc = {};
    GetWindowRect(g_btnLang, &rc);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_BOTTOMALIGN | TPM_RIGHTBUTTON, rc.left, rc.top, 0, hwnd, NULL);
    DestroyMenu(menu);
}

void ApplyLanguageUI();

void SetLanguage(AppLang lang) {
    if (lang == g_lang) return;
    g_lang = lang;
    SaveLangPref(g_lang);
    HFONT old[4] = { g_fontBold, g_fontReg, g_fontSmall, g_fontTiny };
    CreateUiFonts();
    ApplyUiFontsToControls();
    for (HFONT f : old) if (f) DeleteObject(f);
    ApplyLanguageUI();
}

void ApplyLanguageUI() {
    if (!g_hwndMain) return;
    SetWindowTextW(g_hwndMain, L().winTitle);
    SetWindowTextW(g_btnLog, L().btnLog);
    SetWindowTextW(g_btnZerar, L().btnClear);
    SetWindowTextW(g_btnExport, L().btnExport);
    SetWindowTextW(g_btnLang, L().btnLang);
    SetWindowTextW(g_btnSettings, L().btnSettings);
    if (g_btnChartToday) SetWindowTextW(g_btnChartToday, CDT().today);
    if (g_hwndChart) InvalidateRect(g_hwndChart, NULL, FALSE);
    InvalidateRect(g_hwndMain, NULL, FALSE);
}

// v2.3.0: edge-triggered thermal / throttling entries for the daily event log
// (independent of the tray balloon flag, which "Clear" and Settings reset).
bool g_thermLogActive = false;
ULONGLONG g_thermLogStartMs = 0;
double g_thermLogPeakCpu = 0.0, g_thermLogPeakGpu = 0.0, g_thermLogPeakNvme = 0.0;
bool g_throttleLogActive = false;
ULONGLONG g_throttleLogStartMs = 0;
bool g_gpuThrottleLogActive = false;
ULONGLONG g_gpuThrottleLogStartMs = 0;

std::wstring FormatDurationW(ULONGLONG ms) {
    ULONGLONG s = ms / 1000;
    wchar_t b[48];
    if (s >= 3600) swprintf_s(b, L"%lluh %02llum %02llus", s / 3600, (s / 60) % 60, s % 60);
    else           swprintf_s(b, L"%llum %02llus", s / 60, s % 60);
    return b;
}

void LogThermalAndThrottleEdges(bool isOverheating, double maxNvmeCur) {
    double cpuNow = g_cpuTemp.hasValue ? std::max(g_cpuTemp.current, g_hotspotTempC) : 0.0;
    double gpuNow = g_gpuTemp.hasValue ? g_gpuTemp.current : 0.0;
    ULONGLONG now = GetTickCount64();
    if (isOverheating && !g_thermLogActive) {
        g_thermLogActive = true;
        g_thermLogStartMs = now;
        g_thermLogPeakCpu = cpuNow; g_thermLogPeakGpu = gpuNow; g_thermLogPeakNvme = maxNvmeCur;
        std::wstring who;
        if (g_cpuTemp.hasValue && cpuNow >= g_cfg.cpuAlertC) who += L" CPU";
        if (g_gpuTemp.hasValue && gpuNow >= g_cfg.gpuAlertC) who += L" GPU";
        if (maxNvmeCur >= g_cfg.nvmeAlertC) who += L" NVMe";
        wchar_t msg[256];
        swprintf_s(msg, L"Threshold exceeded:%s | CPU %.0f C (hotspot %.0f C, limit %.0f) | GPU %.0f C (limit %.0f) | NVMe %.0f C (limit %.0f)",
                   who.c_str(), g_cpuTemp.current, g_hotspotTempC, g_cfg.cpuAlertC, gpuNow, g_cfg.gpuAlertC, maxNvmeCur, g_cfg.nvmeAlertC);
        LogEvent(L"WARN", L"THERMAL", msg);
    } else if (isOverheating) {
        g_thermLogPeakCpu = std::max(g_thermLogPeakCpu, cpuNow);
        g_thermLogPeakGpu = std::max(g_thermLogPeakGpu, gpuNow);
        g_thermLogPeakNvme = std::max(g_thermLogPeakNvme, maxNvmeCur);
    } else if (g_thermLogActive) {
        g_thermLogActive = false;
        wchar_t msg[200];
        swprintf_s(msg, L"Back below thresholds after %s | peaks: CPU %.0f C, GPU %.0f C, NVMe %.0f C",
                   FormatDurationW(now - g_thermLogStartMs).c_str(), g_thermLogPeakCpu, g_thermLogPeakGpu, g_thermLogPeakNvme);
        LogEvent(L"INFO", L"THERMAL", msg);
    }

    if (g_cpuThrottling && !g_throttleLogActive) {
        g_throttleLogActive = true;
        g_throttleLogStartMs = now;
        wchar_t msg[160];
        swprintf_s(msg, L"CPU thermal throttling / PROCHOT active | package %.0f C, hotspot %.0f C (%s)",
                   g_cpuTemp.current, g_hotspotTempC, g_hotspotCoreLabel.empty() ? L"N/A" : g_hotspotCoreLabel.c_str());
        LogEvent(L"WARN", L"THROTTLE", msg);
    } else if (!g_cpuThrottling && g_throttleLogActive) {
        g_throttleLogActive = false;
        LogEvent(L"INFO", L"THROTTLE", L"CPU throttling / PROCHOT cleared after " + FormatDurationW(now - g_throttleLogStartMs));
    }

    if (g_gpuThrottling && !g_gpuThrottleLogActive) {
        g_gpuThrottleLogActive = true;
        g_gpuThrottleLogStartMs = now;
        wchar_t msg[160];
        swprintf_s(msg, L"GPU thermal throttling active | GPU %.0f C (%s)", gpuNow, g_discreteGpuShortName.c_str());
        LogEvent(L"WARN", L"THROTTLE", msg);
    } else if (!g_gpuThrottling && g_gpuThrottleLogActive) {
        g_gpuThrottleLogActive = false;
        LogEvent(L"INFO", L"THROTTLE", L"GPU thermal throttling cleared after " + FormatDurationW(now - g_gpuThrottleLogStartMs));
    }
}

void TickMonitor() {
    if (TodayYmd() != g_lastPurgeYmd) PurgeOldEventLogs();   // midnight: apply retention

    double tCpu = 0.0;
    if (ReadCpuTempPawnIo(tCpu)) g_cpuTemp.Add(tCpu);

    double tGpu = 0.0;
    if (ReadDiscreteGpuTemp(tGpu)) {
        g_gpuThermOnline = true;
        g_gpuTemp.Add(tGpu);
    } else {
        g_gpuThermOnline = false;
    }

    ReadGpuThrottle();
    PollAllStorageDrives();
    UpdateCpuAndRam();
    UpdatePdhCounters();
    int wheaBefore = g_novosWhea, critBefore = g_novosCrit;
    CheckSystemEvents(false);
    BYTE newEvents = 0;
    if (g_novosWhea > wheaBefore) newEvents |= HIST_EV_WHEA;
    if (g_novosCrit > critBefore) newEvents |= HIST_EV_CRIT;
    if (g_cpuThrottling) newEvents |= HIST_EV_THROTTLE;
    if (g_gpuThrottling) newEvents |= HIST_EV_GPU_THROTTLE;
    RecordDayHistory(newEvents);
    RelayoutDayChartsIfNeeded(g_hwndMain);
    if (g_hwndChart && DetailIsToday()) InvalidateRect(g_hwndChart, NULL, FALSE);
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
    LogThermalAndThrottleEdges(isOverheating, maxNvmeCur);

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
    g_chartHits.clear();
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

    // v2.1.0: 24h charts are stacked under each item; 'off' pushes the rest down.
    const bool charts = DayChartsVisible();
    int off = 0;
    if (charts) {
        DrawDayChart(hdc, 12, 58 + off, W - 24, CHART_H, CT().cpuLoad, HS_CPU_LOAD, HS_RAM_PCT,
                     0.0, 100.0, 0.0, COL_BLUE, COL_PURPLE, false);
        off += CHART_STEP;
    }

    wchar_t cpuThermTitle[160];
    const wchar_t* baseCpuTitle = (g_cpuVendor == CpuVendor::AMD) ? L().cpuThermAmd : L().cpuThermIntel;
    if (!g_hotspotCoreLabel.empty() && g_hotspotTempC > 0.0) {
        swprintf_s(cpuThermTitle, L"%s [%s: %.0f°]", baseCpuTitle, g_hotspotCoreLabel.c_str(), g_hotspotTempC);
    } else {
        wcscpy_s(cpuThermTitle, baseCpuTitle);
    }
    if (g_cpuThrottling) wcscat_s(cpuThermTitle, L" | PROCHOT");
    DrawThermometer(hdc, 12, 58 + off, W - 24, 50, cpuThermTitle, g_cpuTemp, g_cfg.cpuAlertC);
    if (charts) {
        DrawDayChart(hdc, 12, 116 + off, W - 24, CHART_H, CT().cpuTemp, HS_CPU_TEMP, -1,
                     20.0, TempChartTop(g_cfg.cpuAlertC), g_cfg.cpuAlertC, COL_ORANGE, COL_ORANGE, true);
        off += CHART_STEP;
    }

    for (size_t idx = 0; idx < g_gpus.size() && idx < 2; ++idx) {
        int yPos = ((idx == 0) ? 116 : 138) + off;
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
    if (charts) {
        DrawDayChart(hdc, 12, 160 + off, W - 24, CHART_H, CT().gpuLoad, HS_GPU0_LOAD,
                     g_gpus.size() > 1 ? HS_GPU1_LOAD : -1, 0.0, 100.0, 0.0, COL_GREEN_TXT, COL_BLUE, false);
        off += CHART_STEP;
    }
    DrawThermometer(hdc, 12, 160 + off, W - 24, 50, gpuThermTitle, g_gpuTemp, g_cfg.gpuAlertC);
    if (charts) {
        DrawDayChart(hdc, 12, 218 + off, W - 24, CHART_H, CT().gpuTemp, HS_GPU_TEMP, -1,
                     20.0, TempChartTop(g_cfg.gpuAlertC), g_cfg.gpuAlertC, COL_ORANGE, COL_ORANGE, true);
        off += CHART_STEP;
    }

    RECT rcNvme = { 12, 218 + off, W - 12, 240 + off };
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
    TextOutW(hdc, 20, 222 + off, nvmeBuf, (int)wcslen(nvmeBuf));
    if (charts) {
        for (size_t i = 0; i < g_nvmeDrives.size() && i < 8; ++i) {
            wchar_t nvTitle[96];
            std::wstring model = g_nvmeDrives[i].modelName.substr(0, 22);
            swprintf_s(nvTitle, CT().nvmeFmt, g_nvmeDrives[i].driveIndex, model.c_str());
            DrawDayChart(hdc, 12, 248 + off, W - 24, CHART_H, nvTitle, HS_NVME0 + std::max(0, std::min(7, g_nvmeDrives[i].driveIndex)), -1,
                         20.0, TempChartTop(g_cfg.nvmeAlertC), g_cfg.nvmeAlertC, COL_ORANGE, COL_ORANGE, true);
            off += CHART_STEP;
        }
    }

    RECT rcWhea = { 12, 248 + off, W - 12, 296 + off };
    HBRUSH brWhea = CreateSolidBrush(g_novosWhea > 0 ? COL_RED_BG : COL_GREEN_BG);
    FillRect(hdc, &rcWhea, brWhea);
    DeleteObject(brWhea);

    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, g_novosWhea > 0 ? COL_RED_TXT : COL_GREEN_TXT);
    wchar_t wheaTitle[96];
    if (g_novosWhea > 0) swprintf_s(wheaTitle, L().wheaAlertFmt, g_novosWhea);
    else wcscpy_s(wheaTitle, L().wheaOkTitle);
    TextOutW(hdc, 20, 255 + off, wheaTitle, (int)wcslen(wheaTitle));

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
    TextOutW(hdc, 20, 274 + off, wheaSub, (int)wcslen(wheaSub));

    RECT rcCrit = { 12, 304 + off, W - 12, 352 + off };
    HBRUSH brCrit = CreateSolidBrush(g_novosCrit > 0 ? COL_RED_BG : COL_GREEN_BG);
    FillRect(hdc, &rcCrit, brCrit);
    DeleteObject(brCrit);

    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, g_novosCrit > 0 ? COL_RED_TXT : COL_GREEN_TXT);
    wchar_t critTitle[96];
    if (g_novosCrit > 0) swprintf_s(critTitle, L().critAlertFmt, g_novosCrit);
    else wcscpy_s(critTitle, L().critOkTitle);
    TextOutW(hdc, 20, 311 + off, critTitle, (int)wcslen(critTitle));

    wchar_t critSub[128];
    if (g_critState == StatusState::Event) swprintf_s(critSub, L().critEventFmt, g_critTimeStr.c_str(), g_critLastRecId);
    else if (g_critState == StatusState::Cleared) wcscpy_s(critSub, L().critClearedSub);
    else wcscpy_s(critSub, L().critStableSub);

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 20, 330 + off, critSub, (int)wcslen(critSub));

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
    LogEvent(L"INFO", L"USER", L"Alerts cleared by the user (WHEA " + std::to_wstring(g_novosWhea) +
             L", critical " + std::to_wstring(g_novosCrit) + L"); session min / max reset");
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

void OpenEventLogFile() {   // v2.3.0: today's daily event log
    std::wstring path = EventLogPath(TodayYmd());
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        LogEvent(L"INFO", L"APP", L().logCreatedMsg);
    }
    ShellExecuteW(NULL, L"open", L"notepad.exe", path.c_str(), NULL, SW_SHOWNORMAL);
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
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_BUNDLE,    L().trayBundle);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_TESTFLEET, L().trayTestFleet);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_SETTINGS,  L().traySettings);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_CONFIG,    L().trayConfig);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_RELOAD,    L().trayReload);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_LOG,       L().trayLog);
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT,      L().trayExit);

    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(hMenu);
}

// ============================================================================
// Native Win32 Settings Modal (v2.0.2) - SettingsWndProc
// Dark-themed owner-disabled modal that edits every config.ini key
// ([Thresholds], [Display], [Alerts], [Telemetry], [Fleet]) and applies it live.
// PT-BR strings use \uXXXX escapes to stay codepage-safe.
// ============================================================================
#define IDC_SET_POLL        1001
#define IDC_SET_CPU         1002
#define IDC_SET_GPU         1003
#define IDC_SET_NVME        1004
#define IDC_SET_STARTMIN    1005
#define IDC_SET_TOPMOST     1006
#define IDC_SET_OSD         1007
#define IDC_SET_OPACITY     1008
#define IDC_SET_BEEP        1009
#define IDC_SET_BALLOONS    1010
#define IDC_SET_CSV         1011
#define IDC_SET_CSVINT      1012
#define IDC_SET_WEBHOOK     1013
#define IDC_SET_URL         1014
#define IDC_SET_SYSLOG      1015
#define IDC_SET_HOST        1016
#define IDC_SET_PORT        1017
#define IDC_SET_CHARTS      1018
#define IDC_SET_LOGDAYS     1019
#define IDC_SET_BUNDLEH     1020
#define IDC_SET_OPENINI     1102

struct SettingsText {
    const wchar_t* title;
    const wchar_t* grpThresholds;
    const wchar_t* lblPoll;
    const wchar_t* lblCpu;
    const wchar_t* lblGpu;
    const wchar_t* lblNvme;
    const wchar_t* grpDisplay;
    const wchar_t* chkStartMin;
    const wchar_t* chkTopmost;
    const wchar_t* chkOsd;
    const wchar_t* lblOpacity;
    const wchar_t* chkCharts;
    const wchar_t* grpAlerts;
    const wchar_t* chkBeep;
    const wchar_t* chkBalloons;
    const wchar_t* grpTelemetry;
    const wchar_t* chkCsv;
    const wchar_t* lblCsvInt;
    const wchar_t* lblLogDays;
    const wchar_t* lblBundleH;
    const wchar_t* grpFleet;
    const wchar_t* chkWebhook;
    const wchar_t* lblUrl;
    const wchar_t* chkSyslog;
    const wchar_t* lblHost;
    const wchar_t* lblPort;
    const wchar_t* btnSave;
    const wchar_t* btnCancel;
    const wchar_t* btnOpenIni;
    const wchar_t* fileFmt;
    const wchar_t* errTitle;
    const wchar_t* errUrl;
    const wchar_t* errHost;
};

const SettingsText SETTINGS_PT = {
    L"Configura\u00e7\u00f5es \u2014 WheaSentinel v2.4.0",
    L"Limiares e Leitura [Thresholds]",
    L"Intervalo de leitura (ms, 500\u201310000)",
    L"Alerta de CPU (\u00b0C, 50\u2013115)",
    L"Alerta de GPU (\u00b0C, 50\u2013115)",
    L"Alerta de NVMe (\u00b0C, 45\u201395)",
    L"Exibi\u00e7\u00e3o e OSD [Display]",
    L"Iniciar minimizado na bandeja",
    L"Sempre vis\u00edvel (sobre outras janelas)",
    L"Modo OSD transparente (click-through)",
    L"Opacidade do OSD (80\u2013255)",
    L"Gr\u00e1ficos de 24h abaixo de cada item",
    L"Alertas Locais [Alerts]",
    L"Bipe sonoro em eventos WHEA / cr\u00edticos",
    L"Bal\u00f5es de notifica\u00e7\u00e3o na bandeja",
    L"Telemetria [Telemetry]",
    L"Grava\u00e7\u00e3o cont\u00ednua em CSV",
    L"Intervalo do CSV (s, 1\u20133600)",
    L"Reten\u00e7\u00e3o do log di\u00e1rio (dias, 0 = sempre)",
    L"Janela do pacote de evid\u00eancias (h, 1\u2013168)",
    L"Encaminhamento para Frotas [Fleet]",
    L"Enviar Webhook JSON (HTTP / HTTPS)",
    L"URL:",
    L"Enviar UDP Syslog",
    L"Host:",
    L"Porta:",
    L"Salvar && Aplicar",
    L"Cancelar",
    L"Abrir config.ini",
    L"Arquivo: %s",
    L"WheaSentinel \u2014 Configura\u00e7\u00f5es",
    L"A URL do Webhook deve come\u00e7ar com http:// ou https://.",
    L"Informe o host do Syslog (nome ou IP)."
};

const SettingsText SETTINGS_EN = {
    L"Settings \u2014 WheaSentinel v2.4.0",
    L"Thresholds && Polling [Thresholds]",
    L"Polling interval (ms, 500\u201310000)",
    L"CPU alert (\u00b0C, 50\u2013115)",
    L"GPU alert (\u00b0C, 50\u2013115)",
    L"NVMe alert (\u00b0C, 45\u201395)",
    L"Display && OSD [Display]",
    L"Start minimized to tray",
    L"Always on top",
    L"Transparent OSD overlay (click-through)",
    L"OSD opacity (80\u2013255)",
    L"24h charts under each item",
    L"Local Alerts [Alerts]",
    L"Beep on WHEA / critical events",
    L"System Tray notification balloons",
    L"Telemetry [Telemetry]",
    L"Continuous CSV telemetry log",
    L"CSV interval (s, 1\u20133600)",
    L"Daily event log retention (days, 0 = forever)",
    L"Evidence bundle window (h, 1\u2013168)",
    L"Fleet Forwarding [Fleet]",
    L"Send JSON Webhook (HTTP / HTTPS)",
    L"URL:",
    L"Send UDP Syslog",
    L"Host:",
    L"Port:",
    L"Save && Apply",
    L"Cancel",
    L"Open config.ini",
    L"File: %s",
    L"WheaSentinel \u2014 Settings",
    L"The Webhook URL must start with http:// or https://.",
    L"Please enter the Syslog host (name or IP)."
};

const SettingsText SETTINGS_ES = {
    L"Configuraci\u00f3n \u2014 WheaSentinel v2.4.0",
    L"Umbrales y sondeo [Thresholds]",
    L"Intervalo de sondeo (ms, 500\u201310000)",
    L"Alerta de CPU (\u00b0C, 50\u2013115)",
    L"Alerta de GPU (\u00b0C, 50\u2013115)",
    L"Alerta de NVMe (\u00b0C, 45\u201395)",
    L"Pantalla y OSD [Display]",
    L"Iniciar minimizado en la bandeja",
    L"Siempre visible (sobre otras ventanas)",
    L"Superposici\u00f3n OSD transparente (clic a trav\u00e9s)",
    L"Opacidad del OSD (80\u2013255)",
    L"Gr\u00e1ficos de 24 h bajo cada elemento",
    L"Alertas locales [Alerts]",
    L"Pitido en eventos WHEA / cr\u00edticos",
    L"Globos de notificaci\u00f3n en la bandeja",
    L"Telemetr\u00eda [Telemetry]",
    L"Registro CSV continuo de telemetr\u00eda",
    L"Intervalo del CSV (s, 1\u20133600)",
    L"Retenci\u00f3n del registro diario (d\u00edas, 0 = siempre)",
    L"Ventana del paquete de evidencias (h, 1\u2013168)",
    L"Reenv\u00edo a flota [Fleet]",
    L"Enviar Webhook JSON (HTTP / HTTPS)",
    L"URL:",
    L"Enviar Syslog UDP",
    L"Host:",
    L"Puerto:",
    L"Guardar && Aplicar",
    L"Cancelar",
    L"Abrir config.ini",
    L"Archivo: %s",
    L"WheaSentinel \u2014 Configuraci\u00f3n",
    L"La URL del Webhook debe empezar por http:// o https://.",
    L"Indique el host de Syslog (nombre o IP)."
};

const SettingsText SETTINGS_FR = {
    L"Param\u00e8tres \u2014 WheaSentinel v2.4.0",
    L"Seuils et interrogation [Thresholds]",
    L"Intervalle d'interrogation (ms, 500\u201310000)",
    L"Alerte CPU (\u00b0C, 50\u2013115)",
    L"Alerte GPU (\u00b0C, 50\u2013115)",
    L"Alerte NVMe (\u00b0C, 45\u201395)",
    L"Affichage et OSD [Display]",
    L"D\u00e9marrer r\u00e9duit dans la zone de notification",
    L"Toujours au premier plan",
    L"Surimpression OSD transparente (clic traversant)",
    L"Opacit\u00e9 de l'OSD (80\u2013255)",
    L"Graphiques 24 h sous chaque \u00e9l\u00e9ment",
    L"Alertes locales [Alerts]",
    L"Bip sur \u00e9v\u00e9nements WHEA / critiques",
    L"Bulles de notification dans la zone de notification",
    L"T\u00e9l\u00e9m\u00e9trie [Telemetry]",
    L"Journal CSV de t\u00e9l\u00e9m\u00e9trie continu",
    L"Intervalle CSV (s, 1\u20133600)",
    L"R\u00e9tention du journal (jours, 0 = toujours)",
    L"Fen\u00eatre du dossier de preuves (h, 1\u2013168)",
    L"Transfert vers la flotte [Fleet]",
    L"Envoyer un Webhook JSON (HTTP / HTTPS)",
    L"URL :",
    L"Envoyer en Syslog UDP",
    L"H\u00f4te :",
    L"Port :",
    L"Appliquer",
    L"Annuler",
    L"Ouvrir config.ini",
    L"Fichier : %s",
    L"WheaSentinel \u2014 Param\u00e8tres",
    L"L'URL du Webhook doit commencer par http:// ou https://.",
    L"Veuillez saisir l'h\u00f4te Syslog (nom ou IP)."
};

const SettingsText SETTINGS_DE = {
    L"Einstellungen \u2014 WheaSentinel v2.4.0",
    L"Schwellwerte && Abfrage [Thresholds]",
    L"Abfrageintervall (ms, 500\u201310000)",
    L"CPU-Alarm (\u00b0C, 50\u2013115)",
    L"GPU-Alarm (\u00b0C, 50\u2013115)",
    L"NVMe-Alarm (\u00b0C, 45\u201395)",
    L"Anzeige && OSD [Display]",
    L"Minimiert im Infobereich starten",
    L"Immer im Vordergrund",
    L"Transparentes OSD-Overlay (Click-Through)",
    L"OSD-Deckkraft (80\u2013255)",
    L"24-h-Diagramme unter jedem Eintrag",
    L"Lokale Alarme [Alerts]",
    L"Signalton bei WHEA- / kritischen Ereignissen",
    L"Benachrichtigungsblasen im Infobereich",
    L"Telemetrie [Telemetry]",
    L"Kontinuierliches CSV-Telemetrieprotokoll",
    L"CSV-Intervall (s, 1\u20133600)",
    L"Tagesprotokoll behalten (Tage, 0 = immer)",
    L"Zeitfenster des Beweispakets (h, 1\u2013168)",
    L"Flottenweiterleitung [Fleet]",
    L"JSON-Webhook senden (HTTP / HTTPS)",
    L"URL:",
    L"UDP-Syslog senden",
    L"Host:",
    L"Port:",
    L"\u00dcbernehmen",
    L"Abbrechen",
    L"config.ini \u00f6ffnen",
    L"Datei: %s",
    L"WheaSentinel \u2014 Einstellungen",
    L"Die Webhook-URL muss mit http:// oder https:// beginnen.",
    L"Bitte den Syslog-Host eingeben (Name oder IP)."
};

const SettingsText SETTINGS_ZH = {
    L"\u8bbe\u7f6e \u2014 WheaSentinel v2.4.0",
    L"\u9608\u503c\u4e0e\u8f6e\u8be2 [Thresholds]",
    L"\u8f6e\u8be2\u95f4\u9694\uff08\u6beb\u79d2\uff0c500\u201310000\uff09",
    L"CPU \u8b66\u62a5\uff08\u00b0C\uff0c50\u2013115\uff09",
    L"GPU \u8b66\u62a5\uff08\u00b0C\uff0c50\u2013115\uff09",
    L"NVMe \u8b66\u62a5\uff08\u00b0C\uff0c45\u201395\uff09",
    L"\u663e\u793a\u4e0e OSD [Display]",
    L"\u542f\u52a8\u65f6\u6700\u5c0f\u5316\u5230\u6258\u76d8",
    L"\u59cb\u7ec8\u7f6e\u9876",
    L"\u900f\u660e OSD \u53e0\u52a0\u5c42\uff08\u70b9\u51fb\u7a7f\u900f\uff09",
    L"OSD \u4e0d\u900f\u660e\u5ea6\uff0880\u2013255\uff09",
    L"\u6bcf\u9879\u4e0b\u65b9\u663e\u793a 24 \u5c0f\u65f6\u56fe\u8868",
    L"\u672c\u5730\u8b66\u62a5 [Alerts]",
    L"WHEA / \u4e25\u91cd\u4e8b\u4ef6\u65f6\u8702\u9e23",
    L"\u7cfb\u7edf\u6258\u76d8\u901a\u77e5\u6c14\u6ce1",
    L"\u9065\u6d4b [Telemetry]",
    L"\u8fde\u7eed CSV \u9065\u6d4b\u8bb0\u5f55",
    L"CSV \u95f4\u9694\uff08\u79d2\uff0c1\u20133600\uff09",
    L"\u6bcf\u65e5\u4e8b\u4ef6\u65e5\u5fd7\u4fdd\u7559\uff08\u5929\uff0c0 = \u6c38\u4e45\uff09",
    L"\u8bc1\u636e\u5305\u65f6\u95f4\u7a97\u53e3\uff08\u5c0f\u65f6\uff0c1\u2013168\uff09",
    L"\u8bbe\u5907\u7fa4\u8f6c\u53d1 [Fleet]",
    L"\u53d1\u9001 JSON Webhook (HTTP / HTTPS)",
    L"URL\uff1a",
    L"\u53d1\u9001 UDP Syslog",
    L"\u4e3b\u673a\uff1a",
    L"\u7aef\u53e3\uff1a",
    L"\u4fdd\u5b58\u5e76\u5e94\u7528",
    L"\u53d6\u6d88",
    L"\u6253\u5f00 config.ini",
    L"\u6587\u4ef6\uff1a%s",
    L"WheaSentinel \u2014 \u8bbe\u7f6e",
    L"Webhook URL \u5fc5\u987b\u4ee5 http:// \u6216 https:// \u5f00\u5934\u3002",
    L"\u8bf7\u8f93\u5165 Syslog \u4e3b\u673a\uff08\u540d\u79f0\u6216 IP\uff09\u3002"
};

const SettingsText SETTINGS_JA = {
    L"\u8a2d\u5b9a \u2014 WheaSentinel v2.4.0",
    L"\u3057\u304d\u3044\u5024\u3068\u30dd\u30fc\u30ea\u30f3\u30b0 [Thresholds]",
    L"\u30dd\u30fc\u30ea\u30f3\u30b0\u9593\u9694 (ms, 500\u201310000)",
    L"CPU \u30a2\u30e9\u30fc\u30c8 (\u00b0C, 50\u2013115)",
    L"GPU \u30a2\u30e9\u30fc\u30c8 (\u00b0C, 50\u2013115)",
    L"NVMe \u30a2\u30e9\u30fc\u30c8 (\u00b0C, 45\u201395)",
    L"\u8868\u793a\u3068 OSD [Display]",
    L"\u30c8\u30ec\u30a4\u306b\u6700\u5c0f\u5316\u3057\u3066\u8d77\u52d5",
    L"\u5e38\u306b\u624b\u524d\u306b\u8868\u793a",
    L"\u900f\u904e OSD \u30aa\u30fc\u30d0\u30fc\u30ec\u30a4 (\u30af\u30ea\u30c3\u30af\u30b9\u30eb\u30fc)",
    L"OSD \u306e\u4e0d\u900f\u660e\u5ea6 (80\u2013255)",
    L"\u5404\u9805\u76ee\u306e\u4e0b\u306b 24 \u6642\u9593\u30b0\u30e9\u30d5\u3092\u8868\u793a",
    L"\u30ed\u30fc\u30ab\u30eb\u30a2\u30e9\u30fc\u30c8 [Alerts]",
    L"WHEA / \u91cd\u5927\u30a4\u30d9\u30f3\u30c8\u3067\u30d3\u30fc\u30d7\u97f3",
    L"\u30b7\u30b9\u30c6\u30e0\u30c8\u30ec\u30a4\u306e\u901a\u77e5\u30d0\u30eb\u30fc\u30f3",
    L"\u30c6\u30ec\u30e1\u30c8\u30ea [Telemetry]",
    L"\u9023\u7d9a CSV \u30c6\u30ec\u30e1\u30c8\u30ea\u30ed\u30b0",
    L"CSV \u9593\u9694 (\u79d2, 1\u20133600)",
    L"\u65e5\u6b21\u30a4\u30d9\u30f3\u30c8\u30ed\u30b0\u306e\u4fdd\u6301 (\u65e5, 0 = \u7121\u671f\u9650)",
    L"\u8a3c\u62e0\u30d1\u30c3\u30b1\u30fc\u30b8\u306e\u5bfe\u8c61\u671f\u9593 (\u6642\u9593, 1\u2013168)",
    L"\u30d5\u30ea\u30fc\u30c8\u8ee2\u9001 [Fleet]",
    L"JSON Webhook \u3092\u9001\u4fe1 (HTTP / HTTPS)",
    L"URL:",
    L"UDP Syslog \u3092\u9001\u4fe1",
    L"\u30db\u30b9\u30c8:",
    L"\u30dd\u30fc\u30c8:",
    L"\u4fdd\u5b58 && \u9069\u7528",
    L"\u30ad\u30e3\u30f3\u30bb\u30eb",
    L"config.ini \u3092\u958b\u304f",
    L"\u30d5\u30a1\u30a4\u30eb: %s",
    L"WheaSentinel \u2014 \u8a2d\u5b9a",
    L"Webhook URL \u306f http:// \u307e\u305f\u306f https:// \u3067\u59cb\u3081\u308b\u5fc5\u8981\u304c\u3042\u308a\u307e\u3059\u3002",
    L"Syslog \u30db\u30b9\u30c8 (\u540d\u524d\u307e\u305f\u306f IP) \u3092\u5165\u529b\u3057\u3066\u304f\u3060\u3055\u3044\u3002"
};

const SettingsText SETTINGS_RU = {
    L"\u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438 \u2014 WheaSentinel v2.4.0",
    L"\u041f\u043e\u0440\u043e\u0433\u0438 \u0438 \u043e\u043f\u0440\u043e\u0441 [Thresholds]",
    L"\u0418\u043d\u0442\u0435\u0440\u0432\u0430\u043b \u043e\u043f\u0440\u043e\u0441\u0430 (\u043c\u0441, 500\u201310000)",
    L"\u0422\u0440\u0435\u0432\u043e\u0433\u0430 CPU (\u00b0C, 50\u2013115)",
    L"\u0422\u0440\u0435\u0432\u043e\u0433\u0430 GPU (\u00b0C, 50\u2013115)",
    L"\u0422\u0440\u0435\u0432\u043e\u0433\u0430 NVMe (\u00b0C, 45\u201395)",
    L"\u041e\u0442\u043e\u0431\u0440\u0430\u0436\u0435\u043d\u0438\u0435 \u0438 OSD [Display]",
    L"\u0417\u0430\u043f\u0443\u0441\u043a\u0430\u0442\u044c \u0441\u0432\u0451\u0440\u043d\u0443\u0442\u044b\u043c \u0432 \u0442\u0440\u0435\u0439",
    L"\u0412\u0441\u0435\u0433\u0434\u0430 \u043f\u043e\u0432\u0435\u0440\u0445 \u0434\u0440\u0443\u0433\u0438\u0445 \u043e\u043a\u043e\u043d",
    L"\u041f\u0440\u043e\u0437\u0440\u0430\u0447\u043d\u044b\u0439 OSD-\u043e\u0432\u0435\u0440\u043b\u0435\u0439 (\u0441\u043a\u0432\u043e\u0437\u043d\u044b\u0435 \u043a\u043b\u0438\u043a\u0438)",
    L"\u041d\u0435\u043f\u0440\u043e\u0437\u0440\u0430\u0447\u043d\u043e\u0441\u0442\u044c OSD (80\u2013255)",
    L"24-\u0447\u0430\u0441\u043e\u0432\u044b\u0435 \u0433\u0440\u0430\u0444\u0438\u043a\u0438 \u043f\u043e\u0434 \u043a\u0430\u0436\u0434\u044b\u043c \u043f\u0443\u043d\u043a\u0442\u043e\u043c",
    L"\u041b\u043e\u043a\u0430\u043b\u044c\u043d\u044b\u0435 \u0442\u0440\u0435\u0432\u043e\u0433\u0438 [Alerts]",
    L"\u0421\u0438\u0433\u043d\u0430\u043b \u043f\u0440\u0438 \u0441\u043e\u0431\u044b\u0442\u0438\u044f\u0445 WHEA / \u043a\u0440\u0438\u0442\u0438\u0447\u0435\u0441\u043a\u0438\u0445",
    L"\u0412\u0441\u043f\u043b\u044b\u0432\u0430\u044e\u0449\u0438\u0435 \u0443\u0432\u0435\u0434\u043e\u043c\u043b\u0435\u043d\u0438\u044f \u0432 \u0442\u0440\u0435\u0435",
    L"\u0422\u0435\u043b\u0435\u043c\u0435\u0442\u0440\u0438\u044f [Telemetry]",
    L"\u041d\u0435\u043f\u0440\u0435\u0440\u044b\u0432\u043d\u044b\u0439 CSV-\u0436\u0443\u0440\u043d\u0430\u043b \u0442\u0435\u043b\u0435\u043c\u0435\u0442\u0440\u0438\u0438",
    L"\u0418\u043d\u0442\u0435\u0440\u0432\u0430\u043b CSV (\u0441, 1\u20133600)",
    L"\u0425\u0440\u0430\u043d\u0435\u043d\u0438\u0435 \u0436\u0443\u0440\u043d\u0430\u043b\u0430 (\u0434\u043d\u0435\u0439, 0 = \u0432\u0441\u0435\u0433\u0434\u0430)",
    L"\u041f\u0435\u0440\u0438\u043e\u0434 \u043f\u0430\u043a\u0435\u0442\u0430 \u0434\u043e\u043a\u0430\u0437\u0430\u0442\u0435\u043b\u044c\u0441\u0442\u0432 (\u0447, 1\u2013168)",
    L"\u041f\u0435\u0440\u0435\u0434\u0430\u0447\u0430 \u0432 \u043f\u0430\u0440\u043a [Fleet]",
    L"\u041e\u0442\u043f\u0440\u0430\u0432\u043b\u044f\u0442\u044c JSON Webhook (HTTP / HTTPS)",
    L"URL:",
    L"\u041e\u0442\u043f\u0440\u0430\u0432\u043b\u044f\u0442\u044c UDP Syslog",
    L"\u0425\u043e\u0441\u0442:",
    L"\u041f\u043e\u0440\u0442:",
    L"\u041f\u0440\u0438\u043c\u0435\u043d\u0438\u0442\u044c",
    L"\u041e\u0442\u043c\u0435\u043d\u0430",
    L"\u041e\u0442\u043a\u0440\u044b\u0442\u044c config.ini",
    L"\u0424\u0430\u0439\u043b: %s",
    L"WheaSentinel \u2014 \u041d\u0430\u0441\u0442\u0440\u043e\u0439\u043a\u0438",
    L"URL \u0432\u0435\u0431\u0445\u0443\u043a\u0430 \u0434\u043e\u043b\u0436\u0435\u043d \u043d\u0430\u0447\u0438\u043d\u0430\u0442\u044c\u0441\u044f \u0441 http:// \u0438\u043b\u0438 https://.",
    L"\u0423\u043a\u0430\u0436\u0438\u0442\u0435 \u0445\u043e\u0441\u0442 Syslog (\u0438\u043c\u044f \u0438\u043b\u0438 IP)."
};

const SettingsText* const SETTINGS_PACKS[] = { &SETTINGS_PT, &SETTINGS_EN, &SETTINGS_ES, &SETTINGS_FR, &SETTINGS_DE, &SETTINGS_ZH, &SETTINGS_JA, &SETTINGS_RU };

const SettingsText& ST() { return *SETTINGS_PACKS[(int)g_lang]; }

const COLORREF COL_EDIT_BG = RGB(45, 45, 48);
HBRUSH g_brSettingsBg   = NULL;
HBRUSH g_brSettingsEdit = NULL;

// Re-applies the in-memory g_cfg to the running monitor (timer, window mode, CSV, repaint).
void ApplyRuntimeConfig(HWND hwnd) {
    KillTimer(hwnd, ID_TIMER);
    SetTimer(hwnd, ID_TIMER, (UINT)g_cfg.pollIntervalMs, NULL);
    g_lastCsvTickMs = 0;
    g_thermalBalloonSent = false;
    ApplyWindowMode(hwnd);
    TickMonitor();
}

std::wstring TrimWide(const std::wstring& s) {
    size_t b = 0, e = s.size();
    while (b < e && iswspace(s[b])) ++b;
    while (e > b && iswspace(s[e - 1])) --e;
    return s.substr(b, e - b);
}

std::wstring GetCtrlText(HWND dlg, int id) {
    HWND h = GetDlgItem(dlg, id);
    int len = h ? GetWindowTextLengthW(h) : 0;
    if (len <= 0) return L"";
    std::wstring buf(len + 1, L'\0');
    GetWindowTextW(h, &buf[0], len + 1);
    buf.resize(len);
    return TrimWide(buf);
}

int GetCtrlInt(HWND dlg, int id, int def, int lo, int hi) {
    std::wstring t = GetCtrlText(dlg, id);
    int v = t.empty() ? def : _wtoi(t.c_str());
    return std::max(lo, std::min(hi, v));
}

bool IsChecked(HWND dlg, int id) { return IsDlgButtonChecked(dlg, id) == BST_CHECKED; }

void SetCtrlInt(HWND dlg, int id, int v) {
    wchar_t b[32];
    swprintf_s(b, L"%d", v);
    SetDlgItemTextW(dlg, id, b);
}

void UpdateSettingsEnableState(HWND dlg) {
    bool wh = IsChecked(dlg, IDC_SET_WEBHOOK);
    bool sl = IsChecked(dlg, IDC_SET_SYSLOG);
    EnableWindow(GetDlgItem(dlg, IDC_SET_URL),  wh);
    EnableWindow(GetDlgItem(dlg, IDC_SET_HOST), sl);
    EnableWindow(GetDlgItem(dlg, IDC_SET_PORT), sl);
    EnableWindow(GetDlgItem(dlg, IDC_SET_CSVINT), IsChecked(dlg, IDC_SET_CSV));
    EnableWindow(GetDlgItem(dlg, IDC_SET_OPACITY), IsChecked(dlg, IDC_SET_OSD));
}

// Validates the form, writes every key to config.ini, reloads and applies it live.
bool SaveSettingsFromModal(HWND dlg) {
    SentinelConfig nc = g_cfg;
    nc.pollIntervalMs = GetCtrlInt(dlg, IDC_SET_POLL, 2000, 500, 10000);
    nc.cpuAlertC      = GetCtrlInt(dlg, IDC_SET_CPU,  85, 50, 115);
    nc.gpuAlertC      = GetCtrlInt(dlg, IDC_SET_GPU,  85, 50, 115);
    nc.nvmeAlertC     = GetCtrlInt(dlg, IDC_SET_NVME, 70, 45, 95);
    nc.startMinimized = IsChecked(dlg, IDC_SET_STARTMIN);
    nc.alwaysOnTop    = IsChecked(dlg, IDC_SET_TOPMOST);
    nc.osdMode        = IsChecked(dlg, IDC_SET_OSD);
    nc.osdOpacity     = GetCtrlInt(dlg, IDC_SET_OPACITY, 215, 80, 255);
    nc.showDayCharts  = IsChecked(dlg, IDC_SET_CHARTS);
    nc.enableBeep         = IsChecked(dlg, IDC_SET_BEEP);
    nc.enableTrayBalloons = IsChecked(dlg, IDC_SET_BALLOONS);
    nc.enableCsvLog   = IsChecked(dlg, IDC_SET_CSV);
    nc.csvIntervalSec = GetCtrlInt(dlg, IDC_SET_CSVINT, 5, 1, 3600);
    nc.logRetentionDays = GetCtrlInt(dlg, IDC_SET_LOGDAYS, 30, 0, 3650);
    nc.bundleHours      = GetCtrlInt(dlg, IDC_SET_BUNDLEH, 24, 1, 168);
    nc.enableWebhook  = IsChecked(dlg, IDC_SET_WEBHOOK);
    nc.webhookUrl     = GetCtrlText(dlg, IDC_SET_URL);
    nc.enableSyslog   = IsChecked(dlg, IDC_SET_SYSLOG);
    nc.syslogHost     = GetCtrlText(dlg, IDC_SET_HOST);
    nc.syslogPort     = GetCtrlInt(dlg, IDC_SET_PORT, 514, 1, 65535);

    if (nc.enableWebhook) {
        std::wstring low = nc.webhookUrl;
        for (auto& c : low) c = (wchar_t)towlower(c);
        if (low.rfind(L"http://", 0) != 0 && low.rfind(L"https://", 0) != 0) {
            MessageBoxW(dlg, ST().errUrl, ST().errTitle, MB_OK | MB_ICONWARNING);
            SetFocus(GetDlgItem(dlg, IDC_SET_URL));
            return false;
        }
    }
    if (nc.enableSyslog && nc.syslogHost.empty()) {
        MessageBoxW(dlg, ST().errHost, ST().errTitle, MB_OK | MB_ICONWARNING);
        SetFocus(GetDlgItem(dlg, IDC_SET_HOST));
        return false;
    }
    if (nc.syslogHost.empty()) nc.syslogHost = L"127.0.0.1";

    // Keep the panel where the user left it (the modal does not edit WindowX / WindowY).
    SaveWindowPositionToConfig(g_hwndMain);

    std::wstring ini = GetConfigIniPath();
    WriteIniInt(L"Thresholds", L"PollIntervalMs", nc.pollIntervalMs, ini);
    WriteIniInt(L"Thresholds", L"CpuTempAlertC",  (int)nc.cpuAlertC,  ini);
    WriteIniInt(L"Thresholds", L"GpuTempAlertC",  (int)nc.gpuAlertC,  ini);
    WriteIniInt(L"Thresholds", L"NvmeTempAlertC", (int)nc.nvmeAlertC, ini);
    WriteIniInt(L"Display", L"StartMinimized", nc.startMinimized ? 1 : 0, ini);
    WriteIniInt(L"Display", L"AlwaysOnTop",    nc.alwaysOnTop ? 1 : 0, ini);
    WriteIniInt(L"Display", L"OsdMode",        nc.osdMode ? 1 : 0, ini);
    WriteIniInt(L"Display", L"OsdOpacity",     nc.osdOpacity, ini);
    WriteIniInt(L"Display", L"ShowDayCharts",  nc.showDayCharts ? 1 : 0, ini);
    WriteIniInt(L"Alerts", L"EnableBeep",         nc.enableBeep ? 1 : 0, ini);
    WriteIniInt(L"Alerts", L"EnableTrayBalloons", nc.enableTrayBalloons ? 1 : 0, ini);
    WriteIniInt(L"Telemetry", L"EnableCsvLog",   nc.enableCsvLog ? 1 : 0, ini);
    WriteIniInt(L"Telemetry", L"CsvIntervalSec", nc.csvIntervalSec, ini);
    WriteIniInt(L"Logs", L"RetentionDays", nc.logRetentionDays, ini);
    WriteIniInt(L"Compliance", L"BundleHours", nc.bundleHours, ini);
    WriteIniInt(L"Fleet", L"EnableWebhook", nc.enableWebhook ? 1 : 0, ini);
    WritePrivateProfileStringW(L"Fleet", L"WebhookUrl", nc.webhookUrl.c_str(), ini.c_str());
    WriteIniInt(L"Fleet", L"EnableSyslog", nc.enableSyslog ? 1 : 0, ini);
    WritePrivateProfileStringW(L"Fleet", L"SyslogHost", nc.syslogHost.c_str(), ini.c_str());
    WriteIniInt(L"Fleet", L"SyslogPort", nc.syslogPort, ini);

    LoadOrCreateConfig();          // single source of truth: re-read what was persisted
    ApplyRuntimeConfig(g_hwndMain);
    LogEvent(L"INFO", L"CONFIG", L"Settings saved from the Settings modal: " + ini);
    PurgeOldEventLogs();           // a shorter retention applies right away
    return true;
}

HWND AddSetCtrl(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id, DWORD exStyle = 0) {
    HWND c = CreateWindowExW(exStyle, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             parent, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)g_fontReg, TRUE);
    return c;
}

void BuildSettingsControls(HWND dlg) {
    const SettingsText& t = ST();
    const int GX = 12, GW = 416, LX = 26, LW = 262, EX = 300, EW = 110, RH = 24;
    const DWORD NUM = WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL;
    const DWORD TXT = WS_TABSTOP | ES_AUTOHSCROLL;
    const DWORD CHK = WS_TABSTOP | BS_AUTOCHECKBOX;
    int y = 10;

    // [Thresholds]
    AddSetCtrl(dlg, L"BUTTON", t.grpThresholds, BS_GROUPBOX, GX, y, GW, 136, -1);
    AddSetCtrl(dlg, L"STATIC", t.lblPoll, 0, LX, y + 26,  LW, 20, -1);
    AddSetCtrl(dlg, L"EDIT",   L"", NUM | WS_GROUP, EX, y + 24,  EW, RH, IDC_SET_POLL, WS_EX_CLIENTEDGE);
    AddSetCtrl(dlg, L"STATIC", t.lblCpu,  0, LX, y + 54,  LW, 20, -1);
    AddSetCtrl(dlg, L"EDIT",   L"", NUM, EX, y + 52,  EW, RH, IDC_SET_CPU, WS_EX_CLIENTEDGE);
    AddSetCtrl(dlg, L"STATIC", t.lblGpu,  0, LX, y + 82,  LW, 20, -1);
    AddSetCtrl(dlg, L"EDIT",   L"", NUM, EX, y + 80,  EW, RH, IDC_SET_GPU, WS_EX_CLIENTEDGE);
    AddSetCtrl(dlg, L"STATIC", t.lblNvme, 0, LX, y + 110, LW, 20, -1);
    AddSetCtrl(dlg, L"EDIT",   L"", NUM, EX, y + 108, EW, RH, IDC_SET_NVME, WS_EX_CLIENTEDGE);
    y += 144;

    // [Display]
    AddSetCtrl(dlg, L"BUTTON", t.grpDisplay, BS_GROUPBOX, GX, y, GW, 154, -1);
    AddSetCtrl(dlg, L"BUTTON", t.chkStartMin, CHK, LX, y + 22, 380, 22, IDC_SET_STARTMIN);
    AddSetCtrl(dlg, L"BUTTON", t.chkTopmost,  CHK, LX, y + 46, 380, 22, IDC_SET_TOPMOST);
    AddSetCtrl(dlg, L"BUTTON", t.chkOsd,      CHK, LX, y + 70, 380, 22, IDC_SET_OSD);
    AddSetCtrl(dlg, L"STATIC", t.lblOpacity, 0, LX, y + 100, LW, 20, -1);
    AddSetCtrl(dlg, L"EDIT",   L"", NUM, EX, y + 98, EW, RH, IDC_SET_OPACITY, WS_EX_CLIENTEDGE);
    AddSetCtrl(dlg, L"BUTTON", t.chkCharts,   CHK, LX, y + 126, 380, 22, IDC_SET_CHARTS);
    y += 162;

    // [Alerts]
    AddSetCtrl(dlg, L"BUTTON", t.grpAlerts, BS_GROUPBOX, GX, y, GW, 76, -1);
    AddSetCtrl(dlg, L"BUTTON", t.chkBeep,     CHK, LX, y + 22, 380, 22, IDC_SET_BEEP);
    AddSetCtrl(dlg, L"BUTTON", t.chkBalloons, CHK, LX, y + 46, 380, 22, IDC_SET_BALLOONS);
    y += 84;

    // [Telemetry]
    AddSetCtrl(dlg, L"BUTTON", t.grpTelemetry, BS_GROUPBOX, GX, y, GW, 136, -1);
    AddSetCtrl(dlg, L"BUTTON", t.chkCsv, CHK, LX, y + 22, 380, 22, IDC_SET_CSV);
    AddSetCtrl(dlg, L"STATIC", t.lblCsvInt, 0, LX, y + 52, LW, 20, -1);
    AddSetCtrl(dlg, L"EDIT",   L"", NUM, EX, y + 50, EW, RH, IDC_SET_CSVINT, WS_EX_CLIENTEDGE);
    AddSetCtrl(dlg, L"STATIC", t.lblLogDays, 0, LX, y + 80, LW, 20, -1);   // v2.3.0: [Logs] RetentionDays
    AddSetCtrl(dlg, L"EDIT",   L"", NUM, EX, y + 78, EW, RH, IDC_SET_LOGDAYS, WS_EX_CLIENTEDGE);
    AddSetCtrl(dlg, L"STATIC", t.lblBundleH, 0, LX, y + 108, LW, 20, -1);  // v2.4.0: [Compliance] BundleHours
    AddSetCtrl(dlg, L"EDIT",   L"", NUM, EX, y + 106, EW, RH, IDC_SET_BUNDLEH, WS_EX_CLIENTEDGE);
    y += 144;

    // [Fleet]
    AddSetCtrl(dlg, L"BUTTON", t.grpFleet, BS_GROUPBOX, GX, y, GW, 136, -1);
    AddSetCtrl(dlg, L"BUTTON", t.chkWebhook, CHK, LX, y + 22, 380, 22, IDC_SET_WEBHOOK);
    AddSetCtrl(dlg, L"STATIC", t.lblUrl, 0, LX, y + 52, 44, 20, -1);
    HWND hUrl = AddSetCtrl(dlg, L"EDIT", L"", TXT, LX + 48, y + 50, 342, RH, IDC_SET_URL, WS_EX_CLIENTEDGE);
    SendMessageW(hUrl, EM_SETLIMITTEXT, 511, 0);
    AddSetCtrl(dlg, L"BUTTON", t.chkSyslog, CHK, LX, y + 80, 380, 22, IDC_SET_SYSLOG);
    AddSetCtrl(dlg, L"STATIC", t.lblHost, 0, LX, y + 108, 44, 20, -1);
    HWND hHost = AddSetCtrl(dlg, L"EDIT", L"", TXT, LX + 48, y + 106, 190, RH, IDC_SET_HOST, WS_EX_CLIENTEDGE);
    SendMessageW(hHost, EM_SETLIMITTEXT, 255, 0);
    AddSetCtrl(dlg, L"STATIC", t.lblPort, 0, LX + 252, y + 108, 52, 20, -1);
    AddSetCtrl(dlg, L"EDIT",   L"", NUM, LX + 306, y + 106, 84, RH, IDC_SET_PORT, WS_EX_CLIENTEDGE);
    y += 144;

    // Footer: active config.ini path + action buttons
    wchar_t fileBuf[MAX_PATH + 32];
    swprintf_s(fileBuf, t.fileFmt, GetConfigIniPath().c_str());
    HWND hFile = AddSetCtrl(dlg, L"STATIC", fileBuf, SS_PATHELLIPSIS, GX, y, GW, 18, -1);
    SendMessageW(hFile, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
    y += 24;
    AddSetCtrl(dlg, L"BUTTON", t.btnOpenIni, WS_TABSTOP | BS_PUSHBUTTON, GX, y, 118, 28, IDC_SET_OPENINI);
    AddSetCtrl(dlg, L"BUTTON", t.btnCancel,  WS_TABSTOP | BS_PUSHBUTTON, 214, y, 90, 28, IDCANCEL);
    AddSetCtrl(dlg, L"BUTTON", t.btnSave,    WS_TABSTOP | BS_DEFPUSHBUTTON, 310, y, 118, 28, IDOK);

    // Populate from the live configuration
    SetCtrlInt(dlg, IDC_SET_POLL, g_cfg.pollIntervalMs);
    SetCtrlInt(dlg, IDC_SET_CPU,  (int)g_cfg.cpuAlertC);
    SetCtrlInt(dlg, IDC_SET_GPU,  (int)g_cfg.gpuAlertC);
    SetCtrlInt(dlg, IDC_SET_NVME, (int)g_cfg.nvmeAlertC);
    CheckDlgButton(dlg, IDC_SET_STARTMIN, g_cfg.startMinimized ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dlg, IDC_SET_TOPMOST,  g_cfg.alwaysOnTop ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dlg, IDC_SET_OSD,      g_cfg.osdMode ? BST_CHECKED : BST_UNCHECKED);
    SetCtrlInt(dlg, IDC_SET_OPACITY, g_cfg.osdOpacity);
    CheckDlgButton(dlg, IDC_SET_CHARTS,   g_cfg.showDayCharts ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dlg, IDC_SET_BEEP,     g_cfg.enableBeep ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dlg, IDC_SET_BALLOONS, g_cfg.enableTrayBalloons ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dlg, IDC_SET_CSV,      g_cfg.enableCsvLog ? BST_CHECKED : BST_UNCHECKED);
    SetCtrlInt(dlg, IDC_SET_CSVINT, g_cfg.csvIntervalSec);
    SetCtrlInt(dlg, IDC_SET_LOGDAYS, g_cfg.logRetentionDays);
    SetCtrlInt(dlg, IDC_SET_BUNDLEH, g_cfg.bundleHours);
    CheckDlgButton(dlg, IDC_SET_WEBHOOK,  g_cfg.enableWebhook ? BST_CHECKED : BST_UNCHECKED);
    SetDlgItemTextW(dlg, IDC_SET_URL, g_cfg.webhookUrl.c_str());
    CheckDlgButton(dlg, IDC_SET_SYSLOG,   g_cfg.enableSyslog ? BST_CHECKED : BST_UNCHECKED);
    SetDlgItemTextW(dlg, IDC_SET_HOST, g_cfg.syslogHost.c_str());
    SetCtrlInt(dlg, IDC_SET_PORT, g_cfg.syslogPort);
    UpdateSettingsEnableState(dlg);
}

void CloseSettingsModal(HWND dlg) {
    // Re-enable the owner before destroying so activation returns to the main panel.
    if (g_hwndMain) EnableWindow(g_hwndMain, TRUE);
    DestroyWindow(dlg);
    if (g_hwndMain && IsWindowVisible(g_hwndMain)) SetForegroundWindow(g_hwndMain);
}

LRESULT CALLBACK SettingsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            if (!g_brSettingsBg)   g_brSettingsBg   = CreateSolidBrush(COL_BG);
            if (!g_brSettingsEdit) g_brSettingsEdit = CreateSolidBrush(COL_EDIT_BG);
            BuildSettingsControls(hwnd);
            return 0;

        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            HWND ctl = (HWND)lParam;
            SetBkColor(hdc, COL_BG);
            SetTextColor(hdc, IsWindowEnabled(ctl) ? COL_TEXT : COL_DIM);  // also disabled edits
            return (LRESULT)g_brSettingsBg;
        }
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, COL_TEXT);
            SetBkColor(hdc, COL_EDIT_BG);
            return (LRESULT)g_brSettingsEdit;
        }
        case WM_CTLCOLORBTN:
            return (LRESULT)g_brSettingsBg;

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDC_SET_WEBHOOK:
                case IDC_SET_SYSLOG:
                case IDC_SET_CSV:
                case IDC_SET_OSD:
                    if (HIWORD(wParam) == BN_CLICKED) UpdateSettingsEnableState(hwnd);
                    return 0;
                case IDOK:
                    if (SaveSettingsFromModal(hwnd)) CloseSettingsModal(hwnd);
                    return 0;
                case IDCANCEL:
                    CloseSettingsModal(hwnd);
                    return 0;
                case IDC_SET_OPENINI:
                    ShellExecuteW(NULL, L"open", L"notepad.exe", GetConfigIniPath().c_str(), NULL, SW_SHOWNORMAL);
                    return 0;
            }
            break;

        case WM_CLOSE:
            CloseSettingsModal(hwnd);
            return 0;

        case WM_DESTROY:
            g_hwndSettings = NULL;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ShowSettingsModal(HWND owner) {
    if (g_hwndSettings) {  // already open: just bring it forward
        ShowWindow(g_hwndSettings, SW_SHOW);
        SetForegroundWindow(g_hwndSettings);
        return;
    }
    static bool registered = false;
    HINSTANCE hInst = GetModuleHandleW(NULL);
    if (!registered) {
        WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
        wc.lpfnWndProc   = SettingsWndProc;
        wc.hInstance     = hInst;
        wc.lpszClassName = L"WheaSentinelSettingsClass";
        wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
        wc.hIcon         = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON));
        wc.hIconSm       = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, 0);
        wc.hbrBackground = CreateSolidBrush(COL_BG);
        registered = (RegisterClassExW(&wc) != 0);
    }

    const DWORD style   = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    const DWORD exStyle = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST | WS_EX_CONTROLPARENT;
    RECT rc = { 0, 0, 440, 756 };
    AdjustWindowRectEx(&rc, style, FALSE, exStyle);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;

    RECT work = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int x = work.left + ((work.right - work.left) - w) / 2;
    int y = work.top + std::max(0L, ((work.bottom - work.top) - h) / 2);

    g_hwndSettings = CreateWindowExW(exStyle, L"WheaSentinelSettingsClass", ST().title, style,
                                     x, y, w, h, owner, NULL, hInst, NULL);
    if (!g_hwndSettings) return;
    EnableWindow(owner, FALSE);  // modal: block the main panel until Save / Cancel
    ShowWindow(g_hwndSettings, SW_SHOW);
    SetForegroundWindow(g_hwndSettings);
    SetFocus(GetDlgItem(g_hwndSettings, IDC_SET_POLL));
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            CreateUiFonts();

            // v2.0.2: bottom bar re-laid out to fit the Settings (Cfg / Config) button
            g_btnSettings = CreateWindowW(L"BUTTON", L().btnSettings, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                        146, 364, 46, 26, hwnd, (HMENU)ID_BTN_SETTINGS, NULL, NULL);
            g_btnLang   = CreateWindowW(L"BUTTON", L().btnLang, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                        196, 364, 30, 26, hwnd, (HMENU)ID_BTN_LANG, NULL, NULL);
            g_btnExport = CreateWindowW(L"BUTTON", L().btnExport, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                        230, 364, 72, 26, hwnd, (HMENU)ID_BTN_EXPORT, NULL, NULL);
            g_btnLog    = CreateWindowW(L"BUTTON", L().btnLog, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                        306, 364, 36, 26, hwnd, (HMENU)ID_BTN_LOG, NULL, NULL);
            g_btnZerar  = CreateWindowW(L"BUTTON", L().btnClear, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                        346, 364, 42, 26, hwnd, (HMENU)ID_BTN_ZERAR, NULL, NULL);

            SendMessageW(g_btnSettings, WM_SETFONT, (WPARAM)g_fontSmall, TRUE);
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

        case WM_ENDSESSION:   // v2.3.0: a clean shutdown leaves a trace; a crash or power loss does not
            if (wParam) LogEvent(L"INFO", L"APP", (lParam & ENDSESSION_LOGOFF) ? L"User signing out: WheaSentinel stopping"
                                                                                : L"Windows shutting down / restarting: WheaSentinel stopping");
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
                    ShowLanguageMenu(hwnd);
                    break;
                case ID_TRAY_OSD:
                    g_cfg.osdMode = !g_cfg.osdMode;
                    WriteIniInt(L"Display", L"OsdMode", g_cfg.osdMode ? 1 : 0, GetConfigIniPath());
                    LogEvent(L"INFO", L"CONFIG", g_cfg.osdMode ? L"OSD overlay mode enabled" : L"OSD overlay mode disabled");
                    ApplyWindowMode(hwnd);
                    ShowWindow(hwnd, SW_SHOW);
                    break;
                case ID_TRAY_CSV:
                    g_cfg.enableCsvLog = !g_cfg.enableCsvLog;
                    WriteIniInt(L"Telemetry", L"EnableCsvLog", g_cfg.enableCsvLog ? 1 : 0, GetConfigIniPath());
                    LogEvent(L"INFO", L"CONFIG", g_cfg.enableCsvLog ? L"Continuous CSV telemetry enabled" : L"Continuous CSV telemetry disabled");
                    g_lastCsvTickMs = 0;
                    InvalidateRect(hwnd, NULL, FALSE);
                    break;
                case ID_BTN_EXPORT:
                    ShowExportMenu(hwnd);
                    break;
                case ID_TRAY_EXPORT:
                    ExportComplianceHtmlReport();
                    break;
                case ID_TRAY_BUNDLE:
                    ExportComplianceBundle(hwnd);
                    break;
                case ID_TRAY_TESTFLEET: {
                    double maxNv = 0.0;
                    for (const auto& d : g_nvmeDrives) if (d.online && d.currentC > maxNv) maxNv = d.currentC;
                    DispatchFleetAlertAsync(L"FLEET_TEST_PING", L"INFO",
                                            L"WheaSentinel v2.4.0 connectivity test alert",
                                            L"TEST_OK", g_cpuTemp.current, g_hotspotTempC, g_gpuTemp.current, maxNv);
                    LogEvent(L"INFO", L"FLEET", L"Fleet test alert dispatched (Webhook " + std::wstring(g_cfg.enableWebhook ? L"on" : L"off") +
                             L", Syslog " + std::wstring(g_cfg.enableSyslog ? L"on" : L"off") + L")");
                    break;
                }
                case ID_TRAY_CONFIG:
                    ShellExecuteW(NULL, L"open", L"notepad.exe", GetConfigIniPath().c_str(), NULL, SW_SHOWNORMAL);
                    break;
                case ID_BTN_SETTINGS:
                case ID_TRAY_SETTINGS:
                    ShowSettingsModal(hwnd);
                    break;
                case ID_TRAY_RELOAD:
                    LoadOrCreateConfig();
                    LogEvent(L"INFO", L"CONFIG", L"config.ini reloaded: " + GetConfigIniPath());
                    ApplyRuntimeConfig(hwnd);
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
                        LogEvent(L"INFO", L"USER", L"Device added to whea_ignore.txt: " + g_wheaLastDev.venDevTag +
                                 L" (" + g_wheaLastDev.friendlyName + L")");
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
                default:
                    if (LOWORD(wParam) >= ID_LANG_BASE && LOWORD(wParam) < ID_LANG_BASE + LANG_COUNT)
                        SetLanguage((AppLang)(LOWORD(wParam) - ID_LANG_BASE));
                    break;
            }
            return 0;

        case WM_PAINT:
            PaintWindow(hwnd);
            return 0;

        case WM_LBUTTONUP: {  // v2.2.0: click a 24h chart to open the expanded view
            const ChartHit* hit = FindChartHit(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (hit) ShowChartDetail(hwnd, hit->spec);
            return 0;
        }
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hwnd, &pt);
                if (FindChartHit(pt.x, pt.y)) { SetCursor(LoadCursor(NULL, IDC_HAND)); return TRUE; }
            }
            break;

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
            DeleteObject(g_fontTiny);
            ShutdownDayHistory();
            LogEvent(L"INFO", L"APP", L"WheaSentinel closed");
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
    InitDayHistory();

    DiscoverSystemGpus();
    InitPawnIoCpuTelemetry();
    InitGpuThermTelemetry();
    PurgeOldEventLogs();
    g_corteWheaId = LoadWheaRecordId();
    g_corteCritId = LoadCritRecordId();
    CheckSystemEvents(true, true);   // logs WHEA / Level 1 events raised while the app was closed
    {
        int cores = 0;
        for (const auto& c : g_cpuCores) if (c.online) cores++;
        LogEvent(L"INFO", L"APP", L"WheaSentinel v2.4.0 started | CPU: " + g_cpuBrandStr + L" (" + std::to_wstring(cores) +
                 L" cores with sensors) | GPUs: " + std::to_wstring(g_gpus.size()) + L" | config: " + GetConfigIniPath());
    }

    if (PdhOpenQueryW(NULL, 0, &g_pdhQuery) == ERROR_SUCCESS) {
        PdhAddEnglishCounterW(g_pdhQuery, L"\\GPU Engine(*engtype_3D)\\Utilization Percentage", 0, &g_gpuCounter);
        PdhCollectQueryData(g_pdhQuery);
    }

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"WheaSentinelWndClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon   = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON));
    wc.hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, 0);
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
        // Keyboard navigation (Tab / Enter / Esc) inside the Settings modal
        if (g_hwndSettings && IsDialogMessageW(g_hwndSettings, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (hMutex) CloseHandle(hMutex);
    return 0;
}
