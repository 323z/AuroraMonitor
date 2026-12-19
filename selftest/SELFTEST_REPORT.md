# AI 自检报告

- 日期：2026-12-19
- 自检命令：`python3 selftest/run_selftest.py`（在工程根目录执行）
- 环境：Linux x86_64 / g++ 11，`-std=c++11 -Wall -Wextra -DAURORA_SELFTEST`

## 结果

| 项 | 结果 |
|---|---|
| 自动生成的 Win32 同构桩符号 | 121 |
| 编译并链接的翻译单元 | 18 / 18 通过 |
| 编译告警 | 0 |
| 单元测试断言 | 132 项，0 失败 |
| 资源一致性校验 | 通过（2 枚图标、rc ID/版本版权块、LICENSE、windres 步骤、18 条编译指令、链接项、4 语文案表） |
| 最终返回码 | 0 |

覆盖的断言分组：`format`（数值/百分比/温度/电压/时长/字节格式化、解析、Split/Join）、`ring buffer`（有界 FIFO、均值、最大值、清空）、`layout`（高度公式、紧凑与缩放单调性、零行边界、16 行布局）、`theme`（三套配色 + 自动深浅映射 + 资源 ID）、`i18n`（4 语 × 107 条文案全覆盖、英式/美式拼写差异、简繁差异、自动语言解析、字体、版权字符串、指标标签）、`config`（默认值、INI 往返、钳制、注释与空行）、`metrics`（元数据、按类型格式化、无效值降级、60 点历史）、`encoding`（UTF-8 往返、中文、ASCII）、`csv export`（BOM、时间戳、列数一致、连续记录两行、文件落盘、快照导出）。

## 编译期额外核对（针对 TDM-GCC x86 目标）

- 以 mingw-w64 官方头文件核对 `wbemcli.h` 中 `IWbemLocator / IWbemServices / IEnumWbemClassObject / IWbemClassObject` 的 vtable 顺序与 `ExecQuery / ConnectServer / Next / Get` 签名；`wmi_compat.h` 回退声明与之同构。
- 核对 `pdh.h` 的 `PDH_FMT_DOUBLE`、`PDH_FMT_COUNTERVALUE_ITEM_W` 布局与 `PDH_FUNCTION = WINAPI`；改用系统头类型，避免 x86 下自行定义结构体产生对齐偏差。
- 核对 `objbase.h / rpcdce.h / objidlbase.h` 中 `COINIT_APARTMENTTHREADED`、`RPC_C_AUTHN_LEVEL_DEFAULT`、`RPC_C_IMP_LEVEL_IMPERSONATE`、`EOAC_NONE` 的定义与包含链。
- 核对 `nvml.h` 的 `DECLDIR` 与 AMD 官方 ADL 示例的调用约定：NVML/ADL 导出函数为默认 `__cdecl`，ADL 内存分配回调为 `__stdcall`；PDH/Win32 为 `__stdcall`。
- 核对 `corecrt_wstdio.h` 提供 `_vsnwprintf`，`pdh.h` 提供 `PdhAddEnglishCounterW`，`powrprof.h` 提供 `SetSuspendState`。
- v1.2.0 追加核对：`LICENSE`（MIT 全文与版权原文）、`res/aurora.rc` 的 `VS_VERSION_INFO`（ASCII、`BEGIN`/`END` 配对、`LegalCopyright` 含 323z/元宝辅助生成/MIT）、`src/main.cpp` 的 SPDX 头、关于框版权行、`core/i18n.*` 四张等长文案表；`GetUserDefaultUILanguage` 同构桩；`build.bat` 与 `compile_commands.txt` 各 18 条编译指令并含 `i18n.cpp`。
- v1.1.0 追加核对：`windres` 资源脚本含两条 ICON（ID 101/102），与 `platform/tray.h` 常量、`build.bat` 与 `compile_commands.txt` 中的 windres 步骤及链接项一致；新增 `RegOpenKeyExW`/`RegQueryValueExW`/`GetSysColor`/`LoadImageW`/`DestroyIcon` 等同构桩声明。
- v1.0.1 修复后追加核对：`GetProcAddress` 返回 `FARPROC`（函数指针），不可隐式转 `void*`；所有窗口用户数据改用 `SetWindowLongPtrW` / `GetWindowLongPtrW` + `LONG_PTR`，使 32/64 位编译均不丢指针精度；动态绑定统一经 `void*` 中转，消除 `-Wcast-function-type`。

## 自检边界

自检在 Linux 宿主上使用同构 Win32 桩完成**编译、链接与纯逻辑运行验证**；沙盒不具备 Windows 运行环境，因此未执行 GUI 窗口、托盘、电源动作、WMI/NVML 的实际运行时验证。Windows x86 目标 exe 请用 `build.bat` 在 TDM-GCC（32 位版）下生成；`windres` 对 `VS_VERSION_INFO` 的实际编译、四语文案在系统语言环境下的显示效果，仍需在 Windows 上确认。数据源可用性口径见 `docs/DATASOURCES.md`。
