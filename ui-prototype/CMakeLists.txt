# WheaSentinel UI Prototype - camada visual (Dear ImGui docking + ImPlot, Win32 + DirectX 11)
# Build:    cmake -B build
#           cmake --build build --config Release
# Pacote:   cpack --config build/CPackConfig.cmake        (gera o instalador NSIS)
cmake_minimum_required(VERSION 3.21)
# Versão = a do app clássico (User-Agent em ../WheaSentinel.cpp)
set(WS_APP_VERSION "2.4.0")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../WheaSentinel.cpp")
  file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/../WheaSentinel.cpp" _ua REGEX "WheaSentinel/[0-9]+\\.[0-9]+\\.[0-9]+")
  if(_ua MATCHES "WheaSentinel/([0-9]+\\.[0-9]+\\.[0-9]+)")
    set(WS_APP_VERSION "${CMAKE_MATCH_1}")
  endif()
endif()
project(WheaSentinelUI VERSION ${WS_APP_VERSION} LANGUAGES CXX RC)

if(NOT WIN32)
  message(FATAL_ERROR "WheaSentinel UI e um aplicativo nativo Windows (Win32 + DirectX 11).")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# --- Runtime C/C++ estatico: nenhuma DLL externa (vcruntime140.dll / libstdc++-6.dll) ---
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # /MT e /MTd
  add_compile_options(/utf-8 /W4 /permissive-)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8)
  add_link_options(-static -static-libgcc -static-libstdc++)
endif()
add_compile_definitions(WS_VERSION="${PROJECT_VERSION}")
add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

# --- Dependencias baixadas automaticamente (sem instalacao manual) ---
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
# Dear ImGui: linha "docking" (tag 1.90.9-docking) e ImPlot v0.16, versoes testadas juntas.
# A ponta atual dos branches (imgui "docking" 1.92+ / implot "master" 1.x) mudou a API (PushFont com tamanho,
# SetNextLineStyle -> ImPlotSpec) e nao compila com este codigo. Para experimentar o branch mais novo:
#   cmake -B build -DIMGUI_GIT_TAG=docking   (exige portar a UI)
set(IMGUI_GIT_TAG  "v1.90.9-docking" CACHE STRING "Tag/branch/SHA do Dear ImGui (docking)")
set(IMPLOT_GIT_TAG "v0.16"            CACHE STRING "Tag/branch/SHA do ImPlot")
FetchContent_Declare(imgui  GIT_REPOSITORY https://github.com/ocornut/imgui.git  GIT_TAG ${IMGUI_GIT_TAG}  GIT_SHALLOW TRUE)
FetchContent_Declare(implot GIT_REPOSITORY https://github.com/epezent/implot.git GIT_TAG ${IMPLOT_GIT_TAG} GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(imgui implot)

add_library(imgui_lib STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/imgui_demo.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
  ${implot_SOURCE_DIR}/implot.cpp
  ${implot_SOURCE_DIR}/implot_items.cpp)
if(MSVC)
  set(_compat_flag "/FI${CMAKE_CURRENT_SOURCE_DIR}/cmake/implot_compat.h")
else()
  set(_compat_flag "-include" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/implot_compat.h")
endif()
set_source_files_properties(${implot_SOURCE_DIR}/implot.cpp ${implot_SOURCE_DIR}/implot_items.cpp
                            PROPERTIES COMPILE_OPTIONS "${_compat_flag}")
target_include_directories(imgui_lib PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends ${implot_SOURCE_DIR})
target_compile_definitions(imgui_lib PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS)
target_link_libraries(imgui_lib PUBLIC d3d11 dxgi d3dcompiler dwmapi)

# --- Executavel ---
add_executable(WheaSentinelUI WIN32
  src/main.cpp
  src/dx11_backend.cpp
  src/telemetry.cpp
  src/simulated.cpp
  src/osd_overlay.cpp
  src/ui_main.cpp
  src/export.cpp
  src/extras.cpp
  resources/app.rc)
target_link_libraries(WheaSentinelUI PRIVATE imgui_lib shell32 user32 gdi32 ole32 pdh wevtapi bcrypt advapi32 winhttp)
set_target_properties(WheaSentinelUI PROPERTIES OUTPUT_NAME "WheaSentinel")
if(MSVC)
  target_link_options(WheaSentinelUI PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
else()
  target_link_options(WheaSentinelUI PRIVATE -mwindows)
endif()

# --- Instalacao ---
# As fontes (Segoe UI, Consolas) sao do proprio Windows: nao ha recursos auxiliares a copiar.
# O CPack/NSIS espera os executaveis em "bin" (atalhos e "executar ao finalizar" apontam para la).
install(TARGETS WheaSentinelUI RUNTIME DESTINATION bin COMPONENT Runtime)
install(FILES resources/app.ico README.md DESTINATION . COMPONENT Runtime)

# --- CPack / NSIS (instalador bilingue PT-BR / EN-US) ---
# O template NSIS do CMake ja inclui os dois idiomas (English e PortugueseBR) e o instalador abre
# no idioma do Windows do usuario (fallback: English).
set(CPACK_GENERATOR "NSIS")
set(CPACK_PACKAGE_NAME "WheaSentinel")
set(CPACK_PACKAGE_VENDOR "M-Labs (Powered by MANATA)")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "WheaSentinel - hardware health, thermal telemetry and WHEA audit")
set(CPACK_PACKAGE_FILE_NAME "WheaSentinel-${PROJECT_VERSION}-win64-setup")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "WheaSentinel")
set(CPACK_PACKAGE_EXECUTABLES "WheaSentinel" "WheaSentinel")   # atalho no Menu Iniciar
set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
set(CPACK_NSIS_DISPLAY_NAME "WheaSentinel")
set(CPACK_NSIS_PACKAGE_NAME "WheaSentinel")
set(CPACK_NSIS_MUI_ICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/app.ico")
set(CPACK_NSIS_MUI_UNIICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/app.ico")
set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\WheaSentinel.exe")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_MODIFY_PATH OFF)
set(CPACK_NSIS_COMPRESSOR "lzma")
# Atalho na Area de Trabalho + remocao no desinstalador (o do Menu Iniciar e o desinstalador sao gerados pelo CPack)
set(CPACK_NSIS_CREATE_ICONS_EXTRA
    "CreateShortCut '$DESKTOP\\\\WheaSentinel.lnk' '$INSTDIR\\\\bin\\\\WheaSentinel.exe'")
set(CPACK_NSIS_DELETE_ICONS_EXTRA
    "Delete '$DESKTOP\\\\WheaSentinel.lnk'")
# Oferece executar o aplicativo ao final da instalacao
set(CPACK_NSIS_MUI_FINISHPAGE_RUN "WheaSentinel.exe")
include(CPack)
