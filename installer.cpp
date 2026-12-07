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

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    int ans = MessageBoxW(
        NULL,
        L"Deseja instalar o WheaSentinel v1.9.0 (Monitor Universal Intel/AMD + PCIe)?\n\n"
        L"O instalador irÃ¡:\n"
        L"â€¢ Verificar/instalar o driver de kernel PawnIO (se ausente)\n"
        L"â€¢ Instalar os binÃ¡rios em C:\\Program Files\\WheaSentinel\n"
        L"â€¢ Configurar inicializaÃ§Ã£o automÃ¡tica elevada no logon do Windows",
        L"WheaSentinel v1.9.0 â€” Setup (M-Labs / MANATA)",
        MB_YESNO | MB_ICONQUESTION
    );
    if (ans != IDYES) return 0;

    // 1. Encerra instÃ¢ncia em execuÃ§Ã£o
    RunHiddenCommand(L"taskkill.exe /F /IM WheaSentinel.exe");

    // 2. Cria diretÃ³rio de destino em Program Files
    std::wstring installDir = L"C:\\Program Files\\WheaSentinel";
    CreateDirectoryW(installDir.c_str(), NULL);

    // 3. Extrai os 4 binÃ¡rios embutidos
    bool ok = true;
    ok &= ExtractResourceToFile(101, installDir + L"\\WheaSentinel.exe");
    ok &= ExtractResourceToFile(102, installDir + L"\\PawnIOLib.dll");
    ok &= ExtractResourceToFile(103, installDir + L"\\IntelMSR.bin");
    ok &= ExtractResourceToFile(104, installDir + L"\\RyzenSMU.bin");

    if (!ok) {
        MessageBoxW(NULL, L"Falha ao extrair os arquivos para C:\\Program Files\\WheaSentinel.", L"Erro de InstalaÃ§Ã£o", MB_OK | MB_ICONERROR);
        return 1;
    }

    // 4. Instala PawnIO automaticamente via PowerShell se o serviÃ§o nÃ£o existir
    if (!IsPawnIoServiceInstalled()) {
        RunHiddenCommand(
            L"powershell.exe -NoProfile -ExecutionPolicy Bypass -Command \""
            L"$r = Invoke-RestMethod 'https://api.github.com/repos/namazso/PawnIO.Setup/releases/latest' -Headers @{'User-Agent'='WheaSentinel'}; "
            L"$a = $r.assets | Where-Object { $_.name -like '*setup*.exe' } | Select-Object -First 1; "
            L"$f = '$env:TEMP\\PawnIO_setup.exe'; Invoke-WebRequest -Uri $a.browser_download_url -OutFile $f; "
            L"Start-Process -FilePath $f -ArgumentList '-install','-silent' -Wait; Remove-Item $f -Force\""
        );
    }

    // 5. Registra tarefa agendada com privilÃ©gios mÃ¡ximos (RunLevel Highest)
    RunHiddenCommand(
        L"schtasks.exe /Create /F /TN \"WheaSentinel_AutoStart\" "
        L"/TR \"\\\"C:\\Program Files\\WheaSentinel\\WheaSentinel.exe\\\"\" "
        L"/SC ONLOGON /RL HIGHEST"
    );

    // 6. Cria atalho no Menu Iniciar e inicia o painel imediatamente
    RunHiddenCommand(
        L"powershell.exe -NoProfile -Command \""
        L"$w = New-Object -ComObject WScript.Shell; "
        L"$s = $w.CreateShortcut('$env:ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\WheaSentinel.lnk'); "
        L"$s.TargetPath = 'schtasks.exe'; $s.Arguments = '/run /tn \\\"WheaSentinel_AutoStart\\\"'; "
        L"$s.IconLocation = 'C:\\Program Files\\WheaSentinel\\WheaSentinel.exe,0'; $s.Save()\""
    );
    RunHiddenCommand(L"schtasks.exe /Run /TN \"WheaSentinel_AutoStart\"");

    MessageBoxW(
        NULL,
        L"InstalaÃ§Ã£o concluÃ­da com sucesso!\n\nO WheaSentinel jÃ¡ estÃ¡ em execuÃ§Ã£o na Ã¡rea de trabalho.",
        L"WheaSentinel v1.9.0 â€” Setup",
        MB_OK | MB_ICONINFORMATION
    );
    return 0;
}






