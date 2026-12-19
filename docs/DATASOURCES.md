# 数据源、口径与可用性

程序**只读取系统/驱动公开接口**，不安装驱动、不读取内核内存、不依赖 LibreHardwareMonitor / OpenHardwareMonitor 等第三方服务。接口不可用时显示 `--.-`，绝不填充猜测值，并在底部状态栏给出诊断。

## 1. 指标来源表

| 指标 | 主数据源 | 回退/补充 | 更新频率 |
|---|---|---|---|
| CPU 利用率 | `GetSystemTimes` 前后两次 idle/(kernel+user) 差值 | — | 每帧（默认 1 s） |
| 内存占用 | `GlobalMemoryStatusEx().dwMemoryLoad` | — | 每帧 |
| CPU 温度 | WMI `root\wmi` → `MSAcpi_ThermalZoneTemperature.CurrentTemperature` | WMI `root\cimv2` → `Win32_TemperatureProbe.CurrentReading` | 3 s |
| GPU 温度 | NVML `nvmlDeviceGetTemperature`（`nvml.dll`，驱动自带） | ADL `ADL_Overdrive5_Temperature_Get`（`atiadlxy.dll`） | 3 s |
| GPU 利用率 | NVML `nvmlDeviceGetUtilizationRates` | PDH `\GPU Engine(*)\Utilization Percentage` 取实例峰值 | 3 s / 每帧回退 |
| CPU 电压 | `Win32_Processor.CurrentVoltage` | — | 3 s |
| 传感器电压 | `Win32_VoltageProbe.CurrentReading` | — | 3 s |
| Explorer 状态 | `CreateToolhelp32Snapshot` 进程表 + `FindWindowW(L"Shell_TrayWnd")` | — | 每帧，3 帧去抖 |
| 运行时长 | `GetTickCount64()/1000` | — | 每帧 |

## 2. 单位换算

- `MSAcpi_ThermalZoneTemperature.CurrentTemperature`：十分之一开尔文 → `raw/10 - 273.15` 得摄氏度。
- `Win32_TemperatureProbe.CurrentReading`：同样按十分之一开尔文处理，并做 `-50 ~ 150 °C` 合理性校验。
- `Win32_Processor.CurrentVoltage` / `Win32_VoltageProbe.CurrentReading`：十分之一伏 → `raw/10`；分别做 `< 5 V` / `< 20 V` 合理性校验。
- `ADLTemperature.iTemperature`：毫摄氏度 → `/1000` 得摄氏度。
- PDH `PDH_FMT_DOUBLE` 直接返回百分比，钳制到 `0–100`。

## 3. 实际可用性（重要）

Windows 没有统一的硬件遥测 API，以下情况属于**硬件/驱动/固件限制**，不是程序缺陷：

- 多数台式机主板不向 WMI 暴露 `MSAcpi_ThermalZoneTemperature`（常见于笔记本/部分 ACPI 固件），`Win32_TemperatureProbe` 也常返回空集 → CPU 温度显示 `--.-`。
- `Win32_Processor.CurrentVoltage` 常被固件填 0 或固定值；`Win32_VoltageProbe` 在消费级主板上多数不存在 → 电压显示 `--.--- V`。
- NVML 仅覆盖 NVIDIA 显卡；AMD 温度走 ADL Overdrive5（较新 APU/显卡可能改用 OverdriveN/ADL2 接口，此时温度可能不可用）；Intel 核显无公开温度接口。
- `\GPU Engine(*)\Utilization Percentage` 需要 Windows 10+ 且 WDDM 2.x 驱动；老系统会缺失。
- 以管理员身份运行通常能让更多 WMI/ACPI 类可读；程序不强制提权。

「关于」对话框会显示当前已连接的数据源（`CIMV2 OK` / `ACPI OK` / `NVML` / `ADL` / `PDH`），便于判断某项指标为何为空。

## 4. 调用约定与 x86 兼容性

- NVML 导出函数为默认 `__cdecl`（`nvml.h` 的 `DECLDIR` 只管 dllimport/dllexport），AMD ADL 导出函数同为默认 `__cdecl`，仅 ADL 内存分配回调为 `__stdcall`；PDH 与全部 Win32 API 为 `__stdcall`（`WINAPI`）。`src/platform/sensors.cpp` 中函数指针声明已按此严格区分，避免 x86 下栈失衡。
- WMI COM 接口按 `wbemcli.h` 的方法顺序使用；缺该头文件时 `wmi_compat.h` 提供同 vtable 布局的最小声明，GUID 用静态常量，无需 `wbemuuid`。
- `pdh.dll` / `nvml.dll` / `atiadlxy.dll` / `powrprof.dll`、`SetProcessDPIAware` 均运行时动态绑定，缺任一 DLL 不影响启动。

## 5. 导出口径

CSV 中数值列写原始浮点（利用率/温度 1 位小数，电压 3 位小数），无效值留空；`Explorer状态` 写 UTF-8 中文（`运行中`/`已停止`/`检测中`），`ExplorerAlive` 与 `Recording` 写 `0/1`。`Timestamp` 为本地时间 `YYYY-MM-DD HH:MM:SS`。

> 界面语言（简体 / 繁體 / 英式 / 美式）只影响显示文案、字体与状态提示，**不影响 CSV 列名、时间戳格式与数值口径**：列名为固定的 UTF-8 中文，保证跨语言环境下已导出的数据格式一致。
