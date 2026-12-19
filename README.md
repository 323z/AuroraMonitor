# Aurora · System Pulse

桌面右上角悬浮的实时电脑状态检测程序。C++11 / Win32 原生 API / TDM-GCC (x86)。

**323z 版权所有 · 元宝辅助生成 · MIT 版权保护**（详见 `LICENSE` 与「关于 Aurora」）。

**强烈建议以管理员权限运行程序，否则将无法正确获取设备信息!**

> 设计语言：**Obsidian Aurora** · 深空玻璃 / 8px 网格 / 语义化强调色，文字版界面预览见 `docs/ui_preview.md`。

---

## 一、它能做什么

| 能力 | 说明 |
|---|---|
| 实时状态 | CPU 利用率、CPU 温度、GPU 利用率、GPU 温度、内存占用、CPU 电压、传感器电压、Explorer 状态、运行时长 |
| 悬浮窗 | 无边框分层窗口、圆角、可调不透明度、置顶、右上角吸附、可拖动（可锁定） |
| 自定义显示内容 | 「显示设置」里逐项勾选 9 个指标；支持紧凑排版、三套固定配色、0.5/1/2/5 s 刷新 |
| 随系统深浅切换 | 默认「跟随系统」：系统浅色→Glacier Paper 浅底 + 浅色图标，深色→Obsidian Aurora 深底 + 深色图标；`WM_SETTINGCHANGE` 即时响应，另有 30 帧兜底复核 |
| 双版自有图标 | 深色/浅色两枚 `.ico` 经 `windres` 编进 exe；深色版为 exe 主图标，托盘按当前外观切换 |
| 四语界面 | 简体中文 / 繁體中文 / English (UK) / English (US)，默认跟随系统语言；文案、指标标签、字体、菜单、消息框、托盘提示与版权行同步切换 |
| 版权与版本信息 | `LICENSE`（MIT 全文）、exe 的 `VS_VERSION_INFO`（公司/版权/产品/版本）、关于框版权行 |
| Explorer 守护 | 每帧检测进程与 `Shell_TrayWnd`，3 秒去抖；崩溃后**询问是否重启**，亦可设为自动重启/仅提示 |
| 快捷电源 | 重启、关机、锁定、睡眠（重启/关机/睡眠前二次确认；自动申请 `SeShutdownPrivilege`） |
| 导出实时数据 | 连续记录 CSV（每帧追加、即时 flush）、导出当前快照、打开导出目录 |
| 打开应用 | 任务管理器 / 资源管理器 / 命令提示符 / 记事本 / Windows 设置 / 自定义路径或 URL |
| 托盘 | 双击显隐悬浮窗、右键完整菜单、托盘提示实时显示 CPU/GPU/Shell 状态 |

---

## 二、快速开始

1. 用 **TDM-GCC 32 位版** 双击 `build.bat`（或按 `BUILD.md` 逐条执行编译指令）。
2. 把生成的 `AuroraMonitor.exe` 放到任意目录并运行；首次启动会在同目录生成 `aurora.ini` 与 `exports/`。
3. 悬浮窗默认吸附在工作区右上角，左键拖动，右键弹出菜单，托盘双击显示/隐藏。
4. 外观默认跟随 Windows 深浅模式；如需固定，在「显示设置」的「配色主题」里选任一套固定配色，或用右键菜单「切换配色主题」在 4 个选项（3 套配色 + 跟随系统）间循环。
5. 界面语言默认跟随系统 UI 语言；右键「语言」子菜单或「显示设置」的「界面语言」下拉可固定为四语之一。

无需安装、无需管理员权限（关机类动作由 Windows 权限策略决定）。

---

## 三、操作速查

- **左键拖动窗**：移动悬浮窗；松开即写入 `aurora.ini` 的 `PosX/PosY`（设 `<0` 恢复右上角吸附）。
- **右键窗 / 托盘图标**：完整菜单（显示设置、快捷电源、打开应用、导出、守护、置顶/锁定/紧凑/主题/语言/透明度、显示隐藏、关于、退出）。
- **显示设置**：勾选要显示的指标 → 立即按新行数重算窗口高度与圆角区域；「应用」即时生效、「确定」保存。
- **导出**：`aurora_live_YYYYMMDD_HHMMSS.csv`（连续记录）或 `aurora_snapshot_*.csv`（单帧快照），UTF-8 BOM，Excel 直接打开。

`aurora.ini` 的 `Theme=3` 表示跟随系统深浅（默认），`0/1/2` 为固定配色；`Language=4` 表示跟随系统语言（默认），`0` 简体中文、`1` 繁體中文、`2` English (UK)、`3` English (US)。CSV 列名与时间戳格式固定，不随界面语言变化。

CSV 列：`Timestamp, CPU利用率(%), CPU温度(C), GPU利用率(%), GPU温度(C), 内存利用率(%), CPU电压(V), 传感器电压(V), Explorer状态, 运行时长(s), ExplorerAlive, Recording`。不可用的指标留空，不写伪造数值。

---

## 四、目录结构

```
AuroraMonitor/
├─ LICENSE                   MIT 许可证全文与版权声明
├─ build.bat                 一键构建（18 条 g++ + 1 条 windres + 链接）
├─ res/                      双版图标与 windres 资源脚本
│  ├─ aurora.rc
│  ├─ aurora_icon.ico / aurora_icon_light.ico
│  └─ aurora_icon_512.png / aurora_icon_light_512.png
├─ BUILD.md                  构建说明、参数释义、自检与排错
├─ compile_commands.txt      全部单条编译指令清单
├─ README.md                 本文件
├─ docs/
│  ├─ ARCHITECTURE.md        分层架构、线程模型、数据流
│  ├─ UI_DESIGN.md           自有 UI 设计系统与排版规范
│  ├─ DATASOURCES.md         数据源、可用性与口径说明
│  └─ ui_preview.md          界面文字版预览
├─ selftest/                 宿主自检（Win32 桩 + 断言 + 构建脚本）
│  ├─ win32_stub.h
│  ├─ test_main.cpp
│  └─ run_selftest.py
├─ src/
│  ├─ common.h               平台开关与通用工具
│  ├─ main.cpp               WinMain 入口
│  ├─ core/                  纯逻辑层（不依赖 Win32）
│  │  ├─ encoding.h  logic.*  metrics.*  config.*  exporter.*  i18n.*
│  │  └─ application.*       编排层：消息循环 / 菜单 / 持久化
│  ├─ platform/              Win32 / 驱动接口层
│  │  ├─ win32_utils.*  wmi_compat.h  sensors.*  power.*  system_theme.*（深浅与语言检测）
│  │  └─ explorer_watch.*    tray.*
│  └─ ui/                    自有 UI 层
│     ├─ theme.*  renderer.*  overlay.*  settings.*  inputdlg.*
└─ exports/                  运行时生成 CSV（zip 内为空目录占位）
```

---

## 五、设计要点

- **自有 UI**：不套用系统主题控件绘制主界面。GDI 双缓冲自绘「深空玻璃」卡片：品牌头、语义化强调色、迷你趋势线、底部细进度条、状态栏。详见 `docs/UI_DESIGN.md`。
- **专业架构**：`core`（纯逻辑，可单测）→ `platform`（Win32/驱动适配，运行时动态绑定）→ `ui`（渲染与交互）→ `core/application`（编排）。UI 线程只做快速采样与绘制，WMI 慢速采集放在独立线程，临界区保护缓存。详见 `docs/ARCHITECTURE.md`。
- **四语字符串表**：`core/i18n.*` 一张 107 条文案 × 4 语言的表，英式/美式含真实拼写差异（`Colour/Color`、`Customise/Customize` 等），简繁按系统子语言区分。
- **诚实的数据口径**：温度/电压依赖主板与驱动是否暴露 WMI/NVML/ADL 接口；接口不可用时显示 `--.-` 并在状态栏给出诊断提示，**绝不填充猜测值**。详见 `docs/DATASOURCES.md`。

---

## 六、自检

交付前已执行 `python3 selftest/run_selftest.py`：**18 个翻译单元编译链接通过（零告警），132 项断言 0 失败，资源一致性校验通过**。该自检为宿主语法/类型/链接与纯逻辑验证，Windows 目标 exe 需按 `BUILD.md` 在 TDM-GCC 下生成。
