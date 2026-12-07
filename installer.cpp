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
#include <string>
#include <fstream>
#include <cwctype>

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

void RunHiddenCommand(const std::wstring& cmdLine) {
    STARTUPINFOW si = { sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    std::wstring mutableCmd = cmdLine;
    if (CreateProcessW(NULL, &mutableCmd[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

void SaveInitialLanguagePref(bool isPt) {
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\WheaSentinel", 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        const wchar_t* val = isPt ? L"PT" : L"EN";
        RegSetValueExW(hKey, L"Language", 0, REG_SZ, reinterpret_cast<const BYTE*>(val), (DWORD)((wcslen(val) + 1) * sizeof(wchar_t)));
        RegCloseKey(hKey);
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR pCmdLine, int) {
    LANGID langId = GetUserDefaultUILanguage();
    bool isPt = (PRIMARYLANGID(langId) == LANG_PORTUGUESE);
    if (pCmdLine) {
        std::wstring args(pCmdLine);
        for (wchar_t& c : args) c = (wchar_t)towlower(c);
        if (args.find(L"/en") != std::wstring::npos || args.find(L"-en") != std::wstring::npos) isPt = false;
        if (args.find(L"/pt") != std::wstring::npos || args.find(L"-pt") != std::wstring::npos) isPt = true;
    }

    const wchar_t* titleSetup = isPt
        ? L"WheaSentinel v2.0.0 \u2014 Instala\u00e7\u00e3o (M-Labs / MANATA)"
        : L"WheaSentinel v2.0.0 \u2014 Setup (M-Labs / MANATA)";

    const wchar_t* promptMsg = isPt
        ? L"Deseja instalar o WheaSentinel v2.0.0 (Telemetria por N\u00facleo & Compliance)?\n\n"
          L"O instalador ir\u00e1:\n"
          L"\u2022 Verificar/instalar o driver de kernel PawnIO (se ausente)\n"
          L"\u2022 Instalar os bin\u00e1rios em C:\\Program Files\\WheaSentinel\n"
          L"\u2022 Configurar inicializa\u00e7\u00e3o autom\u00e1tica elevada no logon do Windows"
        : L"Do you want to install WheaSentinel v2.0.0 (Per-Core Telemetry & Compliance)?\n\n"
          L"This setup will:\n"
          L"\u2022 Check/install the signed PawnIO kernel driver (if missing)\n"
          L"\u2022 Deploy binaries to C:\\Program Files\\WheaSentinel\n"
          L"\u2022 Register an elevated auto-start task at Windows logon";

    if (MessageBoxW(NULL, promptMsg, titleSetup, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;

    RunHiddenCommand(L"taskkill.exe /F /IM WheaSentinel.exe");

    std::wstring installDir = L"C:\\Program Files\\WheaSentinel";
    CreateDirectoryW(installDir.c_str(), NULL);

    bool ok = true;
    ok &= ExtractResourceToFile(101, installDir + L"\\WheaSentinel.exe");
    ok &= ExtractResourceToFile(102, installDir + L"\\PawnIOLib.dll");
    ok &= ExtractResourceToFile(103, installDir + L"\\IntelMSR.bin");
    ok &= ExtractResourceToFile(104, installDir + L"\\RyzenSMU.bin");

    if (!ok) {
        const wchar_t* errTitle = isPt ? L"Erro de Instala\u00e7\u00e3o" : L"Installation Error";
        const wchar_t* errMsg   = isPt
            ? L"Falha ao extrair os arquivos para C:\\Program Files\\WheaSentinel."
            : L"Failed to extract binaries to C:\\Program Files\\WheaSentinel.";
        MessageBoxW(NULL, errMsg, errTitle, MB_OK | MB_ICONERROR);
        return 1;
    }

    SaveInitialLanguagePref(isPt);

    if (!IsPawnIoServiceInstalled()) {
        RunHiddenCommand(
            L"powershell.exe -NoProfile -ExecutionPolicy Bypass -Command \""
            L"$r = Invoke-RestMethod 'https://api.github.com/repos/namazso/PawnIO.Setup/releases/latest' -Headers @{'User-Agent'='WheaSentinel'}; "
            L"$a = $r.assets | Where-Object { $_.name -like '*setup*.exe' } | Select-Object -First 1; "
            L"$f = '$env:TEMP\\PawnIO_setup.exe'; Invoke-WebRequest -Uri $a.browser_download_url -OutFile $f; "
            L"Start-Process -FilePath $f -ArgumentList '-install','-silent' -Wait; Remove-Item $f -Force\""
        );
    }

    RunHiddenCommand(
        L"schtasks.exe /Create /F /TN \"WheaSentinel_AutoStart\" "
        L"/TR \"\\\"C:\\Program Files\\WheaSentinel\\WheaSentinel.exe\\\"\" "
        L"/SC ONLOGON /RL HIGHEST"
    );

    RunHiddenCommand(
        L"powershell.exe -NoProfile -Command \""
        L"$w = New-Object -ComObject WScript.Shell; "
        L"$s = $w.CreateShortcut('$env:ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\WheaSentinel.lnk'); "
        L"$s.TargetPath = 'schtasks.exe'; $s.Arguments = '/run /tn \\\"WheaSentinel_AutoStart\\\"'; "
        L"$s.IconLocation = 'C:\\Program Files\\WheaSentinel\\WheaSentinel.exe,0'; $s.Save()\""
    );
    RunHiddenCommand(L"schtasks.exe /Run /TN \"WheaSentinel_AutoStart\"");

    const wchar_t* doneMsg = isPt
        ? L"Instala\u00e7\u00e3o conclu\u00edda com sucesso!\n\nO WheaSentinel j\u00e1 est\u00e1 em execu\u00e7\u00e3o na bandeja do sistema."
        : L"Installation completed successfully!\n\nWheaSentinel is now running in the system tray.";
    MessageBoxW(NULL, doneMsg, titleSetup, MB_OK | MB_ICONINFORMATION);
    return 0;
}
