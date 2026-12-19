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
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <objbase.h>
#include <knownfolders.h>
#include <string>
#include <fstream>
#include <cwctype>

// ============================================================================
// WheaSentinel Setup / Uninstaller (v2.4.0) - M-Labs (Powered by MANATA)
// Install:   WheaSentinel_Setup_v2.4.0.exe [/pt | /en]
// Uninstall: "C:\Program Files\WheaSentinel\uninstall.exe" /uninstall [/pt | /en]
// PT-BR strings use \uXXXX escapes to stay codepage-safe.
// ============================================================================

static const wchar_t* APP_VERSION   = L"2.4.0";
static const wchar_t* APP_PUBLISHER = L"M-Labs (Powered by MANATA)";
static const wchar_t* TASK_NAME     = L"WheaSentinel_AutoStart";
static const wchar_t* UNINSTALL_KEY = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\WheaSentinel";
static const wchar_t* UNINSTALL_EXE = L"uninstall.exe";

bool ExtractResourceToFile(int resId, const std::wstring& outPath) {
    HRSRC hRes = FindResourceW(NULL, MAKEINTRESOURCEW(resId), RT_RCDATA);
    if (!hRes) return false;
    HGLOBAL hData = LoadResource(NULL, hRes);
    if (!hData) return false;
    DWORD size = SizeofResource(NULL, hRes);
    void* pBytes = LockResource(hData);
    if (!pBytes || size == 0) return false;
    std::ofstream out(outPath.c_str(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;
    out.write(reinterpret_cast<const char*>(pBytes), size);
    return out.good();
}

bool IsPawnIoServiceInstalled() {
    SC_HANDLE hScm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!hScm) return false;
    SC_HANDLE hSvc = OpenServiceW(hScm, L"PawnIO", SERVICE_QUERY_STATUS);
    bool exists = (hSvc != NULL);
    if (hSvc) CloseServiceHandle(hSvc);
    CloseServiceHandle(hScm);
    return exists;
}

void RunHiddenCommand(const std::wstring& cmdLine, bool wait = true) {
    STARTUPINFOW si = { sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    std::wstring mutableCmd = cmdLine;
    if (CreateProcessW(NULL, &mutableCmd[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        if (wait) WaitForSingleObject(pi.hProcess, INFINITE);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

std::wstring GetKnownFolder(REFKNOWNFOLDERID id, const wchar_t* fallback) {
    PWSTR p = NULL;
    std::wstring out = fallback;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, NULL, &p)) && p) out = p;
    if (p) CoTaskMemFree(p);
    return out;
}

std::wstring GetSystem32Path() {
    wchar_t buf[MAX_PATH] = {};
    UINT n = GetSystemDirectoryW(buf, MAX_PATH);
    return (n > 0 && n < MAX_PATH) ? std::wstring(buf) : std::wstring(L"C:\\Windows\\System32");
}

std::wstring GetSelfPath() {
    wchar_t buf[MAX_PATH] = {};
    GetModuleFileNameW(NULL, buf, MAX_PATH);
    return buf;
}

ULONGLONG GetFileSizeBytes(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA fad = {};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad)) return 0;
    return (static_cast<ULONGLONG>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
}

// Native .lnk creation via IShellLinkW / IPersistFile (no PowerShell, no $env expansion pitfalls).
bool CreateShortcutLink(const std::wstring& lnkPath, const std::wstring& target, const std::wstring& args,
                        const std::wstring& workDir, const std::wstring& iconPath, const std::wstring& description,
                        int showCmd) {
    IShellLinkW* psl = NULL;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void**>(&psl))))
        return false;
    psl->SetPath(target.c_str());
    psl->SetArguments(args.c_str());
    psl->SetWorkingDirectory(workDir.c_str());
    psl->SetIconLocation(iconPath.c_str(), 0);
    psl->SetDescription(description.c_str());
    psl->SetShowCmd(showCmd);

    bool ok = false;
    IPersistFile* ppf = NULL;
    if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&ppf)))) {
        ok = SUCCEEDED(ppf->Save(lnkPath.c_str(), TRUE));
        ppf->Release();
    }
    psl->Release();
    return ok;
}

void SetRegString(HKEY hKey, const wchar_t* name, const std::wstring& val) {
    RegSetValueExW(hKey, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(val.c_str()), (DWORD)((val.size() + 1) * sizeof(wchar_t)));
}

void SetRegDword(HKEY hKey, const wchar_t* name, DWORD val) {
    RegSetValueExW(hKey, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&val), sizeof(val));
}

// Registers WheaSentinel in "Apps & features" / "Programs and Features".
bool RegisterUninstallEntry(const std::wstring& installDir) {
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, UNINSTALL_KEY, 0, NULL, 0, KEY_WRITE | KEY_WOW64_64KEY, NULL, &hKey, NULL) != ERROR_SUCCESS)
        return false;
    std::wstring exe       = installDir + L"\\WheaSentinel.exe";
    std::wstring uninstall = installDir + L"\\" + UNINSTALL_EXE;

    ULONGLONG bytes = 0;
    const wchar_t* files[] = { L"WheaSentinel.exe", L"PawnIOLib.dll", L"IntelMSR.bin", L"RyzenSMU.bin", UNINSTALL_EXE };
    for (const wchar_t* f : files) bytes += GetFileSizeBytes(installDir + L"\\" + f);

    SetRegString(hKey, L"DisplayName",          L"WheaSentinel");
    SetRegString(hKey, L"DisplayVersion",       APP_VERSION);
    SetRegString(hKey, L"Publisher",            APP_PUBLISHER);
    SetRegString(hKey, L"DisplayIcon",          exe + L",0");
    SetRegString(hKey, L"InstallLocation",      installDir);
    SetRegString(hKey, L"UninstallString",      L"\"" + uninstall + L"\" /uninstall");
    SetRegString(hKey, L"QuietUninstallString", L"\"" + uninstall + L"\" /uninstall /quiet");
    SetRegString(hKey, L"URLInfoAbout",         L"https://github.com/vhpontes/WheaSentinel");
    SetRegDword(hKey, L"EstimatedSize", (DWORD)(bytes / 1024));
    SetRegDword(hKey, L"NoModify", 1);
    SetRegDword(hKey, L"NoRepair", 1);
    RegCloseKey(hKey);
    return true;
}

void SaveInitialLanguagePref(bool isPt) {
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\WheaSentinel", 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        const wchar_t* val = isPt ? L"PT" : L"EN";
        RegSetValueExW(hKey, L"Language", 0, REG_SZ, reinterpret_cast<const BYTE*>(val), (DWORD)((wcslen(val) + 1) * sizeof(wchar_t)));
        RegCloseKey(hKey);
    }
}

struct ShortcutPaths {
    std::wstring startMenuDir;   // ...\Start Menu\Programs\WheaSentinel
    std::wstring appLnk;         // ...\WheaSentinel\WheaSentinel.lnk
    std::wstring uninstallLnk;   // ...\WheaSentinel\Desinstalar / Uninstall WheaSentinel.lnk
    std::wstring desktopLnk;     // Public Desktop\WheaSentinel.lnk
    std::wstring legacyLnk;      // pre-v2.0.2 location: ...\Start Menu\Programs\WheaSentinel.lnk
};

ShortcutPaths GetShortcutPaths(bool isPt) {
    ShortcutPaths p;
    std::wstring programs = GetKnownFolder(FOLDERID_CommonPrograms, L"C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs");
    std::wstring desktop  = GetKnownFolder(FOLDERID_PublicDesktop,  L"C:\\Users\\Public\\Desktop");
    p.startMenuDir = programs + L"\\WheaSentinel";
    p.appLnk       = p.startMenuDir + L"\\WheaSentinel.lnk";
    p.uninstallLnk = p.startMenuDir + (isPt ? L"\\Desinstalar WheaSentinel.lnk" : L"\\Uninstall WheaSentinel.lnk");
    p.desktopLnk   = desktop + L"\\WheaSentinel.lnk";
    p.legacyLnk    = programs + L"\\WheaSentinel.lnk";
    return p;
}

void DeleteAllShortcuts() {
    // Remove both language variants so a PT install can be removed by an EN uninstall and vice versa.
    ShortcutPaths pt = GetShortcutPaths(true);
    ShortcutPaths en = GetShortcutPaths(false);
    DeleteFileW(pt.appLnk.c_str());
    DeleteFileW(pt.uninstallLnk.c_str());
    DeleteFileW(en.uninstallLnk.c_str());
    DeleteFileW(pt.desktopLnk.c_str());
    DeleteFileW(pt.legacyLnk.c_str());
    RemoveDirectoryW(pt.startMenuDir.c_str());
}

std::wstring GetInstallDir() {
    return GetKnownFolder(FOLDERID_ProgramFiles, L"C:\\Program Files") + L"\\WheaSentinel";
}

// ----------------------------------------------------------------------------
// Uninstall mode
// ----------------------------------------------------------------------------
int RunUninstall(bool isPt, bool quiet) {
    const wchar_t* title = isPt ? L"WheaSentinel \u2014 Desinstala\u00e7\u00e3o" : L"WheaSentinel \u2014 Uninstall";
    if (!quiet) {
        const wchar_t* ask = isPt
            ? L"Deseja remover o WheaSentinel deste computador?\n\n"
              L"Ser\u00e3o removidos: programa, tarefa de inicializa\u00e7\u00e3o autom\u00e1tica, atalhos e registro em Programas e Recursos.\n"
              L"O driver PawnIO e os relat\u00f3rios/logs em C:\\tmp ser\u00e3o mantidos."
            : L"Do you want to remove WheaSentinel from this computer?\n\n"
              L"This removes the program, the auto-start task, shortcuts, and the Programs and Features entry.\n"
              L"The PawnIO driver and the reports/logs in C:\\tmp are kept.";
        if (MessageBoxW(NULL, ask, title, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
    }

    std::wstring sys32 = GetSystem32Path();
    RunHiddenCommand(L"\"" + sys32 + L"\\taskkill.exe\" /F /IM WheaSentinel.exe");
    RunHiddenCommand(L"\"" + sys32 + L"\\schtasks.exe\" /Delete /F /TN \"" + std::wstring(TASK_NAME) + L"\"");

    DeleteAllShortcuts();
    RegDeleteKeyExW(HKEY_LOCAL_MACHINE, UNINSTALL_KEY, KEY_WOW64_64KEY, 0);
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\WheaSentinel");

    std::wstring installDir = GetInstallDir();
    const wchar_t* files[] = { L"WheaSentinel.exe", L"PawnIOLib.dll", L"IntelMSR.bin", L"RyzenSMU.bin", L"config.ini" };
    for (const wchar_t* f : files) DeleteFileW((installDir + L"\\" + f).c_str());

    // The running uninstaller cannot delete itself: hand off to a detached cmd.exe that waits, then cleans up.
    // If /uninstall was run from a downloaded setup (outside installDir), never delete that file.
    std::wstring self = GetSelfPath();
    std::wstring uninstallPath = installDir + L"\\" + UNINSTALL_EXE;
    if (_wcsicmp(self.c_str(), uninstallPath.c_str()) == 0) {
        std::wstring cmd = L"\"" + sys32 + L"\\cmd.exe\" /C ping 127.0.0.1 -n 3 >nul & del /F /Q \"" + uninstallPath +
                           L"\" & rmdir \"" + installDir + L"\"";
        RunHiddenCommand(cmd, false);
    } else {
        DeleteFileW(uninstallPath.c_str());
        RemoveDirectoryW(installDir.c_str());
    }

    if (!quiet) {
        const wchar_t* done = isPt ? L"O WheaSentinel foi removido." : L"WheaSentinel has been removed.";
        MessageBoxW(NULL, done, title, MB_OK | MB_ICONINFORMATION);
    }
    return 0;
}

// ----------------------------------------------------------------------------
// Install mode
// ----------------------------------------------------------------------------
int RunInstall(bool isPt, bool quiet) {
    const wchar_t* titleSetup = isPt
        ? L"WheaSentinel v2.4.0 \u2014 Instala\u00e7\u00e3o (M-Labs / MANATA)"
        : L"WheaSentinel v2.4.0 \u2014 Setup (M-Labs / MANATA)";

    const wchar_t* promptMsg = isPt
        ? L"Deseja instalar o WheaSentinel v2.4.0 (Telemetria por N\u00facleo & Compliance)?\n\n"
          L"O instalador ir\u00e1:\n"
          L"\u2022 Verificar/instalar o driver de kernel PawnIO (se ausente)\n"
          L"\u2022 Instalar os bin\u00e1rios em C:\\Program Files\\WheaSentinel\n"
          L"\u2022 Configurar inicializa\u00e7\u00e3o autom\u00e1tica elevada no logon do Windows\n"
          L"\u2022 Criar atalhos no Menu Iniciar e na \u00c1rea de Trabalho\n"
          L"\u2022 Registrar o desinstalador em Programas e Recursos"
        : L"Do you want to install WheaSentinel v2.4.0 (Per-Core Telemetry & Compliance)?\n\n"
          L"This setup will:\n"
          L"\u2022 Check/install the signed PawnIO kernel driver (if missing)\n"
          L"\u2022 Deploy binaries to C:\\Program Files\\WheaSentinel\n"
          L"\u2022 Register an elevated auto-start task at Windows logon\n"
          L"\u2022 Create Start Menu and Desktop shortcuts\n"
          L"\u2022 Register the uninstaller in Programs and Features";

    if (!quiet && MessageBoxW(NULL, promptMsg, titleSetup, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;

    std::wstring sys32 = GetSystem32Path();
    RunHiddenCommand(L"\"" + sys32 + L"\\taskkill.exe\" /F /IM WheaSentinel.exe");

    std::wstring installDir = GetInstallDir();
    CreateDirectoryW(installDir.c_str(), NULL);

    bool ok = true;
    ok &= ExtractResourceToFile(101, installDir + L"\\WheaSentinel.exe");
    ok &= ExtractResourceToFile(102, installDir + L"\\PawnIOLib.dll");
    ok &= ExtractResourceToFile(103, installDir + L"\\IntelMSR.bin");
    ok &= ExtractResourceToFile(104, installDir + L"\\RyzenSMU.bin");

    // The setup copies itself as the uninstaller (same binary, /uninstall mode).
    std::wstring self = GetSelfPath();
    std::wstring uninstallPath = installDir + L"\\" + UNINSTALL_EXE;
    if (_wcsicmp(self.c_str(), uninstallPath.c_str()) != 0) ok &= (CopyFileW(self.c_str(), uninstallPath.c_str(), FALSE) != 0);

    if (!ok) {
        const wchar_t* errTitle = isPt ? L"Erro de Instala\u00e7\u00e3o" : L"Installation Error";
        const wchar_t* errMsg   = isPt
            ? L"Falha ao extrair os arquivos para C:\\Program Files\\WheaSentinel."
            : L"Failed to extract binaries to C:\\Program Files\\WheaSentinel.";
        if (!quiet) MessageBoxW(NULL, errMsg, errTitle, MB_OK | MB_ICONERROR);
        return 1;
    }

    SaveInitialLanguagePref(isPt);

    if (!IsPawnIoServiceInstalled()) {
        // $env:TEMP must stay outside single quotes so PowerShell expands it.
        RunHiddenCommand(
            L"powershell.exe -NoProfile -ExecutionPolicy Bypass -Command \""
            L"$r = Invoke-RestMethod 'https://api.github.com/repos/namazso/PawnIO.Setup/releases/latest' -Headers @{'User-Agent'='WheaSentinel'}; "
            L"$a = $r.assets | Where-Object { $_.name -like '*setup*.exe' } | Select-Object -First 1; "
            L"$f = Join-Path $env:TEMP 'PawnIO_setup.exe'; Invoke-WebRequest -Uri $a.browser_download_url -OutFile $f; "
            L"Start-Process -FilePath $f -ArgumentList '-install','-silent' -Wait; Remove-Item $f -Force\""
        );
    }

    RunHiddenCommand(
        L"\"" + sys32 + L"\\schtasks.exe\" /Create /F /TN \"" + std::wstring(TASK_NAME) + L"\" "
        L"/TR \"\\\"" + installDir + L"\\WheaSentinel.exe\\\"\" /SC ONLOGON /RL HIGHEST"
    );

    // Shortcuts launch the elevated scheduled task, so opening the panel never triggers a UAC prompt.
    HRESULT hrCom = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    DeleteAllShortcuts();  // also removes the broken pre-v2.0.2 Start Menu link
    ShortcutPaths sp = GetShortcutPaths(isPt);
    CreateDirectoryW(sp.startMenuDir.c_str(), NULL);
    std::wstring exePath  = installDir + L"\\WheaSentinel.exe";
    std::wstring taskArgs = L"/run /tn \"" + std::wstring(TASK_NAME) + L"\"";
    const wchar_t* appDesc = isPt ? L"Monitor de telemetria de hardware e WHEA (M-Labs)"
                                  : L"Hardware telemetry & WHEA monitor (M-Labs)";
    const wchar_t* uniDesc = isPt ? L"Remove o WheaSentinel" : L"Removes WheaSentinel";
    bool lnkOk = true;
    lnkOk &= CreateShortcutLink(sp.appLnk,     sys32 + L"\\schtasks.exe", taskArgs, installDir, exePath, appDesc, SW_SHOWMINNOACTIVE);
    lnkOk &= CreateShortcutLink(sp.desktopLnk, sys32 + L"\\schtasks.exe", taskArgs, installDir, exePath, appDesc, SW_SHOWMINNOACTIVE);
    lnkOk &= CreateShortcutLink(sp.uninstallLnk, uninstallPath, isPt ? L"/uninstall /pt" : L"/uninstall /en",
                                installDir, uninstallPath, uniDesc, SW_SHOWNORMAL);
    if (SUCCEEDED(hrCom)) CoUninitialize();

    RegisterUninstallEntry(installDir);
    RunHiddenCommand(L"\"" + sys32 + L"\\schtasks.exe\" /Run /TN \"" + std::wstring(TASK_NAME) + L"\"");

    if (!quiet) {
        std::wstring doneMsg = isPt
            ? L"Instala\u00e7\u00e3o conclu\u00edda com sucesso!\n\nO WheaSentinel j\u00e1 est\u00e1 em execu\u00e7\u00e3o na bandeja do sistema."
            : L"Installation completed successfully!\n\nWheaSentinel is now running in the system tray.";
        if (!lnkOk) doneMsg += isPt ? L"\n\nAviso: um ou mais atalhos n\u00e3o puderam ser criados."
                                    : L"\n\nWarning: one or more shortcuts could not be created.";
        MessageBoxW(NULL, doneMsg.c_str(), titleSetup, MB_OK | (lnkOk ? MB_ICONINFORMATION : MB_ICONWARNING));
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR pCmdLine, int) {
    LANGID langId = GetUserDefaultUILanguage();
    bool isPt = (PRIMARYLANGID(langId) == LANG_PORTUGUESE);
    bool uninstall = false, quiet = false;
    if (pCmdLine) {
        std::wstring args(pCmdLine);
        for (wchar_t& c : args) c = (wchar_t)towlower(c);
        if (args.find(L"/en") != std::wstring::npos || args.find(L"-en") != std::wstring::npos) isPt = false;
        if (args.find(L"/pt") != std::wstring::npos || args.find(L"-pt") != std::wstring::npos) isPt = true;
        if (args.find(L"/uninstall") != std::wstring::npos || args.find(L"-uninstall") != std::wstring::npos) uninstall = true;
        if (args.find(L"/quiet") != std::wstring::npos || args.find(L"/silent") != std::wstring::npos) quiet = true;
    }
    return uninstall ? RunUninstall(isPt, quiet) : RunInstall(isPt, quiet);
}
