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
// Install:   WheaSentinel_Setup_v2.4.0.exe [/pt | /en | /es | /fr | /de | /zh | /ja | /ru]
// Uninstall: "C:\Program Files\WheaSentinel\uninstall.exe" /uninstall [/pt | /en | /es | /fr | /de | /zh | /ja | /ru]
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

// ----------------------------------------------------------------------------
// Installer language packs (ADR-015). Order and codes match AppLang in
// WheaSentinel.cpp so the "Language" registry value written here is read as-is.
// ----------------------------------------------------------------------------
struct InstText {
    const wchar_t* unTitle;
    const wchar_t* unAsk;
    const wchar_t* unDone;
    const wchar_t* setupTitle;
    const wchar_t* prompt;
    const wchar_t* errTitle;
    const wchar_t* errMsg;
    const wchar_t* appDesc;
    const wchar_t* uniDesc;
    const wchar_t* doneOk;
    const wchar_t* lnkWarn;
};

struct InstLang { const wchar_t* code; const wchar_t* flag; const wchar_t* uninstallLnk; InstText t; };

const InstLang INST_LANGS[] = {
    { L"PT", L"/pt", L"\\Desinstalar WheaSentinel.lnk", {
        L"WheaSentinel \u2014 Desinstala\u00e7\u00e3o",
        L"Deseja remover o WheaSentinel deste computador?\n"
        L"\n"
        L"Ser\u00e3o removidos: programa, tarefa de inicializa\u00e7\u00e3o autom\u00e1tica, atalhos e registro em Programas e Recursos.\n"
        L"O driver PawnIO e os relat\u00f3rios/logs em C:\\tmp ser\u00e3o mantidos.",
        L"O WheaSentinel foi removido.",
        L"WheaSentinel v2.4.0 \u2014 Instala\u00e7\u00e3o (M-Labs / MANATA)",
        L"Deseja instalar o WheaSentinel v2.4.0 (Telemetria por N\u00facleo & Compliance)?\n"
        L"\n"
        L"O instalador ir\u00e1:\n"
        L"\u2022 Verificar/instalar o driver de kernel PawnIO (se ausente)\n"
        L"\u2022 Instalar os bin\u00e1rios em C:\\Program Files\\WheaSentinel\n"
        L"\u2022 Configurar inicializa\u00e7\u00e3o autom\u00e1tica elevada no logon do Windows\n"
        L"\u2022 Criar atalhos no Menu Iniciar e na \u00c1rea de Trabalho\n"
        L"\u2022 Registrar o desinstalador em Programas e Recursos",
        L"Erro de Instala\u00e7\u00e3o",
        L"Falha ao extrair os arquivos para C:\\Program Files\\WheaSentinel.",
        L"Monitor de telemetria de hardware e WHEA (M-Labs)",
        L"Remove o WheaSentinel",
        L"Instala\u00e7\u00e3o conclu\u00edda com sucesso!\n"
        L"\n"
        L"O WheaSentinel j\u00e1 est\u00e1 em execu\u00e7\u00e3o na bandeja do sistema.",
        L"Aviso: um ou mais atalhos n\u00e3o puderam ser criados."
    } },
    { L"EN", L"/en", L"\\Uninstall WheaSentinel.lnk", {
        L"WheaSentinel \u2014 Uninstall",
        L"Do you want to remove WheaSentinel from this computer?\n"
        L"\n"
        L"This removes the program, the auto-start task, shortcuts, and the Programs and Features entry.\n"
        L"The PawnIO driver and the reports/logs in C:\\tmp are kept.",
        L"WheaSentinel has been removed.",
        L"WheaSentinel v2.4.0 \u2014 Setup (M-Labs / MANATA)",
        L"Do you want to install WheaSentinel v2.4.0 (Per-Core Telemetry & Compliance)?\n"
        L"\n"
        L"This setup will:\n"
        L"\u2022 Check/install the signed PawnIO kernel driver (if missing)\n"
        L"\u2022 Deploy binaries to C:\\Program Files\\WheaSentinel\n"
        L"\u2022 Register an elevated auto-start task at Windows logon\n"
        L"\u2022 Create Start Menu and Desktop shortcuts\n"
        L"\u2022 Register the uninstaller in Programs and Features",
        L"Installation Error",
        L"Failed to extract binaries to C:\\Program Files\\WheaSentinel.",
        L"Hardware telemetry & WHEA monitor (M-Labs)",
        L"Removes WheaSentinel",
        L"Installation completed successfully!\n"
        L"\n"
        L"WheaSentinel is now running in the system tray.",
        L"Warning: one or more shortcuts could not be created."
    } },
    { L"ES", L"/es", L"\\Uninstall WheaSentinel.lnk", {
        L"WheaSentinel \u2014 Desinstalaci\u00f3n",
        L"\u00bfDesea quitar WheaSentinel de este equipo?\n"
        L"\n"
        L"Se eliminar\u00e1n el programa, la tarea de inicio autom\u00e1tico, los accesos directos y la entrada en Programas y caracter\u00edsticas.\n"
        L"El controlador PawnIO y los informes/registros en C:\\tmp se conservan.",
        L"WheaSentinel se ha eliminado.",
        L"WheaSentinel v2.4.0 \u2014 Instalaci\u00f3n (M-Labs / MANATA)",
        L"\u00bfDesea instalar WheaSentinel v2.4.0 (Telemetr\u00eda por n\u00facleo y cumplimiento)?\n"
        L"\n"
        L"El instalador:\n"
        L"\u2022 Comprobar\u00e1/instalar\u00e1 el controlador de kernel PawnIO (si falta)\n"
        L"\u2022 Copiar\u00e1 los binarios en C:\\Program Files\\WheaSentinel\n"
        L"\u2022 Registrar\u00e1 una tarea elevada de inicio autom\u00e1tico al iniciar sesi\u00f3n en Windows\n"
        L"\u2022 Crear\u00e1 accesos directos en el men\u00fa Inicio y el escritorio\n"
        L"\u2022 Registrar\u00e1 el desinstalador en Programas y caracter\u00edsticas",
        L"Error de instalaci\u00f3n",
        L"No se pudieron extraer los archivos en C:\\Program Files\\WheaSentinel.",
        L"Monitor de telemetr\u00eda de hardware y WHEA (M-Labs)",
        L"Elimina WheaSentinel",
        L"\u00a1Instalaci\u00f3n completada correctamente!\n"
        L"\n"
        L"WheaSentinel ya se est\u00e1 ejecutando en la bandeja del sistema.",
        L"Aviso: no se pudieron crear uno o m\u00e1s accesos directos."
    } },
    { L"FR", L"/fr", L"\\Uninstall WheaSentinel.lnk", {
        L"WheaSentinel \u2014 D\u00e9sinstallation",
        L"Voulez-vous supprimer WheaSentinel de cet ordinateur ?\n"
        L"\n"
        L"Seront supprim\u00e9s : le programme, la t\u00e2che de d\u00e9marrage automatique, les raccourcis et l'entr\u00e9e dans Programmes et fonctionnalit\u00e9s.\n"
        L"Le pilote PawnIO et les rapports/journaux dans C:\\tmp sont conserv\u00e9s.",
        L"WheaSentinel a \u00e9t\u00e9 supprim\u00e9.",
        L"WheaSentinel v2.4.0 \u2014 Installation (M-Labs / MANATA)",
        L"Voulez-vous installer WheaSentinel v2.4.0 (T\u00e9l\u00e9m\u00e9trie par c\u0153ur et conformit\u00e9) ?\n"
        L"\n"
        L"L'installateur va :\n"
        L"\u2022 V\u00e9rifier/installer le pilote noyau PawnIO (s'il est absent)\n"
        L"\u2022 Copier les binaires dans C:\\Program Files\\WheaSentinel\n"
        L"\u2022 Enregistrer une t\u00e2che \u00e9lev\u00e9e de d\u00e9marrage automatique \u00e0 l'ouverture de session Windows\n"
        L"\u2022 Cr\u00e9er des raccourcis dans le menu D\u00e9marrer et sur le Bureau\n"
        L"\u2022 Enregistrer le d\u00e9sinstallateur dans Programmes et fonctionnalit\u00e9s",
        L"Erreur d'installation",
        L"\u00c9chec de l'extraction des fichiers vers C:\\Program Files\\WheaSentinel.",
        L"Moniteur de t\u00e9l\u00e9m\u00e9trie mat\u00e9rielle et WHEA (M-Labs)",
        L"Supprime WheaSentinel",
        L"Installation termin\u00e9e avec succ\u00e8s !\n"
        L"\n"
        L"WheaSentinel s'ex\u00e9cute maintenant dans la zone de notification.",
        L"Avertissement : un ou plusieurs raccourcis n'ont pas pu \u00eatre cr\u00e9\u00e9s."
    } },
    { L"DE", L"/de", L"\\Uninstall WheaSentinel.lnk", {
        L"WheaSentinel \u2014 Deinstallation",
        L"M\u00f6chten Sie WheaSentinel von diesem Computer entfernen?\n"
        L"\n"
        L"Entfernt werden: das Programm, die Autostart-Aufgabe, die Verkn\u00fcpfungen und der Eintrag unter Programme und Features.\n"
        L"Der PawnIO-Treiber sowie die Berichte/Protokolle in C:\\tmp bleiben erhalten.",
        L"WheaSentinel wurde entfernt.",
        L"WheaSentinel v2.4.0 \u2014 Setup (M-Labs / MANATA)",
        L"M\u00f6chten Sie WheaSentinel v2.4.0 (Telemetrie pro Kern & Compliance) installieren?\n"
        L"\n"
        L"Das Setup wird:\n"
        L"\u2022 Den PawnIO-Kerneltreiber pr\u00fcfen/installieren (falls nicht vorhanden)\n"
        L"\u2022 Die Programmdateien nach C:\\Program Files\\WheaSentinel kopieren\n"
        L"\u2022 Eine erh\u00f6hte Autostart-Aufgabe bei der Windows-Anmeldung registrieren\n"
        L"\u2022 Verkn\u00fcpfungen im Startmen\u00fc und auf dem Desktop erstellen\n"
        L"\u2022 Das Deinstallationsprogramm unter Programme und Features eintragen",
        L"Installationsfehler",
        L"Die Dateien konnten nicht nach C:\\Program Files\\WheaSentinel extrahiert werden.",
        L"Hardware-Telemetrie- und WHEA-Monitor (M-Labs)",
        L"Entfernt WheaSentinel",
        L"Installation erfolgreich abgeschlossen!\n"
        L"\n"
        L"WheaSentinel l\u00e4uft jetzt im Infobereich der Taskleiste.",
        L"Warnung: Eine oder mehrere Verkn\u00fcpfungen konnten nicht erstellt werden."
    } },
    { L"ZH", L"/zh", L"\\Uninstall WheaSentinel.lnk", {
        L"WheaSentinel \u2014 \u5378\u8f7d",
        L"\u662f\u5426\u4ece\u6b64\u8ba1\u7b97\u673a\u4e2d\u5220\u9664 WheaSentinel\uff1f\n"
        L"\n"
        L"\u5c06\u5220\u9664\uff1a\u7a0b\u5e8f\u3001\u5f00\u673a\u81ea\u542f\u52a8\u4efb\u52a1\u3001\u5feb\u6377\u65b9\u5f0f\u4ee5\u53ca\u201c\u7a0b\u5e8f\u548c\u529f\u80fd\u201d\u4e2d\u7684\u6761\u76ee\u3002\n"
        L"PawnIO \u9a71\u52a8\u7a0b\u5e8f\u4ee5\u53ca C:\\tmp \u4e2d\u7684\u62a5\u544a/\u65e5\u5fd7\u5c06\u88ab\u4fdd\u7559\u3002",
        L"WheaSentinel \u5df2\u88ab\u5220\u9664\u3002",
        L"WheaSentinel v2.4.0 \u2014 \u5b89\u88c5\u7a0b\u5e8f (M-Labs / MANATA)",
        L"\u662f\u5426\u5b89\u88c5 WheaSentinel v2.4.0\uff08\u6309\u6838\u5fc3\u9065\u6d4b\u4e0e\u5408\u89c4\uff09\uff1f\n"
        L"\n"
        L"\u5b89\u88c5\u7a0b\u5e8f\u5c06\uff1a\n"
        L"\u2022 \u68c0\u67e5/\u5b89\u88c5 PawnIO \u5185\u6838\u9a71\u52a8\u7a0b\u5e8f\uff08\u5982\u7f3a\u5931\uff09\n"
        L"\u2022 \u5c06\u7a0b\u5e8f\u6587\u4ef6\u90e8\u7f72\u5230 C:\\Program Files\\WheaSentinel\n"
        L"\u2022 \u6ce8\u518c Windows \u767b\u5f55\u65f6\u4ee5\u63d0\u5347\u6743\u9650\u8fd0\u884c\u7684\u81ea\u542f\u52a8\u4efb\u52a1\n"
        L"\u2022 \u521b\u5efa\u5f00\u59cb\u83dc\u5355\u548c\u684c\u9762\u5feb\u6377\u65b9\u5f0f\n"
        L"\u2022 \u5728\u201c\u7a0b\u5e8f\u548c\u529f\u80fd\u201d\u4e2d\u6ce8\u518c\u5378\u8f7d\u7a0b\u5e8f",
        L"\u5b89\u88c5\u9519\u8bef",
        L"\u65e0\u6cd5\u5c06\u6587\u4ef6\u89e3\u538b\u5230 C:\\Program Files\\WheaSentinel\u3002",
        L"\u786c\u4ef6\u9065\u6d4b\u4e0e WHEA \u76d1\u89c6\u5668 (M-Labs)",
        L"\u5220\u9664 WheaSentinel",
        L"\u5b89\u88c5\u6210\u529f\u5b8c\u6210\uff01\n"
        L"\n"
        L"WheaSentinel \u73b0\u5df2\u5728\u7cfb\u7edf\u6258\u76d8\u4e2d\u8fd0\u884c\u3002",
        L"\u8b66\u544a\uff1a\u4e00\u4e2a\u6216\u591a\u4e2a\u5feb\u6377\u65b9\u5f0f\u65e0\u6cd5\u521b\u5efa\u3002"
    } },
    { L"JA", L"/ja", L"\\Uninstall WheaSentinel.lnk", {
        L"WheaSentinel \u2014 \u30a2\u30f3\u30a4\u30f3\u30b9\u30c8\u30fc\u30eb",
        L"\u3053\u306e\u30b3\u30f3\u30d4\u30e5\u30fc\u30bf\u30fc\u304b\u3089 WheaSentinel \u3092\u524a\u9664\u3057\u307e\u3059\u304b\uff1f\n"
        L"\n"
        L"\u524a\u9664\u5bfe\u8c61: \u30d7\u30ed\u30b0\u30e9\u30e0\u3001\u81ea\u52d5\u8d77\u52d5\u30bf\u30b9\u30af\u3001\u30b7\u30e7\u30fc\u30c8\u30ab\u30c3\u30c8\u3001\u30d7\u30ed\u30b0\u30e9\u30e0\u3068\u6a5f\u80fd\u306e\u30a8\u30f3\u30c8\u30ea\u3002\n"
        L"PawnIO \u30c9\u30e9\u30a4\u30d0\u30fc\u3068 C:\\tmp \u306e\u30ec\u30dd\u30fc\u30c8/\u30ed\u30b0\u306f\u6b8b\u308a\u307e\u3059\u3002",
        L"WheaSentinel \u3092\u524a\u9664\u3057\u307e\u3057\u305f\u3002",
        L"WheaSentinel v2.4.0 \u2014 \u30bb\u30c3\u30c8\u30a2\u30c3\u30d7 (M-Labs / MANATA)",
        L"WheaSentinel v2.4.0 (\u30b3\u30a2\u5225\u30c6\u30ec\u30e1\u30c8\u30ea\u3068\u30b3\u30f3\u30d7\u30e9\u30a4\u30a2\u30f3\u30b9) \u3092\u30a4\u30f3\u30b9\u30c8\u30fc\u30eb\u3057\u307e\u3059\u304b\uff1f\n"
        L"\n"
        L"\u30bb\u30c3\u30c8\u30a2\u30c3\u30d7\u3067\u306f\u6b21\u3092\u884c\u3044\u307e\u3059:\n"
        L"\u2022 PawnIO \u30ab\u30fc\u30cd\u30eb\u30c9\u30e9\u30a4\u30d0\u30fc\u306e\u78ba\u8a8d/\u30a4\u30f3\u30b9\u30c8\u30fc\u30eb (\u672a\u5c0e\u5165\u306e\u5834\u5408)\n"
        L"\u2022 \u30d0\u30a4\u30ca\u30ea\u3092 C:\\Program Files\\WheaSentinel \u306b\u914d\u7f6e\n"
        L"\u2022 Windows \u30ed\u30b0\u30aa\u30f3\u6642\u306b\u6607\u683c\u3057\u3066\u8d77\u52d5\u3059\u308b\u81ea\u52d5\u8d77\u52d5\u30bf\u30b9\u30af\u3092\u767b\u9332\n"
        L"\u2022 \u30b9\u30bf\u30fc\u30c8\u30e1\u30cb\u30e5\u30fc\u3068\u30c7\u30b9\u30af\u30c8\u30c3\u30d7\u306b\u30b7\u30e7\u30fc\u30c8\u30ab\u30c3\u30c8\u3092\u4f5c\u6210\n"
        L"\u2022 \u30d7\u30ed\u30b0\u30e9\u30e0\u3068\u6a5f\u80fd\u306b\u30a2\u30f3\u30a4\u30f3\u30b9\u30c8\u30fc\u30e9\u30fc\u3092\u767b\u9332",
        L"\u30a4\u30f3\u30b9\u30c8\u30fc\u30eb\u30a8\u30e9\u30fc",
        L"\u30d5\u30a1\u30a4\u30eb\u3092 C:\\Program Files\\WheaSentinel \u306b\u5c55\u958b\u3067\u304d\u307e\u305b\u3093\u3067\u3057\u305f\u3002",
        L"\u30cf\u30fc\u30c9\u30a6\u30a7\u30a2\u30c6\u30ec\u30e1\u30c8\u30ea & WHEA \u30e2\u30cb\u30bf\u30fc (M-Labs)",
        L"WheaSentinel \u3092\u524a\u9664\u3057\u307e\u3059",
        L"\u30a4\u30f3\u30b9\u30c8\u30fc\u30eb\u304c\u6b63\u5e38\u306b\u5b8c\u4e86\u3057\u307e\u3057\u305f\u3002\n"
        L"\n"
        L"WheaSentinel \u306f\u30b7\u30b9\u30c6\u30e0\u30c8\u30ec\u30a4\u3067\u5b9f\u884c\u4e2d\u3067\u3059\u3002",
        L"\u8b66\u544a: 1 \u3064\u4ee5\u4e0a\u306e\u30b7\u30e7\u30fc\u30c8\u30ab\u30c3\u30c8\u3092\u4f5c\u6210\u3067\u304d\u307e\u305b\u3093\u3067\u3057\u305f\u3002"
    } },
    { L"RU", L"/ru", L"\\Uninstall WheaSentinel.lnk", {
        L"WheaSentinel \u2014 \u0423\u0434\u0430\u043b\u0435\u043d\u0438\u0435",
        L"\u0423\u0434\u0430\u043b\u0438\u0442\u044c WheaSentinel \u0441 \u044d\u0442\u043e\u0433\u043e \u043a\u043e\u043c\u043f\u044c\u044e\u0442\u0435\u0440\u0430?\n"
        L"\n"
        L"\u0411\u0443\u0434\u0443\u0442 \u0443\u0434\u0430\u043b\u0435\u043d\u044b: \u043f\u0440\u043e\u0433\u0440\u0430\u043c\u043c\u0430, \u0437\u0430\u0434\u0430\u0447\u0430 \u0430\u0432\u0442\u043e\u0437\u0430\u043f\u0443\u0441\u043a\u0430, \u044f\u0440\u043b\u044b\u043a\u0438 \u0438 \u0437\u0430\u043f\u0438\u0441\u044c \u0432 \u0440\u0430\u0437\u0434\u0435\u043b\u0435 \u00ab\u041f\u0440\u043e\u0433\u0440\u0430\u043c\u043c\u044b \u0438 \u043a\u043e\u043c\u043f\u043e\u043d\u0435\u043d\u0442\u044b\u00bb.\n"
        L"\u0414\u0440\u0430\u0439\u0432\u0435\u0440 PawnIO \u0438 \u043e\u0442\u0447\u0451\u0442\u044b/\u0436\u0443\u0440\u043d\u0430\u043b\u044b \u0432 C:\\tmp \u0441\u043e\u0445\u0440\u0430\u043d\u044f\u0442\u0441\u044f.",
        L"WheaSentinel \u0443\u0434\u0430\u043b\u0451\u043d.",
        L"WheaSentinel v2.4.0 \u2014 \u0423\u0441\u0442\u0430\u043d\u043e\u0432\u043a\u0430 (M-Labs / MANATA)",
        L"\u0423\u0441\u0442\u0430\u043d\u043e\u0432\u0438\u0442\u044c WheaSentinel v2.4.0 (\u0442\u0435\u043b\u0435\u043c\u0435\u0442\u0440\u0438\u044f \u043f\u043e \u044f\u0434\u0440\u0430\u043c \u0438 \u0441\u043e\u043e\u0442\u0432\u0435\u0442\u0441\u0442\u0432\u0438\u0435)?\n"
        L"\n"
        L"\u041f\u0440\u043e\u0433\u0440\u0430\u043c\u043c\u0430 \u0443\u0441\u0442\u0430\u043d\u043e\u0432\u043a\u0438:\n"
        L"\u2022 \u041f\u0440\u043e\u0432\u0435\u0440\u0438\u0442/\u0443\u0441\u0442\u0430\u043d\u043e\u0432\u0438\u0442 \u0434\u0440\u0430\u0439\u0432\u0435\u0440 \u044f\u0434\u0440\u0430 PawnIO (\u0435\u0441\u043b\u0438 \u043e\u0442\u0441\u0443\u0442\u0441\u0442\u0432\u0443\u0435\u0442)\n"
        L"\u2022 \u0421\u043a\u043e\u043f\u0438\u0440\u0443\u0435\u0442 \u0444\u0430\u0439\u043b\u044b \u0432 C:\\Program Files\\WheaSentinel\n"
        L"\u2022 \u0417\u0430\u0440\u0435\u0433\u0438\u0441\u0442\u0440\u0438\u0440\u0443\u0435\u0442 \u0437\u0430\u0434\u0430\u0447\u0443 \u0430\u0432\u0442\u043e\u0437\u0430\u043f\u0443\u0441\u043a\u0430 \u0441 \u043f\u043e\u0432\u044b\u0448\u0435\u043d\u043d\u044b\u043c\u0438 \u043f\u0440\u0430\u0432\u0430\u043c\u0438 \u043f\u0440\u0438 \u0432\u0445\u043e\u0434\u0435 \u0432 Windows\n"
        L"\u2022 \u0421\u043e\u0437\u0434\u0430\u0441\u0442 \u044f\u0440\u043b\u044b\u043a\u0438 \u0432 \u043c\u0435\u043d\u044e \u00ab\u041f\u0443\u0441\u043a\u00bb \u0438 \u043d\u0430 \u0440\u0430\u0431\u043e\u0447\u0435\u043c \u0441\u0442\u043e\u043b\u0435\n"
        L"\u2022 \u0417\u0430\u0440\u0435\u0433\u0438\u0441\u0442\u0440\u0438\u0440\u0443\u0435\u0442 \u043f\u0440\u043e\u0433\u0440\u0430\u043c\u043c\u0443 \u0443\u0434\u0430\u043b\u0435\u043d\u0438\u044f \u0432 \u0440\u0430\u0437\u0434\u0435\u043b\u0435 \u00ab\u041f\u0440\u043e\u0433\u0440\u0430\u043c\u043c\u044b \u0438 \u043a\u043e\u043c\u043f\u043e\u043d\u0435\u043d\u0442\u044b\u00bb",
        L"\u041e\u0448\u0438\u0431\u043a\u0430 \u0443\u0441\u0442\u0430\u043d\u043e\u0432\u043a\u0438",
        L"\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u0438\u0437\u0432\u043b\u0435\u0447\u044c \u0444\u0430\u0439\u043b\u044b \u0432 C:\\Program Files\\WheaSentinel.",
        L"\u041c\u043e\u043d\u0438\u0442\u043e\u0440 \u0430\u043f\u043f\u0430\u0440\u0430\u0442\u043d\u043e\u0439 \u0442\u0435\u043b\u0435\u043c\u0435\u0442\u0440\u0438\u0438 \u0438 WHEA (M-Labs)",
        L"\u0423\u0434\u0430\u043b\u044f\u0435\u0442 WheaSentinel",
        L"\u0423\u0441\u0442\u0430\u043d\u043e\u0432\u043a\u0430 \u0443\u0441\u043f\u0435\u0448\u043d\u043e \u0437\u0430\u0432\u0435\u0440\u0448\u0435\u043d\u0430!\n"
        L"\n"
        L"WheaSentinel \u0442\u0435\u043f\u0435\u0440\u044c \u0440\u0430\u0431\u043e\u0442\u0430\u0435\u0442 \u0432 \u043e\u0431\u043b\u0430\u0441\u0442\u0438 \u0443\u0432\u0435\u0434\u043e\u043c\u043b\u0435\u043d\u0438\u0439.",
        L"\u041f\u0440\u0435\u0434\u0443\u043f\u0440\u0435\u0436\u0434\u0435\u043d\u0438\u0435: \u043d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u0441\u043e\u0437\u0434\u0430\u0442\u044c \u043e\u0434\u0438\u043d \u0438\u043b\u0438 \u043d\u0435\u0441\u043a\u043e\u043b\u044c\u043a\u043e \u044f\u0440\u043b\u044b\u043a\u043e\u0432."
    } },
};
const int INST_LANG_COUNT = (int)(sizeof(INST_LANGS) / sizeof(INST_LANGS[0]));

void SaveInitialLanguagePref(int lang) {
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\WheaSentinel", 0, NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        const wchar_t* val = INST_LANGS[lang].code;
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

ShortcutPaths GetShortcutPaths(int lang) {
    ShortcutPaths p;
    std::wstring programs = GetKnownFolder(FOLDERID_CommonPrograms, L"C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs");
    std::wstring desktop  = GetKnownFolder(FOLDERID_PublicDesktop,  L"C:\\Users\\Public\\Desktop");
    p.startMenuDir = programs + L"\\WheaSentinel";
    p.appLnk       = p.startMenuDir + L"\\WheaSentinel.lnk";
    p.uninstallLnk = p.startMenuDir + INST_LANGS[lang].uninstallLnk;
    p.desktopLnk   = desktop + L"\\WheaSentinel.lnk";
    p.legacyLnk    = programs + L"\\WheaSentinel.lnk";
    return p;
}

void DeleteAllShortcuts() {
    // Remove every language variant so an install in one language can be removed by an uninstall in another.
    for (int i = 0; i < INST_LANG_COUNT; ++i) DeleteFileW(GetShortcutPaths(i).uninstallLnk.c_str());
    ShortcutPaths base = GetShortcutPaths(1);
    DeleteFileW(base.appLnk.c_str());
    DeleteFileW(base.desktopLnk.c_str());
    DeleteFileW(base.legacyLnk.c_str());
    RemoveDirectoryW(base.startMenuDir.c_str());
}

std::wstring GetInstallDir() {
    return GetKnownFolder(FOLDERID_ProgramFiles, L"C:\\Program Files") + L"\\WheaSentinel";
}

// ----------------------------------------------------------------------------
// Uninstall mode
// ----------------------------------------------------------------------------
int RunUninstall(int lang, bool quiet) {
    const InstText& T = INST_LANGS[lang].t;
    const wchar_t* title = T.unTitle;
    if (!quiet) {
        if (MessageBoxW(NULL, T.unAsk, title, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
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
        const wchar_t* done = T.unDone;
        MessageBoxW(NULL, done, title, MB_OK | MB_ICONINFORMATION);
    }
    return 0;
}

// ----------------------------------------------------------------------------
// Install mode
// ----------------------------------------------------------------------------
int RunInstall(int lang, bool quiet) {
    const InstText& T = INST_LANGS[lang].t;
    const wchar_t* titleSetup = T.setupTitle;
    const wchar_t* promptMsg  = T.prompt;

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
        const wchar_t* errTitle = T.errTitle;
        const wchar_t* errMsg   = T.errMsg;
        if (!quiet) MessageBoxW(NULL, errMsg, errTitle, MB_OK | MB_ICONERROR);
        return 1;
    }

    SaveInitialLanguagePref(lang);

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
    ShortcutPaths sp = GetShortcutPaths(lang);
    CreateDirectoryW(sp.startMenuDir.c_str(), NULL);
    std::wstring exePath  = installDir + L"\\WheaSentinel.exe";
    std::wstring taskArgs = L"/run /tn \"" + std::wstring(TASK_NAME) + L"\"";
    const wchar_t* appDesc = T.appDesc;
    const wchar_t* uniDesc = T.uniDesc;
    bool lnkOk = true;
    lnkOk &= CreateShortcutLink(sp.appLnk,     sys32 + L"\\schtasks.exe", taskArgs, installDir, exePath, appDesc, SW_SHOWMINNOACTIVE);
    lnkOk &= CreateShortcutLink(sp.desktopLnk, sys32 + L"\\schtasks.exe", taskArgs, installDir, exePath, appDesc, SW_SHOWMINNOACTIVE);
    lnkOk &= CreateShortcutLink(sp.uninstallLnk, uninstallPath, (std::wstring(L"/uninstall ") + INST_LANGS[lang].flag).c_str(),
                                installDir, uninstallPath, uniDesc, SW_SHOWNORMAL);
    if (SUCCEEDED(hrCom)) CoUninitialize();

    RegisterUninstallEntry(installDir);
    RunHiddenCommand(L"\"" + sys32 + L"\\schtasks.exe\" /Run /TN \"" + std::wstring(TASK_NAME) + L"\"");

    if (!quiet) {
        std::wstring doneMsg = T.doneOk;
        if (!lnkOk) doneMsg += std::wstring(L"\n\n") + T.lnkWarn;
        MessageBoxW(NULL, doneMsg.c_str(), titleSetup, MB_OK | (lnkOk ? MB_ICONINFORMATION : MB_ICONWARNING));
    }
    return 0;
}

int DetectInstallerLang() {
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
        case LANG_PORTUGUESE: return 0;
        case LANG_SPANISH:    return 2;
        case LANG_FRENCH:     return 3;
        case LANG_GERMAN:     return 4;
        case LANG_CHINESE:    return 5;
        case LANG_JAPANESE:   return 6;
        case LANG_RUSSIAN:    return 7;
        default:              return 1;   // English
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR pCmdLine, int) {
    int lang = DetectInstallerLang();
    bool uninstall = false, quiet = false;
    if (pCmdLine) {
        std::wstring args(pCmdLine);
        for (wchar_t& c : args) c = (wchar_t)towlower(c);
        for (int i = 0; i < INST_LANG_COUNT; ++i) {
            std::wstring slash = INST_LANGS[i].flag;                 // "/xx"
            std::wstring dash  = L"-" + slash.substr(1);             // "-xx"
            if (args.find(slash) != std::wstring::npos || args.find(dash) != std::wstring::npos) lang = i;
        }
        if (args.find(L"/uninstall") != std::wstring::npos || args.find(L"-uninstall") != std::wstring::npos) uninstall = true;
        if (args.find(L"/quiet") != std::wstring::npos || args.find(L"/silent") != std::wstring::npos) quiet = true;
    }
    return uninstall ? RunUninstall(lang, quiet) : RunInstall(lang, quiet);
}
