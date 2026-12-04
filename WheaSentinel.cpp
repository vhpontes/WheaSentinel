#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winhttp.h>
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
#include <regex>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "wevtapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comctl32.lib")

// IDs dos controles
#define ID_BTN_LOG   101
#define ID_BTN_ZERAR 102
#define ID_TIMER     201

// Cores do tema escuro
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

// Estado global do monitor
bool g_lhmOnline = false;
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
std::wstring g_wheaDetalhe = L"Barramento estável (DEV_AAE0 filtrado)";
std::wstring g_critDetalhe = L"Sem falhas Kernel-Power ou BugCheck";
std::wstring g_horaAtualizacao = L"Iniciando...";

// PDH para GPU 3D
PDH_HQUERY g_pdhQuery = NULL;
PDH_HCOUNTER g_gpuCounter = NULL;

// CPU timing
ULONGLONG g_prevIdle = 0, g_prevKernel = 0, g_prevUser = 0;

// Fontes e controles
HFONT g_fontBold = NULL, g_fontReg = NULL, g_fontSmall = NULL;
HWND g_hwndMain = NULL, g_btnLog = NULL, g_btnZerar = NULL;

const wchar_t* LOG_PATH = L"C:\\tmp\\historico_erros.log";
const wchar_t* WHEA_ID_PATH = L"C:\\tmp\\ultimo_recordid_whea.txt";

void AppendLog(const std::wstring& line) {
    CreateDirectoryW(L"C:\\tmp", NULL);
    int len = WideCharToMultiByte(CP_UTF8, 0, line.c_str(), -1, NULL, 0, NULL, NULL);
    if (len <= 0) return;
    std::string utf8(len - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, line.c_str(), -1, &utf8[0], len, NULL, NULL);

    std::ofstream f("C:\\tmp\\historico_erros.log", std::ios::app | std::ios::binary);
    if (f.is_open()) {
        f << utf8 << "\r\n";
    }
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

// Consulta HTTP local ao LibreHardwareMonitor (porta 8093)
std::string FetchLhmJson() {
    std::string result;
    HINTERNET hSession = WinHttpOpen(L"MonitorHardwareCpp/1.0", WINHTTP_ACCESS_TYPE_NO_PROXY, NULL, NULL, 0);
    if (!hSession) return result;

    WinHttpSetTimeouts(hSession, 500, 500, 500, 500);
    HINTERNET hConnect = WinHttpConnect(hSession, L"localhost", 8093, 0);
    if (hConnect) {
        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", L"/data.json", NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
        if (hRequest) {
            if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                WinHttpReceiveResponse(hRequest, NULL)) {
                DWORD dwSize = 0;
                do {
                    dwSize = 0;
                    if (!WinHttpQueryDataAvailable(hRequest, &dwSize) || dwSize == 0) break;
                    std::vector<char> buffer(dwSize + 1, 0);
                    DWORD dwDownloaded = 0;
                    if (WinHttpReadData(hRequest, buffer.data(), dwSize, &dwDownloaded) && dwDownloaded > 0) {
                        result.append(buffer.data(), dwDownloaded);
                    }
                } while (dwSize > 0);
            }
            WinHttpCloseHandle(hRequest);
        }
        WinHttpCloseHandle(hConnect);
    }
    WinHttpCloseHandle(hSession);
    return result;
}

// Extrai o valor numérico logo após encontrar o SensorId no JSON
bool ExtractTempBySensorId(const std::string& json, const std::string& sensorId, double& outTemp) {
    size_t pos = json.find(sensorId);
    if (pos == std::string::npos) return false;

    // Delimita exatamente o objeto JSON { ... } ao qual este SensorId pertence
    size_t objStart = json.rfind('{', pos);
    size_t objEnd   = json.find('}', pos);
    if (objStart == std::string::npos || objEnd == std::string::npos) return false;

    std::string obj = json.substr(objStart, objEnd - objStart + 1);
    size_t valPos = obj.find("\"Value\"");
    if (valPos == std::string::npos) return false;

    size_t colon  = obj.find(':', valPos);
    size_t quote1 = obj.find('"', colon + 1);
    size_t quote2 = obj.find('"', quote1 + 1);
    if (quote1 == std::string::npos || quote2 == std::string::npos) return false;

    std::string valStr = obj.substr(quote1 + 1, quote2 - quote1 - 1);
    std::string numStr;
    for (char c : valStr) {
        if ((c >= '0' && c <= '9') || c == '.' || c == ',') {
            numStr += (c == ',' ? '.' : c);
        } else if (!numStr.empty()) {
            break;
        }
    }
    if (numStr.empty()) return false;
    outTemp = std::stod(numStr);
    return true;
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

void UpdateGpuUsage() {
    if (!g_pdhQuery || !g_gpuCounter) return;
    if (PdhCollectQueryData(g_pdhQuery) != ERROR_SUCCESS) return;

    DWORD bufSize = 0, itemCount = 0;
    PDH_STATUS status = PdhGetFormattedCounterArrayW(g_gpuCounter, PDH_FMT_DOUBLE, &bufSize, &itemCount, NULL);
    if (status != PDH_MORE_DATA || bufSize == 0) return;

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

// Consulta eventos no log System via Windows Event Log API
void CheckSystemEvents(bool initOnly) {
    // 1. WHEA-Logger ID 17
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

                        // Filtra silenciosamente o áudio HDMI/DP desabilitado
                        if (xml.find(L"VEN_1002&amp;DEV_AAE0") == std::wstring::npos &&
                            xml.find(L"VEN_1002&DEV_AAE0") == std::wstring::npos) {
                            g_novosWhea++;
                            std::wstring hora = GetTimestamp(L"TIME");
                            g_wheaDetalhe = L"[" + hora + L"] Erro PCIe detectado (RecordId " + std::to_wstring(recId) + L")";
                            AppendLog(L"[" + GetTimestamp(L"FULL") + L"] [WHEA ID 17] RecordId " + std::to_wstring(recId) + L" | Dispositivo PCIe");
                            Beep(1000, 300);
                        }
                    }
                }
                EvtClose(events[i]);
            }
        }
        EvtClose(hWhea);
    }

    // 2. Eventos Críticos (Level = 1)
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
                    std::wstring hora = GetTimestamp(L"TIME");
                    g_critDetalhe = L"[" + hora + L"] Falha Crítica (RecordId " + std::to_wstring(recId) + L")";
                    AppendLog(L"[" + GetTimestamp(L"FULL") + L"] [CRITICO] RecordId " + std::to_wstring(recId));
                    Beep(750, 450);
                }
            }
            EvtClose(ev);
        }
        EvtClose(hCrit);
    }
}

void TickMonitor() {
    std::string json = FetchLhmJson();
    if (!json.empty()) {
        double tCpu = 0.0, tAmd = 0.0;
        bool okCpu = ExtractTempBySensorId(json, "/intelcpu/0/temperature/14", tCpu); // CPU Package
        bool okAmd = ExtractTempBySensorId(json, "/gpu-amd/0/temperature/0", tAmd);   // GPU Core
        g_lhmOnline = (okCpu || okAmd);
        if (okCpu) g_cpuTemp.Add(tCpu);
        if (okAmd) g_amdTemp.Add(tAmd);
    } else {
        g_lhmOnline = false;
    }

    UpdateCpuAndRam();
    UpdateGpuUsage();
    CheckSystemEvents(false);
    g_horaAtualizacao = L"Atualizado: " + GetTimestamp(L"TIME");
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
        swprintf_s(statsBuf, L"Mín: %.0f°  |  Méd: %.1f°  |  Máx: %.0f°", stats.minVal, stats.Avg(), stats.maxVal);
    } else {
        wcscpy_s(statsBuf, L"Mín: --  |  Méd: --  |  Máx: --");
    }
    SetTextColor(hdc, COL_MUTED);
    RECT rcStats = { x + 110, y + 5, x + w - 8, y + 20 };
    DrawTextW(hdc, statsBuf, -1, &rcStats, DT_RIGHT | DT_SINGLELINE);

    // Trilho (30 C a 100 C)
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

        // Marcador vermelho do pico máximo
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

    // Double buffering para evitar qualquer cintilação (flicker)
    HDC hdc = CreateCompatibleDC(hdcWin);
    HBITMAP hbm = CreateCompatibleBitmap(hdcWin, W, H);
    HBITMAP oldBm = (HBITMAP)SelectObject(hdc, hbm);

    HBRUSH brBg = CreateSolidBrush(COL_BG);
    FillRect(hdc, &rcClient, brBg);
    DeleteObject(brBg);

    SetBkMode(hdc, TRANSPARENT);

    // Cabeçalho
    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, COL_BLUE);
    TextOutW(hdc, 12, 12, L"MONITOR DE DESEMPENHO", 21);

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, g_lhmOnline ? COL_GREEN_TXT : COL_ORANGE);
    const wchar_t* modoTxt = g_lhmOnline ? L"Sensores: JSON OK" : L"LHM Web Off";
    RECT rcModo = { 200, 13, W - 12, 28 };
    DrawTextW(hdc, modoTxt, -1, &rcModo, DT_RIGHT | DT_SINGLELINE);

    // Linha CPU / RAM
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

    // Termômetro CPU
    DrawThermometer(hdc, 12, 58, W - 24, 50, L"Termômetro CPU", g_cpuTemp);

    // Linha Intel UHD 770
    SelectObject(hdc, g_fontReg);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 12, 116, L"Intel UHD 770 (GPU 0):", 22);
    wchar_t intelBuf[32];
    swprintf_s(intelBuf, L"%d%%", g_intelLoad);
    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, COL_TEXT);
    TextOutW(hdc, 165, 116, intelBuf, (int)wcslen(intelBuf));

    // Linha Radeon 550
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

    // Termômetro Radeon 550
    DrawThermometer(hdc, 12, 160, W - 24, 50, L"Termômetro Radeon 550", g_amdTemp);

    // Caixa WHEA PCIe
    RECT rcWhea = { 12, 220, W - 12, 268 };
    HBRUSH brWhea = CreateSolidBrush(g_novosWhea > 0 ? COL_RED_BG : COL_GREEN_BG);
    FillRect(hdc, &rcWhea, brWhea);
    DeleteObject(brWhea);

    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, g_novosWhea > 0 ? COL_RED_TXT : COL_GREEN_TXT);
    wchar_t wheaTitle[80];
    if (g_novosWhea > 0) swprintf_s(wheaTitle, L"ALERTA WHEA: %d erro(s) detectado(s)!", g_novosWhea);
    else wcscpy_s(wheaTitle, L"WHEA PCIe (ID 17): 0 novos erros");
    TextOutW(hdc, 20, 227, wheaTitle, (int)wcslen(wheaTitle));

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 20, 246, g_wheaDetalhe.c_str(), (int)g_wheaDetalhe.length());

    // Caixa Sistema (Críticos)
    RECT rcCrit = { 12, 276, W - 12, 324 };
    HBRUSH brCrit = CreateSolidBrush(g_novosCrit > 0 ? COL_RED_BG : COL_GREEN_BG);
    FillRect(hdc, &rcCrit, brCrit);
    DeleteObject(brCrit);

    SelectObject(hdc, g_fontBold);
    SetTextColor(hdc, g_novosCrit > 0 ? COL_RED_TXT : COL_GREEN_TXT);
    wchar_t critTitle[80];
    if (g_novosCrit > 0) swprintf_s(critTitle, L"CRÍTICO: %d falha(s) no sistema!", g_novosCrit);
    else wcscpy_s(critTitle, L"Sistema (Críticos): 0 ocorrências");
    TextOutW(hdc, 20, 283, critTitle, (int)wcslen(critTitle));

    SelectObject(hdc, g_fontSmall);
    SetTextColor(hdc, COL_MUTED);
    TextOutW(hdc, 20, 302, g_critDetalhe.c_str(), (int)g_critDetalhe.length());

    // Rodapé
    SetTextColor(hdc, COL_DIM);
    TextOutW(hdc, 12, H - 26, g_horaAtualizacao.c_str(), (int)g_horaAtualizacao.length());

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

            g_btnLog = CreateWindowW(L"BUTTON", L"Abrir Log", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                     205, 336, 80, 26, hwnd, (HMENU)ID_BTN_LOG, NULL, NULL);
            g_btnZerar = CreateWindowW(L"BUTTON", L"Zerar Alertas", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                       292, 336, 92, 26, hwnd, (HMENU)ID_BTN_ZERAR, NULL, NULL);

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
            if (LOWORD(wParam) == ID_BTN_LOG) {
                if (GetFileAttributesW(LOG_PATH) == INVALID_FILE_ATTRIBUTES) {
                    AppendLog(L"[" + GetTimestamp(L"FULL") + L"] [INFO] Arquivo de log criado.");
                }
                ShellExecuteW(NULL, L"open", L"notepad.exe", LOG_PATH, NULL, SW_SHOWNORMAL);
            } else if (LOWORD(wParam) == ID_BTN_ZERAR) {
                g_novosWhea = 0;
                g_novosCrit = 0;
                g_cpuTemp.Reset();
                g_amdTemp.Reset();
                CheckSystemEvents(true);
                g_wheaDetalhe = L"Alertas zerados às " + GetTimestamp(L"TIME") + L" (DEV_AAE0 filtrado)";
                g_critDetalhe = L"Monitoramento limpo";
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;

        case WM_PAINT:
            PaintWindow(hwnd);
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, ID_TIMER);
            if (g_pdhQuery) PdhCloseQuery(g_pdhQuery);
            DeleteObject(g_fontBold);
            DeleteObject(g_fontReg);
            DeleteObject(g_fontSmall);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    // Trava de instância única
    HANDLE hMutex = CreateMutexW(NULL, TRUE, L"Global\\MonitorHardwareWheaCppMutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        return 0;
    }

    g_corteWheaId = LoadWheaRecordId();
    CheckSystemEvents(true);

    // Inicializa contadores PDH das GPUs
    if (PdhOpenQueryW(NULL, 0, &g_pdhQuery) == ERROR_SUCCESS) {
        PdhAddEnglishCounterW(g_pdhQuery, L"\\GPU Engine(*engtype_3D)\\Utilization Percentage", 0, &g_gpuCounter);
        PdhCollectQueryData(g_pdhQuery);
    }

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"MonitorHardwareWndClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(COL_BG);
    RegisterClassExW(&wc);

    g_hwndMain = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"MonitorHardwareWndClass",
        L"WheaSentinel  Monitor Térmico & PCIe (C++)",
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

