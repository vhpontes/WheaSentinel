// ui_main.hpp - Renderização principal da UI (Dear ImGui + ImPlot) e tema.
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "telemetry.hpp"

struct ImFont;

namespace ws {

// Carrega Segoe UI / Consolas do Windows e aplica o tema escuro (chamar após CreateContext).
void SetupThemeAndFonts();

class UiMain {
 public:
  explicit UiMain(Telemetry& data) : data_(data) {}

  // Callbacks fornecidos por main.cpp
  std::function<void()> onToggleOsd;
  std::function<void()> onLanguageChanged;
  bool osdActive = false;

  // Desenha um frame completo da interface.
  void render(float dt);

 private:
  void drawHeader();
  void drawKpis();
  void drawTelemetry(float w, float h);
  void drawSensorTable(Group g);
  void drawEvents(float w, float h);
  void drawEventDetails(float h);
  void drawFooter();
  void drawModals(float dt);
  void drawExportModal(float dt);
  void drawSettingsModal();
  void drawSensorDetailModal();
  bool matches(const std::string& haystackA, const std::string& haystackB = {}) const;

  Telemetry& data_;
  char filter_[96] = "";
  uint64_t selectedEvent_ = 0;
  int detailSensor_ = -1;
  std::string auditMsg_, eventMsg_;  // resultado da última exportação
  uint64_t eventMsgUid_ = 0;
  bool openDetail_ = false, openExport_ = false, openSettings_ = false;
  // Estado da simulação de exportação
  bool exportRunning_ = false, exportDone_ = false;
  float exportProgress_ = 0;
  bool expHtml_ = true, expZip_ = true, expCsv_ = true;
  std::string exportStamp_, exportSeal_;
};

}  // namespace ws
