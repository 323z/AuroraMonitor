// 应用编排层：消息循环 / 定时器 / 菜单命令 / 配置持久化 / 模块装配
#pragma once
#include "common.h"
#include "core/config.h"
#include "core/metrics.h"
#include "core/exporter.h"
#include "core/logic.h"
#include "platform/sensors.h"
#include "platform/explorer_watch.h"
#include "platform/tray.h"
#include "platform/power.h"
#include "platform/system_theme.h"
#include "ui/overlay.h"

namespace aurora {

// 菜单命令 ID（集中定义，便于扩展与文档对照）
enum CommandId {
    CmdSettings        = 4001,
    CmdPowerReboot     = 4101,
    CmdPowerShutdown   = 4102,
    CmdPowerLock       = 4103,
    CmdPowerSleep      = 4104,
    CmdAppTaskMgr      = 4201,
    CmdAppExplorer     = 4202,
    CmdAppCmd          = 4203,
    CmdAppNotepad      = 4204,
    CmdAppSettings     = 4205,
    CmdAppCustom       = 4206,
    CmdExportStart     = 4301,
    CmdExportStop      = 4302,
    CmdExportSnapshot  = 4303,
    CmdExportOpenDir   = 4304,
    CmdGuardToggle     = 4401,
    CmdGuardRestart    = 4402,
    CmdTopMost         = 4501,
    CmdLockPosition    = 4502,
    CmdCompact         = 4503,
    CmdThemeNext       = 4504,
    CmdAlpha100        = 4511,
    CmdAlpha94         = 4512,
    CmdAlpha85         = 4513,
    CmdAlpha70         = 4514,
    CmdShowHide        = 4601,
    CmdAbout           = 4602,
    CmdExit            = 4603,
    CmdLanguageBase    = 4700,   // 4701..4704 固定语言，4705 跟随系统
    CmdLanguageAuto    = 4705
};

class Application {
public:
    Application();
    int Run(HINSTANCE inst, int cmdShow);

private:
    static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l);
    LRESULT Handle(HWND h, UINT m, WPARAM w, LPARAM l);
    void OnTimer();
    void OnCommand(UINT id);
    void RecomputeLayout();
    void ApplyAll();
    void ApplyAppearance();              // 只重绘 + 换托盘图标，不写配置
    void ApplyLanguage();                // 按配置/系统语言设置当前文案
    int  EffectiveTheme() const;
    void SaveConfig();
    HMENU BuildMenu();
    void ShowMenuAt(POINT pt);
    void ToggleVisible();
    void StartRecording();
    void StopRecording();
    void DoPower(power::Action a, HWND owner);

    HINSTANCE inst_;
    HWND hwnd_;
    Config cfg_;
    Snapshot snap_;
    HistoryBank hist_;
    SensorHub sensors_;
    ExplorerWatch watch_;
    CsvExporter exporter_;
    ui::Overlay overlay_;
    ui::TrayIcon tray_;
    LayoutMetrics lm_;
    std::string cfgPath_;
    std::string exportDir_;
    bool visible_;
    bool sysLight_;
    int  lastTheme_;
    int  detectedLocale_;
    HICON iconDark_, iconLight_;
    unsigned long tickCount_;
    static const UINT kTrayMessage = WM_APP + 1;
};

} // namespace aurora
