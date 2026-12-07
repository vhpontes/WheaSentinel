# ADR-012: Janela Ampliada de Gráficos com Leitura por Minuto, Zoom e Dias Anteriores

- **Status:** Aceito (Implementado na v2.2.0)
- **Contexto:** Os gráficos de 24h abaixo de cada item (ADR-011) têm cerca de 360 × 20 px: o suficiente para ver um pico, pouco para ler a hora e o valor exatos ou comparar com dias anteriores. Técnicos pediram para abrir o gráfico selecionado numa visão maior. O aplicativo precisa continuar como um único arquivo C++17 desenhado com GDI.
- **Decisão:**
  1. A `DrawDayChart()` registra o retângulo e os parâmetros de cada gráfico (`ChartSpec`) em `g_chartHits` a cada pintura. A janela principal mostra o cursor de mão sobre um gráfico (`WM_SETCURSOR`) e abre a visão ampliada no `WM_LBUTTONUP`.
  2. A visão ampliada é uma janela própria e redimensionável (`WheaSentinelChartClass`, `ChartWndProc`) **pertencente ao painel, mas não modal**, então a leitura, os alertas e o painel continuam funcionando. Uma única instância é reaproveitada; clicar em outro gráfico troca a série.
  3. Ela desenha os mesmos buckets por minuto com eixos de valor e de hora, o limiar de alerta e as colunas de eventos, agregando por coluna de pixel dentro de um intervalo visível `[g_viewStart, g_viewEnd)` em minutos. A roda do mouse dá zoom em torno do cursor (de 24h a 30 min, com passo de marcação adaptável), arrastar move, duplo clique volta ao dia inteiro e `Esc` fecha. Uma linha vertical com dica mostra os valores e eventos do minuto sob o mouse.
  4. Os dias anteriores são lidos de `C:\tmp\WheaSentinel_History_AAAAMMDD.csv` com o mesmo leitor usado na inicialização (`ParseHistoryFile()`), num buffer separado; o dia de hoje usa o `g_hist` ao vivo e é repintado a cada leitura.
- **Consequências:** Sem novas dependências nem flags de build. Os dias anteriores são tão completos quanto o seu CSV (minutos com o programa fechado ficam vazios). A visão não é salva entre aberturas, e os gráficos não são clicáveis no modo OSD (lá eles ficam escondidos).
