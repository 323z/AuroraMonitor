@echo off
REM ============================================================
REM  Aurora Monitor - TDM-GCC (x86 / 32-bit) build script
REM  Native Windows libraries only; each command line is standalone.
REM  Two icon versions + version/copyright info are compiled by windres.
REM ============================================================
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj

echo --- toolchain ---
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -dumpmachine
echo.

echo [ 1/20] src/main.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/main.cpp -o obj/src_main.o || goto :fail
echo [ 2/20] src/core/application.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/application.cpp -o obj/src_core_application.o || goto :fail
echo [ 3/20] src/core/config.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/config.cpp -o obj/src_core_config.o || goto :fail
echo [ 4/20] src/core/exporter.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/exporter.cpp -o obj/src_core_exporter.o || goto :fail
echo [ 5/20] src/core/i18n.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/i18n.cpp -o obj/src_core_i18n.o || goto :fail
echo [ 6/20] src/core/logic.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/logic.cpp -o obj/src_core_logic.o || goto :fail
echo [ 7/20] src/core/metrics.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/metrics.cpp -o obj/src_core_metrics.o || goto :fail
echo [ 8/20] src/platform/explorer_watch.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/explorer_watch.cpp -o obj/src_platform_explorer_watch.o || goto :fail
echo [ 9/20] src/platform/power.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/power.cpp -o obj/src_platform_power.o || goto :fail
echo [10/20] src/platform/sensors.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/sensors.cpp -o obj/src_platform_sensors.o || goto :fail
echo [11/20] src/platform/system_theme.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/system_theme.cpp -o obj/src_platform_system_theme.o || goto :fail
echo [12/20] src/platform/tray.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/tray.cpp -o obj/src_platform_tray.o || goto :fail
echo [13/20] src/platform/win32_utils.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/win32_utils.cpp -o obj/src_platform_win32_utils.o || goto :fail
echo [14/20] src/ui/inputdlg.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/inputdlg.cpp -o obj/src_ui_inputdlg.o || goto :fail
echo [15/20] src/ui/overlay.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/overlay.cpp -o obj/src_ui_overlay.o || goto :fail
echo [16/20] src/ui/renderer.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/renderer.cpp -o obj/src_ui_renderer.o || goto :fail
echo [17/20] src/ui/settings.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/settings.cpp -o obj/src_ui_settings.o || goto :fail
echo [18/20] src/ui/theme.cpp
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/theme.cpp -o obj/src_ui_theme.o || goto :fail
echo [19/20] windres: res/aurora.rc (icons + version/copyright)
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\windres -i res/aurora.rc -o obj/aurora_res.o -O coff || goto :fail
echo [20/20] link
C:\Users\HAZ\Desktop\Dev-Cpp\TDM-GCC-64\bin\g++ -std=c++11 -O2 -mwindows -s -static-libgcc -static-libstdc++ -o AuroraMonitor.exe obj/src_main.o obj/src_core_application.o obj/src_core_config.o obj/src_core_exporter.o obj/src_core_i18n.o obj/src_core_logic.o obj/src_core_metrics.o obj/src_platform_explorer_watch.o obj/src_platform_power.o obj/src_platform_sensors.o obj/src_platform_system_theme.o obj/src_platform_tray.o obj/src_platform_win32_utils.o obj/src_ui_inputdlg.o obj/src_ui_overlay.o obj/src_ui_renderer.o obj/src_ui_settings.o obj/src_ui_theme.o obj/aurora_res.o -lkernel32 -luser32 -lgdi32 -lshell32 -lshlwapi -ladvapi32 -lole32 -loleaut32 -lcomctl32 || goto :fail

echo.
echo Build OK: AuroraMonitor.exe
exit /b 0
:fail
echo.
echo Build FAILED at the step above.
exit /b 1
