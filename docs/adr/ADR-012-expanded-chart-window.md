# ADR-012: Expanded Chart Window with Hover Read-Out, Zoom and Previous Days

- **Status:** Accepted (Implemented in v2.2.0)
- **Context:** The 24h charts under each item (ADR-011) are about 360 × 20 px: enough to spot a spike, too small to read its exact time and value or to compare with earlier days. Technicians asked to open a selected chart in a larger view. The app must stay a single C++17 file drawn with GDI.
- **Decision:**
  1. `DrawDayChart()` registers each chart's rectangle and parameters (`ChartSpec`) in `g_chartHits` on every paint. The main window shows a hand cursor over a chart (`WM_SETCURSOR`) and opens the expanded view on `WM_LBUTTONUP`.
  2. The expanded view is a separate, resizable top-level window (`WheaSentinelChartClass`, `ChartWndProc`) **owned by the panel but not modal**, so polling, alerts and the panel keep running. A single instance is reused; clicking another chart switches the series.
  3. It renders the same per-minute buckets with value / time axes, the alert threshold and event columns, aggregating by pixel column over a visible range `[g_viewStart, g_viewEnd)` in minutes. Mouse wheel zooms around the cursor (24h to 30 min, adaptive tick step), drag pans, double-click resets, `Esc` closes. A crosshair tooltip shows the hovered minute's values and events.
  4. Previous days are read from `C:\tmp\WheaSentinel_History_YYYYMMDD.csv` with the same parser used at startup (`ParseHistoryFile()`), into a separate buffer; today reads the live `g_hist` and repaints on each tick.
- **Consequences:** No new dependencies or build flags. Past days are only as complete as their CSV (minutes when the app was closed stay empty). The view is not saved between openings, and charts are not clickable in OSD mode (they are hidden there).
