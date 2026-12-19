// Aurora Monitor · 本地化字符串表（四语：简体中文 / 繁體中文 / English (UK) / English (US)）
// 由字符串表生成器维护；纯 C++11，不含 Win32 依赖。
#pragma once

namespace aurora {

namespace SK {
enum Key {
    MenuSettings,
    MenuPower,
    PowerReboot,
    PowerShutdown,
    PowerLock,
    PowerSleep,
    AppTaskMgr,
    AppExplorer,
    AppCmd,
    AppNotepad,
    AppWinSettings,
    AppCustom,
    MenuApps,
    ExportStart,
    ExportStop,
    ExportSnapshot,
    ExportOpenDir,
    MenuExport,
    GuardToggle,
    GuardRestart,
    TopMost,
    LockPosition,
    Compact,
    ThemeNextAuto,
    ThemeNext,
    Light,
    Dark,
    Opacity,
    MenuAlpha,
    ShowHide,
    AboutMenu,
    Exit,
    MenuLanguage,
    FollowSystem,
    LanguageAuto,
    LanguageLabel,
    ExportCreateFail,
    TitleExport,
    ExportStopped,
    PowerConfirm,
    TitlePower,
    TitlePowerFail,
    TitleOpenApp,
    InputPrompt,
    OpenTargetFail,
    SnapshotDone,
    RestartFailShort,
    OverlayCreateFail,
    TitleAbout,
    AboutStack,
    AboutDesign,
    AboutAppearance,
    AboutLanguage,
    AboutSources,
    AboutHint,
    CopyrightNotice,
    TipShellOk,
    TipShellDown,
    MetricCpuUsage,
    MetricCpuTemp,
    MetricGpuUsage,
    MetricGpuTemp,
    MetricMemUsage,
    MetricCpuVoltage,
    MetricSensorVoltage,
    MetricExplorer,
    MetricUptime,
    ShellRunning,
    ShellStopped,
    GuardNotice,
    TitleStatus,
    GuardCrashAsk,
    TitleGuard,
    GuardRestartFail,
    Unknown,
    PrivilegeFail,
    ExitWindowsFail,
    LockWorkStationFail,
    SuspendUnavailable,
    SleepRefused,
    UnknownAction,
    Detecting,
    NoteAcpi,
    NoteGpuTemp,
    NoteGpuUsage,
    DiagBase,
    DiagAdl,
    DiagPdh,
    TrayTip,
    OK,
    Cancel,
    Apply,
    TitleSettings,
    DisplayHint,
    AppearanceGroup,
    OpacityRange,
    Refresh,
    Theme,
    ThemeAuto,
    LockPosHint,
    Policy,
    PolicyAsk,
    PolicyAuto,
    PolicyNotice,
    SensorHint,
    StatusOk,
    StatusDown,
    Count
};
}

namespace i18n {
enum Locale { ZhCN = 0, ZhTW = 1, EnGB = 2, EnUS = 3, Auto = 4 };
static const int kLocaleCount = 4;
void SetLocale(int locale);           // 0..3，Auto 需先经 ResolveLocale
int  CurrentLocale();
int  ResolveLocale(int option, int detected);
const wchar_t* Text(int key);
const wchar_t* LocaleName(int option);      // 0..3 自称，4 = 本地化的「跟随系统」
const wchar_t* FontFace();
const wchar_t* CopyrightNotice();
const wchar_t* MetricLabel(int index);
int  StringCount();
} // namespace i18n

inline const wchar_t* TR(int key) { return i18n::Text(key); }

} // namespace aurora
