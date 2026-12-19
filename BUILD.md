# Aurora Monitor · 构建说明

目标编译器：**TDM-GCC（x86 / 32 位版）**，语言标准 **C++11**，仅使用 Windows 原生 API 与系统 DLL（不引入任何第三方静态库、不依赖 .NET / Qt / WTL）。生成的 `AuroraMonitor.exe` 为单文件 GUI 程序，配置 `aurora.ini`、导出目录 `exports/` 均放在 exe 同目录。

---

## 一、公共编译参数

| 参数 | 含义 |
|---|---|
| `-std=c++11` | 严格使用 C++11，代码不依赖 C++14 及以后特性 |
| `-O2` | 优化等级 |
| `-Wall -Wextra` | 开启常规告警（自检构建下为零告警） |
| `-Isrc` | 头文件根；源码内一律使用 `"core/xxx.h"` / `"platform/xxx.h"` / `"ui/xxx.h"` 形式的包含路径 |
| `-c ... -o obj/xxx.o` | 每个翻译单元单独成 `.o`，便于增量编译与逐条复核 |
| `windres -i res/aurora.rc -o obj/aurora_res.o -O coff` | 把深色/浅色两个 `.ico` 编成 COFF 资源对象，随链接进 exe |

> `UNICODE` / `_UNICODE` / `WIN32_LEAN_AND_MEAN` / `NOMINMAX` / `_WIN32_WINNT=0x0600` 已在 `src/common.h` 中于 `windows.h` 之前定义，**不需要**在命令行重复传入。
> **不要**加 `-municode`：程序入口是 `WinMain`（非 `wWinMain`），`-municode` 会让 MinGW 启动代码寻找 `wWinMain` 导致链接失败。

---

## 二、全部单条编译指令（18 条 g++ + 1 条 windres）

先建立目标目录：

```
mkdir obj
```

以下每一条都是完整独立命令，可单独复制执行（顺序不限）：

```bat
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/main.cpp -o obj/src_main.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/application.cpp -o obj/src_core_application.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/config.cpp -o obj/src_core_config.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/exporter.cpp -o obj/src_core_exporter.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/i18n.cpp -o obj/src_core_i18n.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/logic.cpp -o obj/src_core_logic.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/core/metrics.cpp -o obj/src_core_metrics.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/explorer_watch.cpp -o obj/src_platform_explorer_watch.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/power.cpp -o obj/src_platform_power.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/sensors.cpp -o obj/src_platform_sensors.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/system_theme.cpp -o obj/src_platform_system_theme.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/tray.cpp -o obj/src_platform_tray.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/platform/win32_utils.cpp -o obj/src_platform_win32_utils.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/inputdlg.cpp -o obj/src_ui_inputdlg.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/overlay.cpp -o obj/src_ui_overlay.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/renderer.cpp -o obj/src_ui_renderer.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/settings.cpp -o obj/src_ui_settings.o
g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c src/ui/theme.cpp -o obj/src_ui_theme.o
```

同样内容另存于根目录 `compile_commands.txt`，并已写入 `build.bat`（一键执行版，共 20 步）。

资源编译（两条图标都在 `res/aurora.rc` 中声明，一条指令同时打入 exe）：

```bat
windres -i res/aurora.rc -o obj/aurora_res.o -O coff
```

> `windres` 的 ICON 路径按**当前工作目录**解析，所以请在工程根目录执行；`build.bat` 已用 `cd /d "%~dp0"` 保证这一点。

---

## 三、链接指令

```bat
g++ -std=c++11 -O2 -mwindows -s -static-libgcc -static-libstdc++ -o AuroraMonitor.exe obj/src_main.o obj/src_core_application.o obj/src_core_config.o obj/src_core_exporter.o obj/src_core_i18n.o obj/src_core_logic.o obj/src_core_metrics.o obj/src_platform_explorer_watch.o obj/src_platform_power.o obj/src_platform_sensors.o obj/src_platform_system_theme.o obj/src_platform_tray.o obj/src_platform_win32_utils.o obj/src_ui_inputdlg.o obj/src_ui_overlay.o obj/src_ui_renderer.o obj/src_ui_settings.o obj/src_ui_theme.o obj/aurora_res.o -lkernel32 -luser32 -lgdi32 -lshell32 -lshlwapi -ladvapi32 -lole32 -loleaut32 -lcomctl32
```

| 参数 / 库 | 用途 |
|---|---|
| `-mwindows` | GUI 子系统、以 `WinMain` 为入口（不弹控制台） |
| `-s` | 剥离调试符号，缩小体积 |
| `-static-libgcc -static-libstdc++` | 静态链接运行时，避免附带 `libgcc_s_sjlj-1.dll` / `libstdc++-6.dll` |
| `-lkernel32` | `GetSystemTimes`、`GlobalMemoryStatusEx`、`CreateToolhelp32Snapshot`、`CreateThread`、`GetTickCount64`、`LoadLibraryW`/`GetProcAddress` |
| `-luser32` | 窗口/消息/菜单/托盘、`ExitWindowsEx`、`LockWorkStation`、分层窗口 |
| `-lgdi32` | 双缓冲绘制、字体、圆角区域、画笔 |
| `-lshell32` | `ShellExecuteW`、`Shell_NotifyIconW` |
| `-lshlwapi` | 预留（原生 shell 轻量 API） |
| `-ladvapi32` | `OpenProcessToken`、`LookupPrivilegeValueW`、`AdjustTokenPrivileges`、`RegOpenKeyExW`/`RegQueryValueExW`/`RegCloseKey`（系统深浅模式）、`GetUserDefaultUILanguage`（系统 UI 语言） |
| `-lole32` | `CoInitializeEx`、`CoInitializeSecurity`、`CoCreateInstance`、`CoUninitialize` |
| `-loleaut32` | `SysAllocString`、`SysFreeString`、`VariantInit`、`VariantClear` |
| `-lcomctl32` | 预留（原生公共控件） |

> `pdh.dll`、`nvml.dll`、`atiadlxy.dll`、`powrprof.dll`、`user32.dll!SetProcessDPIAware` 全部通过 `LoadLibraryW` + `GetProcAddress` **运行时动态绑定**，因此不需要 `libpdh.a` / `libnvml.a` 等导入库，也不会因缺少某个厂商 DLL 而启动失败。

---

## 四、自检（交付前已执行）

自检在 Linux/g++ 宿主上完成，用于验证**全部 18 个翻译单元的编译与链接**、Win32 调用签名、以及纯逻辑层的运行行为：

```bash
cd AuroraMonitor
python3 selftest/run_selftest.py
```

内部流程：
1. 由 `selftest/win32_stub.h` 的 `extern "C"` 原型自动生成 121 个 no-op 桩实现；
2. 以 `-DAURORA_SELFTEST -Wall -Wextra` 编译、链接全部 18 个 `.cpp`（含所有 Win32 依赖单元）；
3. 运行 `selftest/test_main.cpp` 中的 132 项断言：数值格式化、环形缓冲、布局度量、主题解析与自动深浅映射、四语文案表与版权字符串、INI 往返与钳制、指标元数据、UTF-8 编解码、CSV 表头/时间戳/行/连续记录/快照导出；另含资源一致性校验（两版图标、rc 资源 ID/版本版权、LICENSE、windres 步骤、18 条编译指令、链接项）。

**交付前自检结果：18 个翻译单元编译链接通过、零告警，132 项断言 0 失败，资源一致性校验通过。**

说明：该自检使用同构 Win32 桩（`-DAURORA_SELFTEST`）做宿主编译验证，不能替代在 Windows 上实际运行 GUI 程序；Windows x86 目标产物请用上面的 `build.bat` 在 TDM-GCC 下生成。

---

## 五、v1.0.1 构建修复记录

针对在 64 位 TDM-GCC 上实际执行 `build.bat` 暴露的问题：

| 现象 | 根因 | 修复 |
|---|---|---|
| `'/' 不是内部或外部命令` | `build.bat` 原为 Unix LF 换行 + UTF-8 中文注释，在中文 Windows 的 GBK 代码页 cmd 下解析异常 | 改为纯 ASCII 注释 + CRLF 换行，并在开头输出 `g++ -dumpmachine` 便于确认位数 |
| `invalid conversion from 'FARPROC' to 'void*'` | `GetProcAddress` 返回函数指针，C++ 不允许隐式转对象指针 | 显式 `reinterpret_cast<void*>`；统一 `win::ResolveProc<Fn>` 模板经 `void*` 中转 |
| `-Wcast-function-type` 共 14 处告警 | `FARPROC` 直接 `reinterpret_cast` 到具体函数指针被 GCC 判为不兼容转换 | 同上，模板中转后 `-Wall -Wextra` 下零告警 |
| `cast from '...*' to 'LONG' loses precision` | 64 位下 `SetWindowLongW` 只存 32 位，不足以容纳 `this` | 全部改 `SetWindowLongPtrW` / `GetWindowLongPtrW` + `LONG_PTR`，32/64 位通用 |

> 报错中 `DWORD_PTR {aka long long unsigned int}` 表明当时用的是 **64 位** g++。修复后代码在 32 位与 64 位 MinGW/TDM-GCC 下均可编译；若要严格产出 x86 程序，使用 TDM-GCC **32 位版**（`g++ -dumpmachine` 应显示 `i686-w64-mingw32`），或在支持 multilib 的 64 位工具链上加 `-m32`。ADL 接口已按 `_WIN64` 自动选择 `atiadlxx.dll` / `atiadlxy.dll`。

## 六、v1.1.0：双版图标与系统深浅跟随

| 文件 | 作用 |
|---|---|
| `res/aurora_icon.ico` | 深色版（Obsidian Aurora），rc 中 ID 101，同时作为 exe 在资源管理器里的主图标 |
| `res/aurora_icon_light.ico` | 浅色版（Glacier Paper），rc 中 ID 102 |
| `res/aurora.rc` | 两条 `ICON` 资源，纯数字 ID、不 include 任何头，windres 无路径歧义 |
| `src/platform/system_theme.*` | 读 `HKCU\...\Themes\Personalize\AppsUseLightTheme` 判断深浅，失败按 `COLOR_WINDOW` 亮度兜底 |
| `src/platform/tray.*` | `LoadIconResource` 两版各加载一次；`SetIcon` 在模式切换时换句柄 |
| `src/core/application.*` | `WM_SETTINGCHANGE` 立即响应 + 每 30 帧兜底复核，切换时重绘悬浮窗并换托盘图标 |

`aurora.ini` 的 `Theme`：`0` Obsidian（深）、`1` Glacier（浅）、`2` Graphite（中性深）、`3` **跟随系统（默认）**。自动模式下系统浅色 → Glacier + 浅色图标，系统深色 → Obsidian + 深色图标；固定配色时图标按配色深浅对应。

> `windres` 是 TDM-GCC 自带的资源编译器，与 `g++` 同目录，无需额外安装。若 `windres` 不在 PATH，用 TDM-GCC 安装目录下的完整路径调用即可。

## 七、v1.2.0：版权信息与四语界面

### 版权信息

| 位置 | 内容 |
|---|---|
| `LICENSE` | MIT License 全文 + `Copyright (c) 2026 323z` +「323z 版权所有 / 元宝辅助生成 / MIT 版权保护」 |
| `src/main.cpp` 头 | 版权行 + `SPDX-License-Identifier: MIT` |
| `res/aurora.rc` | `VS_VERSION_INFO`：`CompanyName=323z`、`LegalCopyright=Copyright (c) 2026 323z. Yuanbao-assisted generation. MIT License.`、`Comments` 列出四语与 MIT |
| 「关于 Aurora」 | 首屏显示 `323z 版权所有 · 元宝辅助生成 · MIT 版权保护`（英文界面显示 `... MIT licence/license`） |

> rc 文件保持纯 ASCII，避免中文 Windows 的 GBK 代码页让 `windres` 解析出错；中文版权原文放在 `LICENSE` 与程序内的 UTF-8 源码里。

### 四语本地化

`src/core/i18n.h` / `i18n.cpp` 是一张纯 C++11 的字符串表：`SK::Key` 枚举 + 4 个等长数组（简体中文 / 繁體中文 / English (UK) / English (US)），共 107 条文案。`TR(SK::Xxx)` 从当前 locale 取字符串；`i18n::MetricLabel(i)` 本地化 9 个指标标签；`i18n::FontFace()` 按语言选雅黑 / 正黑 / Segoe UI。CSV 列名与时间戳格式**不随语言变化**，保证已导出数据的格式稳定（见 `docs/DATASOURCES.md`）。

`aurora.ini` 的 `Language`：`0` 简体中文、`1` 繁體中文、`2` English (UK)、`3` English (US)、`4` **跟随系统（默认）**。自动模式用 `GetUserDefaultUILanguage()` 的 LANGID 判断：中文按子语言区分简繁（zh-TW/HK/MO → 繁体），英语按子语言区分英美（en-GB/IE/AU/NZ/CA → 英式），其它语言回退美式英语。切换入口：右键菜单「语言」子菜单（5 项，当前项打勾）与「显示设置」里的「界面语言」下拉。

英式与美式不是同一套文案：包含 `Colour/Color`、`Customise/Customize`、`utilisation/utilization`、`licence/license`、`exports directory/exports folder` 等真实拼写差异，自检会断言差异数量。

## 八、常见问题

- **提示找不到 `wbemcli.h`**：`src/platform/wmi_compat.h` 会自动回退到内置的最小 COM 接口声明，无需处理、无需链接 `wbemuuid`。
- **提示 `undefined reference to WinMain`**：检查是否误加了 `-municode` 或 `-mconsole`。
- **`windres: can't open res/aurora_icon.ico`**：工作目录不对，请在工程根目录执行（或让 `.bat` 自行 `cd /d "%~dp0"`）；rc 内路径按 cwd 解析。
- **托盘/悬浮窗不随系统切换**：确认 `aurora.ini` 中 `Theme=3`；也可在「显示设置」选「跟随系统（自动切换深浅）」。
- **界面语言不符预期**：确认 `aurora.ini` 中 `Language=4`（跟随系统）；固定语言用 `0..3`，右键「语言」子菜单或「显示设置」下拉均可切换。系统语言变化通常在重新登录后生效。
- **`windres` 报版本资源相关错误**：确认 rc 为纯 ASCII 且 `BEGIN`/`END` 配对；不要往 rc 里添加中文字符。
- **32/64 位**：TDM-GCC 32 位版本身就是 x86 目标，无需 `-m32`；AMD 温度接口按 x86 加载 `atiadlxy.dll`（64 位应为 `atiadlxx.dll`）。
- **杀软误报**：程序包含关机/重启/锁定与进程守护能力，属正常功能，源码全部公开可审。
