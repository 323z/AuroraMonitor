# 架构设计

## 1. 设计目标与约束

| 约束 | 决策 |
|---|---|
| C++11、TDM-GCC x86 | 不使用 C++14+ 特性；`= delete`/私有声明处理不可拷贝；无 `std::thread`/`std::filesystem` |
| 仅原生编译库 | 只链接 `kernel32/user32/gdi32/shell32/advapi32/ole32/oleaut32` 等系统导入库；厂商接口全部 `LoadLibraryW` + `GetProcAddress` 运行时绑定 |
| 无第三方 UI 框架 | 主界面完全由 GDI 双缓冲自绘；仅设置/输入对话框使用原生子控件 |
| 悬浮窗不能卡 UI | 慢速数据源（WMI 3s 周期）独立线程；UI 线程每帧只做快速 API 调用与缓存读取 |
| 可测试性 | 纯逻辑下沉到 `core`，不 include `windows.h`；Win32 单元通过同构桩在宿主上做编译/链接验证 |

## 2. 分层

```
┌─────────────────────────────────────────────────────────┐
│  main.cpp  (WinMain)                                     │
├─────────────────────────────────────────────────────────┤
│  core/application     编排层：消息循环、定时器、菜单、持久化 │
├──────────────┬──────────────────────┬──────────────────┤
│  ui          │  platform            │  core (纯逻辑)    │
│  theme       │  win32_utils         │  encoding         │
│  renderer    │  wmi_compat          │  logic            │
│  overlay     │  sensors             │  metrics          │
│  settings    │  power               │  config           │
│  inputdlg    │  explorer_watch      │  exporter         │
│              │  tray / system_theme │                   │
└──────────────┴──────────────────────┴──────────────────┘
```

依赖方向单向向下：`application → ui/platform/core`，`ui → core`（主题/渲染读取指标模型），`platform → core`（写入 `Snapshot`）。`core` 的 `encoding.h`、`logic.*`、`metrics.*`、`config.*`、`exporter.*` 不含任何 Win32 头，因此可在任意 C++11 编译器上编译并运行单元测试；仅 `core/application.*` 属于编排层、依赖平台。

## 3. 关键抽象

- **`MetricId` / `MetricMeta`**：9 个指标以枚举为轴，元数据表集中定义中文标签、英文代号、CSV 列名、量程、强调色。新增指标只改 `metrics.cpp` 的表与 `kMetricCount`，渲染器、CSV、配置、设置对话框自动跟随。
- **`Snapshot`**：一帧数据的不可变快照（tick、本地时间、9 个 `MetricValue`、Explorer/记录标志、状态提示）。采集器与渲染器之间只通过它传递，避免共享可变状态。
- **`HistoryBank`**：每个指标一条 `RingBuffer<double,60>` 历史序列，供迷你趋势线使用；容量为编译期常量，无堆分配抖动。
- **`LayoutSpec → LayoutMetrics`**：`ComputeLayout` 是纯函数，输入缩放/可见行数/紧凑标志，输出窗口宽高、内边距、行高、行距、圆角半径。DPI 缩放由 `ScaleValue` 统一处理，界面重排完全可复现、可单测。
- **`Config`**：UTF-8 INI 文本解析/序列化使用标准 `fstream`/`sstream`，避免 `GetPrivateProfile*` 的编码歧义；所有数值项钳制到合法区间。
- **`CsvExporter`**：表头带 UTF-8 BOM；连续记录每帧 `flush`，崩溃/断电最多丢一行；快照导出为独立文件。

## 3.1 外观自适应链路（v1.1.0）

```
HKCU\...\Themes\Personalize\AppsUseLightTheme  ── systheme::Query()
   （失败则按 COLOR_WINDOW 亮度兜底）
        │
        ├─ 启动时建立基线 + 加载两版 HICON（LoadImageW 资源 ID 101/102）
        ├─ WM_SETTINGCHANGE("ImmersiveColorSet") → systheme::ConsumeChange() 去重
        └─ 每 30 帧兜底复核
                │
        Application::ApplyAppearance()
        ├─ ui::ResolveTheme(cfg.themeIndex, sysLight)  // 3=自动 → 0 深 / 1 浅
        ├─ TrayIcon::SetIcon(深色/浅色 HICON)
        └─ Overlay::Draw(..., lastTheme_)  // GDI 背景/文字/强调色整组切换
```

`res/aurora.rc` 的两条 ICON 由 `windres` 编成 `obj/aurora_res.o` 随链接进 exe，深色版为 exe 主图标。图标句柄常驻，切换只换句柄，不反复创建 GDI 对象。

## 3.2 本地化与版权链路（v1.2.0）

```
core/i18n.*   纯 C++11：SK::Key 枚举 + 4 个等长文案数组（107 条）
               TR(SK::X) / MetricLabel(i) / FontFace() / LocaleName() / CopyrightNotice()
                     ▲
                     │ i18n::SetLocale(ResolveLocale(cfg.language, detected))
platform/system_theme.cpp :: DetectLocale()
   GetUserDefaultUILanguage() → LANGID → 0 简体 / 1 繁體 / 2 En-GB / 3 En-US
                     │
Application::ApplyLanguage() → 菜单/设置/渲染器/消息框/托盘提示全部改读 TR()
                     │
              ApplyAppearance() 按当前文案重绘（语言切换即时生效）
```

英式与美式是两张独立文案列（含 `Colour/Color`、`Customise/Customize`、`utilisation/utilization`、`licence/license` 等拼写差异）；简繁以词表与整串覆盖生成，字体随语言切换（雅黑 / 正黑 / Segoe UI）。CSV 列名与时间戳保持固定，不随界面语言变化。

版权信息四处一致：`LICENSE`（MIT 全文 + 323z 版权所有 + 元宝辅助生成）、`src/main.cpp` 的 SPDX 头、`res/aurora.rc` 的 `VS_VERSION_INFO`（ASCII）、「关于 Aurora」的首行版权。

## 4. 线程与数据流

```
UI 线程 (WM_TIMER, 默认 1000 ms)
  Application::OnTimer
    ├─ SensorHub::Sample(snap)
    │    ├─ win::StampLocalTime            (kernel32)
    │    ├─ GetSystemTimes / GlobalMemoryStatusEx   (快速)
    │    ├─ EnterCriticalSection → 读 WMI/NVML/ADL 缓存
    │    └─ PdhProvider::Utilization     (快速回退)
    ├─ ExplorerWatch::Tick               (进程快照 + Shell_TrayWnd，3 帧去抖，必要时弹窗询问)
    ├─ HistoryBank::push
    ├─ CsvExporter::Append               (若在记录)
    ├─ TrayIcon::SetTip
    └─ Overlay::Draw → Renderer::Render  (内存 DC → BitBlt 一次上屏)

WMI 慢速线程 (SensorHub::Start, 3 s 周期)
  CoInitializeEx(APARTMENTTHREADED) → CoInitializeSecurity
  → CoCreateInstance(CLSID_WbemLocator) → ConnectServer(root\cimv2 / root\wmi)
  → ExecQuery(MSAcpi_ThermalZoneTemperature / Win32_Processor /
              Win32_TemperatureProbe / Win32_VoltageProbe)
  → NVML / ADL / PDH 采样
  → Publish(...) 在临界区内更新 5 个双精度缓存 + 5 个有效性标志
  → 退出时释放 COM 接口并 CoUninitialize
```

同步范围极小：只有 `Publish` 与 `Sample` 中的缓存交换落在 `CRITICAL_SECTION` 内；`diagMask_` 同锁保护，供「关于」对话框显示数据源诊断。停止时先置 `stop_` 再 `WaitForSingleObject(thread, 6000)`，避免 DLL 卸载竞态。

## 5. 消息与命令

- `WM_TIMER(1)`：刷新周期由 `cfg.refreshMs` 决定，设置变更后 `KillTimer`/`SetTimer` 重建。
- `WM_LBUTTONDOWN/MOUSEMOVE/LBUTTONUP`：`Overlay::BeginDrag/UpdateDrag/EndDrag`，`SetCapture` 保证拖出窗口仍可跟踪；松开写回位置。
- `WM_RBUTTONUP` / `WM_CONTEXTMENU` / 托盘 `WM_APP+1`：`TrackPopupMenu(... TPM_RETURNCMD)` 返回命令 ID，统一进入 `OnCommand` 分发。
- `CommandId` 按功能分段（4001 设置 / 410x 电源 / 420x 应用 / 430x 导出 / 440x 守护 / 450x 外观 / 460x 生命周期），便于扩展与文档对照。

## 6. 失败与降级策略

1. `wbemcli.h` 缺失 → `wmi_compat.h` 回退到同 vtable 顺序的最小 COM 接口声明，GUID 用静态常量，不链接 `wbemuuid`。
2. WMI 连接/查询失败 → 温度/电压标记为不可用，其它指标正常刷新，状态栏显示诊断文字。
3. `nvml.dll` 不存在 → 先试 ADL 取 GPU 温度，再试 PDH 取 GPU 利用率；全部缺失则显示 `--.-`。
4. `SetSuspendState` 不可用或系统拒绝 → 弹出明确错误文字，不静默失败。
5. 关机权限申请失败 → 说明 `SeShutdownPrivilege` 未取得。
6. 导出目录不可写 → 停止记录并提示，不中断主循环。

## 7. 自检策略

`selftest/win32_stub.h` 提供与 mingw-w64 头文件同构的 Win32 声明（`-DAURORA_SELFTEST` 时由 `common.h` 引入），`run_selftest.py` 由原型自动生成 no-op 实现，从而把**全部 18 个翻译单元**编译并链接成宿主可执行文件；再运行 132 项纯逻辑断言，并校验资源与编译指令一致性。这样既覆盖了 Win32 调用签名/类型/参数个数，又对算法与 IO 做了真实运行验证。桩文件不参与 Windows 目标构建。
