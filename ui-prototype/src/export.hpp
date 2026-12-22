// export.hpp - Exportação da Auditoria WHEA (CSV) e da decodificação de um evento (TXT).
// Os eventos vêm do log System do Windows; no modo simulado todo arquivo diz DADOS SIMULADOS.
#pragma once
#include <string>
#include <vector>

#include "telemetry.hpp"

namespace ws {

// Grava as linhas na ordem recebida. withDecoding acrescenta as colunas da decodificação de cada evento.
// Retorna o caminho do arquivo criado na pasta de exportação, ou "" em caso de falha.
std::string ExportAuditCsv(const std::vector<const WheaEvent*>& rows, bool withDecoding, const Settings& st, bool simulated);

// Grava a decodificação de um único evento. Mesmo retorno.
std::string ExportEventTxt(const WheaEvent& ev, const Settings& st, bool simulated);

// Relatório HTML: resumo dos sensores (24 h) e os eventos recebidos. Mesmo retorno.
std::string ExportReportHtml(const std::vector<const WheaEvent*>& rows, const std::vector<Sensor>& sensors, bool simulated);

// Pasta de destino das exportações (UTF-8). Vazia = padrão C:\tmp.
void SetExportDir(const std::string& dir);
std::string ExportDir();
// Testa a gravação na pasta. create=false não cria a pasta: pasta ausente retorna false.
bool ExportDirWritable(const std::string& dir, bool create = true);

const char* kindDesc(EventKind k);

}  // namespace ws
