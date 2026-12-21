// ui_main.hpp - Renderização principal da UI (Dear ImGui + ImPlot) e tema.
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "telemetry_mock.hpp"

struct ImFont;

namespace ws {

// Carrega Segoe UI / Consolas do Windows (mais Microsoft YaHei UI / Yu Gothic UI para ZH / JA) e aplica o tema
// escuro (chamar após CreateContext e depois de definir ws::g_lang). Cada idioma tem o seu próprio conjunto de
// fontes com só os glifos usados pelas suas strings; a troca em tempo de execução só muda ponteiros.
void SetupThemeAndFonts();

class UiMain {
 public:
  explicit UiMain(TelemetryMock& data) : data_(data) {}

  // Callbacks fornecidos por main.cpp
  std::function<void()> onToggleOsd;
  std::function<void()> onLanguageChanged;
  bool osdActive = false;

  // Desenha um frame completo da interface.
  void render(float dt);

 private:
  void languagePicker(float width);  // combo com os 8 idiomas (troca fontes e notifica main.cpp)
  void drawHeader();
  void drawHeaderCompact();
  // Painel de status (protótipo, dados mock): faixa global, KPIs, matriz por núcleo, Event Log
  void drawStatusBanner(bool compact);
  void drawKpiRow(bool compact);
  void drawCoreMatrix(bool compact);
  void drawEventCards();
  void drawLayoutWide();
  void drawLayoutCompact();
  void drawTelemetry(float w, float h);
  void drawSensorSections(bool compact);
  void drawSensorTable(Group g, bool compact);
  void drawEvents(float w, float h);
  void drawEventDetails(float h);
  void drawFooter(bool compact);
  void drawModals(float dt);
  void drawExportModal(float dt);
  void drawSettingsModal();
  void drawSensorDetailModal();
  // Exportação da auditoria WHEA (tabela filtrada/ordenada) e do evento selecionado
  void exportTable(bool html);
  void exportEvent(const WheaEvent& e);
  void setToast(const std::string& path, bool ok);
  bool matches(const std::string& haystackA, const std::string& haystackB = {}) const;

  TelemetryMock& data_;
  char filter_[96] = "";
  uint64_t selectedEvent_ = 0;
  int detailSensor_ = -1;
  int healthOverride_ = -1;  // -1 = automático; 0..2 = força Saudável/Atenção/Crítico (apenas demonstração)
  bool openDetail_ = false, openExport_ = false, openSettings_ = false;
  // Estado da simulação de exportação
  bool exportRunning_ = false, exportDone_ = false;
  float exportProgress_ = 0;
  bool expHtml_ = true, expZip_ = true, expCsv_ = true;
  std::string exportStamp_, exportSeal_;
  std::vector<int> visibleRows_;  // linhas da tabela WHEA (filtradas e ordenadas), índices em data_.events
  std::string toast_;
  double toastUntil_ = 0;
  bool toastOk_ = true;
};

}  // namespace ws
