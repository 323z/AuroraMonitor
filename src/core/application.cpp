#include "core/application.h"
#include "core/encoding.h"
#include "platform/win32_utils.h"
#include "ui/settings.h"
#include "ui/inputdlg.h"
#include "ui/theme.h"
#include "core/i18n.h"

namespace aurora {

Application::Application()
    : inst_(NULL), hwnd_(NULL), visible_(true), sysLight_(false),
      lastTheme_(0), detectedLocale_(3), iconDark_(NULL), iconLight_(NULL), tickCount_(0) {}

LRESULT CALLBACK Application::WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Application* app = reinterpret_cast<Application*>(static_cast<LONG_PTR>(GetWindowLongPtrW(h, GWLP_USERDATA)));
    if (app && app->hwnd_ == h) return app->Handle(h, m, w, l);
    return DefWindowProcW(h, m, w, l);
}

LRESULT Application::Handle(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_TIMER:
        if (w == 1) OnTimer();
        return 0;
    case WM_LBUTTONDOWN:
        if (!cfg_.lockPosition) {
            POINT p; GetCursorPos(&p);
            overlay_.BeginDrag(p);
            SetCapture(h);
        }
        return 0;
    case WM_MOUSEMOVE:
        overlay_.SetHovered(true);
        if (overlay_.Dragging()) {
            POINT p; GetCursorPos(&p);
            overlay_.UpdateDrag(p);
        }
        return 0;
    case WM_LBUTTONUP:
        if (overlay_.Dragging()) {
            overlay_.EndDrag();
            ReleaseCapture();
            overlay_.SavePosition(cfg_);
            SaveConfig();
        }
        return 0;
    case WM_RBUTTONUP:
    case WM_CONTEXTMENU: {
        POINT p; GetCursorPos(&p);
        ShowMenuAt(p);
        return 0;
    }
    case WM_COMMAND:
        OnCommand(LOWORD(w));
        return 0;
    case WM_SETTINGCHANGE:
        // Windows 切换深浅模式时会广播 "ImmersiveColorSet"；
        // 内部 ConsumeChange 去重，只有真实切换才触发重绘与托盘图标更换。
        detectedLocale_ = systheme::DetectLocale();
        if (systheme::ConsumeChange()) {
            sysLight_ = (systheme::Query() == systheme::Mode::Light);
            ApplyLanguage();
            ApplyAppearance();
        }
        return 0;
    case kTrayMessage:
        if (l == WM_RBUTTONUP) {
            POINT p; GetCursorPos(&p);
            SetForegroundWindow(h);
            ShowMenuAt(p);
        } else if (l == WM_LBUTTONDBLCLK) {
            ToggleVisible();
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

void Application::RecomputeLayout() {
    LayoutSpec sp;
    sp.scale = cfg_.scalePct;
    sp.visibleRows = cfg_.VisibleCount();
    sp.compact = cfg_.compact;
    lm_ = ComputeLayout(sp);
    overlay_.ApplyConfig(cfg_, lm_);
    if (hwnd_) {
        KillTimer(hwnd_, 1);
        SetTimer(hwnd_, 1, static_cast<UINT>(cfg_.refreshMs), NULL);
    }
}

void Application::ApplyAll() {
    watch_.Configure(cfg_.guardExplorer, cfg_.explorerPolicy);
    ApplyLanguage();
    RecomputeLayout();
    ApplyAppearance();
    SaveConfig();
}

void Application::ApplyLanguage() {
    i18n::SetLocale(i18n::ResolveLocale(cfg_.language, detectedLocale_));
    tray_.SetTip(TR(SK::TrayTip));   // 托盘提示立即刷新为当前语言
}

int Application::EffectiveTheme() const {
    return ui::ResolveTheme(cfg_.themeIndex, sysLight_);
}

void Application::ApplyAppearance() {
    lastTheme_ = EffectiveTheme();
    tray_.SetIcon(lastTheme_ == 1 ? iconLight_ : iconDark_);
    overlay_.Draw(snap_, cfg_, hist_, lm_, lastTheme_);
}

void Application::SaveConfig() { SaveFile(cfgPath_, cfg_); }

void Application::ToggleVisible() {
    visible_ = !visible_;
    overlay_.Show(visible_);
}

void Application::StartRecording() {
    if (exporter_.IsRecording()) return;
    if (!exporter_.StartRecording(snap_)) {
        MessageBoxW(hwnd_, TR(SK::ExportCreateFail),
                    TR(SK::TitleExport), MB_OK | MB_ICONWARNING);
        return;
    }
    snap_.recording = true;
}

void Application::StopRecording() {
    if (!exporter_.IsRecording()) return;
    exporter_.StopRecording();
    String msg = Format(TR(SK::ExportStopped),
                        exporter_.Lines(), FromUtf8(exporter_.CurrentFile()).c_str());
    MessageBoxW(hwnd_, msg.c_str(), TR(SK::TitleExport), MB_OK | MB_ICONINFORMATION);
    snap_.recording = false;
}

void Application::DoPower(power::Action a, HWND owner) {
    if (a != power::Action::Lock) {
        String q = Format(TR(SK::PowerConfirm), power::Name(a));
        if (MessageBoxW(owner, q.c_str(), TR(SK::TitlePower),
                        MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    }
    String err;
    if (!power::Execute(a, owner, err))
        MessageBoxW(owner, err.c_str(), TR(SK::TitlePowerFail), MB_OK | MB_ICONWARNING);
}

HMENU Application::BuildMenu() {
    HMENU root = CreatePopupMenu();
    AppendMenuW(root, MF_STRING, CmdSettings, TR(SK::MenuSettings));
    AppendMenuW(root, MF_SEPARATOR, 0, NULL);

    HMENU power = CreatePopupMenu();
    AppendMenuW(power, MF_STRING, CmdPowerReboot,   TR(SK::PowerReboot));
    AppendMenuW(power, MF_STRING, CmdPowerShutdown, TR(SK::PowerShutdown));
    AppendMenuW(power, MF_STRING, CmdPowerLock,     TR(SK::PowerLock));
    AppendMenuW(power, MF_STRING, CmdPowerSleep,    TR(SK::PowerSleep));
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(power), TR(SK::MenuPower));

    HMENU apps = CreatePopupMenu();
    AppendMenuW(apps, MF_STRING, CmdAppTaskMgr,  TR(SK::AppTaskMgr));
    AppendMenuW(apps, MF_STRING, CmdAppExplorer, TR(SK::AppExplorer));
    AppendMenuW(apps, MF_STRING, CmdAppCmd,      TR(SK::AppCmd));
    AppendMenuW(apps, MF_STRING, CmdAppNotepad,  TR(SK::AppNotepad));
    AppendMenuW(apps, MF_STRING, CmdAppSettings, TR(SK::AppWinSettings));
    AppendMenuW(apps, MF_SEPARATOR, 0, NULL);
    AppendMenuW(apps, MF_STRING, CmdAppCustom,   TR(SK::AppCustom));
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(apps), TR(SK::MenuApps));

    HMENU exp = CreatePopupMenu();
    AppendMenuW(exp, MF_STRING | (exporter_.IsRecording() ? MF_GRAYED : 0), CmdExportStart,    TR(SK::ExportStart));
    AppendMenuW(exp, MF_STRING | (exporter_.IsRecording() ? 0 : MF_GRAYED), CmdExportStop,     TR(SK::ExportStop));
    AppendMenuW(exp, MF_STRING, CmdExportSnapshot, TR(SK::ExportSnapshot));
    AppendMenuW(exp, MF_STRING, CmdExportOpenDir,  TR(SK::ExportOpenDir));
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(exp), TR(SK::MenuExport));
    AppendMenuW(root, MF_SEPARATOR, 0, NULL);

    AppendMenuW(root, MF_STRING | (cfg_.guardExplorer ? MF_CHECKED : 0), CmdGuardToggle, TR(SK::GuardToggle));
    AppendMenuW(root, MF_STRING, CmdGuardRestart, TR(SK::GuardRestart));
    AppendMenuW(root, MF_SEPARATOR, 0, NULL);
    AppendMenuW(root, MF_STRING | (cfg_.alwaysOnTop ? MF_CHECKED : 0),  CmdTopMost,      TR(SK::TopMost));
    AppendMenuW(root, MF_STRING | (cfg_.lockPosition ? MF_CHECKED : 0), CmdLockPosition, TR(SK::LockPosition));
    AppendMenuW(root, MF_STRING | (cfg_.compact ? MF_CHECKED : 0),      CmdCompact,      TR(SK::Compact));
    String themeLabel = (cfg_.themeIndex == ui::ThemeCount())
        ? Format(TR(SK::ThemeNextAuto), sysLight_ ? TR(SK::Light) : TR(SK::Dark))
        : Format(TR(SK::ThemeNext), ui::GetTheme(cfg_.themeIndex).name);
    AppendMenuW(root, MF_STRING, CmdThemeNext, themeLabel.c_str());

    HMENU lang = CreatePopupMenu();
    for (int i = 0; i < i18n::kLocaleCount; ++i)
        AppendMenuW(lang, MF_STRING | (cfg_.language == i ? MF_CHECKED : 0),
                    CmdLanguageBase + 1 + i, i18n::LocaleName(i));
    AppendMenuW(lang, MF_SEPARATOR, 0, NULL);
    AppendMenuW(lang, MF_STRING | (cfg_.language == i18n::Auto ? MF_CHECKED : 0),
                CmdLanguageAuto, i18n::LocaleName(i18n::Auto));
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(lang), TR(SK::MenuLanguage));

    HMENU alpha = CreatePopupMenu();
    AppendMenuW(alpha, MF_STRING, CmdAlpha100, L"100 %");
    AppendMenuW(alpha, MF_STRING, CmdAlpha94,  L"94 %");
    AppendMenuW(alpha, MF_STRING, CmdAlpha85,  L"85 %");
    AppendMenuW(alpha, MF_STRING, CmdAlpha70,  L"70 %");
    AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(alpha), TR(SK::Opacity));
    AppendMenuW(root, MF_SEPARATOR, 0, NULL);
    AppendMenuW(root, MF_STRING, CmdShowHide, TR(SK::ShowHide));
    AppendMenuW(root, MF_STRING, CmdAbout,    TR(SK::AboutMenu));
    AppendMenuW(root, MF_STRING, CmdExit,     TR(SK::Exit));
    return root;
}

void Application::ShowMenuAt(POINT pt) {
    HMENU menu = BuildMenu();
    SetForegroundWindow(hwnd_);
    int cmd = TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD, pt.x, pt.y, 0, hwnd_, NULL);
    DestroyMenu(menu);
    if (cmd > 0) OnCommand(static_cast<UINT>(cmd));
}

void Application::OnCommand(UINT id) {
    switch (id) {
    case CmdSettings:
        if (ui::ShowSettings(inst_, hwnd_, cfg_)) ApplyAll();
        else { LoadFile(cfgPath_, cfg_); ApplyAll(); }   // 取消则回滚到磁盘值
        return;
    case CmdPowerReboot:   DoPower(power::Action::Reboot, hwnd_); return;
    case CmdPowerShutdown: DoPower(power::Action::Shutdown, hwnd_); return;
    case CmdPowerLock:     DoPower(power::Action::Lock, hwnd_); return;
    case CmdPowerSleep:    DoPower(power::Action::Sleep, hwnd_); return;

    case CmdAppTaskMgr:  win::Launch(L"taskmgr.exe"); return;
    case CmdAppExplorer: win::Launch(L"explorer.exe"); return;
    case CmdAppCmd:      win::Launch(L"cmd.exe"); return;
    case CmdAppNotepad:  win::Launch(L"notepad.exe"); return;
    case CmdAppSettings: win::Launch(L"ms-settings:"); return;
    case CmdAppCustom: {
        String path;
        if (ui::ShowInput(inst_, hwnd_, TR(SK::TitleOpenApp),
                          TR(SK::InputPrompt), L"", path)) {
            if (!win::Launch(path))
                MessageBoxW(hwnd_, TR(SK::OpenTargetFail),
                            L"Aurora", MB_OK | MB_ICONWARNING);
        }
        return;
    }
    case CmdExportStart:    StartRecording(); return;
    case CmdExportStop:     StopRecording(); return;
    case CmdExportSnapshot:
        if (exporter_.ExportSnapshot(snap_))
            MessageBoxW(hwnd_, TR(SK::SnapshotDone), TR(SK::TitleExport),
                        MB_OK | MB_ICONINFORMATION);
        return;
    case CmdExportOpenDir: win::Launch(FromUtf8(exportDir_)); return;

    case CmdGuardToggle:
        cfg_.guardExplorer = !cfg_.guardExplorer;
        ApplyAll();
        return;
    case CmdGuardRestart:
        if (!watch_.Restart())
            MessageBoxW(hwnd_, TR(SK::RestartFailShort), L"Aurora", MB_OK | MB_ICONWARNING);
        return;
    case CmdTopMost:      cfg_.alwaysOnTop = !cfg_.alwaysOnTop;     ApplyAll(); return;
    case CmdLockPosition: cfg_.lockPosition = !cfg_.lockPosition;   ApplyAll(); return;
    case CmdCompact:      cfg_.compact = cfg_.compact ? 0 : 1;      ApplyAll(); return;
    case CmdThemeNext:    cfg_.themeIndex = (cfg_.themeIndex + 1) % ui::ThemeOptionCount(); ApplyAll(); return;
    case CmdLanguageBase + 1:
    case CmdLanguageBase + 2:
    case CmdLanguageBase + 3:
    case CmdLanguageBase + 4:
    case CmdLanguageAuto:
        cfg_.language = (id == CmdLanguageAuto) ? i18n::Auto : static_cast<int>(id - CmdLanguageBase - 1);
        ApplyAll();
        return;
    case CmdAlpha100: cfg_.alpha = 100; ApplyAll(); return;
    case CmdAlpha94:  cfg_.alpha = 94;  ApplyAll(); return;
    case CmdAlpha85:  cfg_.alpha = 85;  ApplyAll(); return;
    case CmdAlpha70:  cfg_.alpha = 70;  ApplyAll(); return;
    case CmdShowHide: ToggleVisible(); return;
    case CmdAbout: {
        String about = L"Aurora · System Pulse 1.2.0\n";
        about += TR(SK::CopyrightNotice);
        about += L"\n\n";
        about += TR(SK::AboutStack);
        about += TR(SK::AboutDesign);
        about += Format(TR(SK::AboutAppearance),
                        cfg_.themeIndex == ui::ThemeCount() ? TR(SK::FollowSystem) : ui::GetTheme(cfg_.themeIndex).name,
                        sysLight_ ? TR(SK::Light) : TR(SK::Dark));
        about += Format(TR(SK::AboutLanguage),
                        i18n::LocaleName(i18n::ResolveLocale(cfg_.language, detectedLocale_)));
        about += TR(SK::AboutSources) + sensors_.Diagnostic() + L"\n\n";
        about += TR(SK::AboutHint);
        MessageBoxW(hwnd_, about.c_str(), TR(SK::AboutMenu), MB_OK | MB_ICONINFORMATION);
        return;
    }
    case CmdExit:
        DestroyWindow(hwnd_);
        return;
    }
}

void Application::OnTimer() {
    ++tickCount_;
    // 每 30 帧轻量复核一次系统外观（覆盖未收到 WM_SETTINGCHANGE 的环境）
    if (tickCount_ % 30 == 0 && systheme::ConsumeChange()) {
        sysLight_ = (systheme::Query() == systheme::Mode::Light);
        ApplyAppearance();
    }
    sensors_.Sample(snap_);
    watch_.Tick(hwnd_, snap_);
    hist_.push(snap_);
    snap_.recording = exporter_.IsRecording();
    if (snap_.recording) exporter_.Append(snap_);

    String tip = Format(L"Aurora | CPU %s | GPU %s | %s",
                        ValueText(MetricId::CpuUsage, snap_).c_str(),
                        ValueText(MetricId::GpuUsage, snap_).c_str(),
                        snap_.explorerAlive ? TR(SK::TipShellOk) : TR(SK::TipShellDown));
    tray_.SetTip(tip.c_str());
    overlay_.Draw(snap_, cfg_, hist_, lm_, lastTheme_);
}

int Application::Run(HINSTANCE inst, int cmdShow) {
    (void)cmdShow;
    inst_ = inst;
    win::EnableDpiAwareness();

    cfgPath_ = win::ModuleDirUtf8() + "aurora.ini";
    if (!LoadFile(cfgPath_, cfg_)) {
        cfg_.SetDefaults();
        cfg_.scalePct = win::SystemScalePct();
        SaveFile(cfgPath_, cfg_);
    }
    if (cfg_.scalePct < 80) cfg_.scalePct = 100;

    win::EnsureDir(win::Join(win::ModuleDir(), L"exports"));
    exportDir_ = win::ModuleDirUtf8() + "exports";
    exporter_.SetDirectory(exportDir_);

    sensors_.Start();
    watch_.Configure(cfg_.guardExplorer, cfg_.explorerPolicy);
    if (!overlay_.Create(inst, &Application::WndProc, this)) {
        sensors_.Stop();
        MessageBoxW(NULL, TR(SK::OverlayCreateFail), L"Aurora", MB_OK | MB_ICONWARNING);
        return 1;
    }
    hwnd_ = overlay_.Hwnd();
    // 两版图标各加载一次常驻，切换时只换句柄，避免反复创建 GDI 对象
    iconDark_  = ui::TrayIcon::LoadIconResource(inst, ui::kIconIdDark, 16);
    iconLight_ = ui::TrayIcon::LoadIconResource(inst, ui::kIconIdLight, 16);
    sysLight_ = (systheme::Query() == systheme::Mode::Light);
    systheme::ConsumeChange();   // 建立变化检测基线
    detectedLocale_ = systheme::DetectLocale();
    ApplyLanguage();
    RecomputeLayout();
    tray_.Add(inst, hwnd_, kTrayMessage);
    ApplyAppearance();
    if (cfg_.recordOnStart) StartRecording();
    OnTimer();

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    KillTimer(hwnd_, 1);
    exporter_.StopRecording();
    sensors_.Stop();
    tray_.Remove();
    if (iconDark_)  DestroyIcon(iconDark_);
    if (iconLight_) DestroyIcon(iconLight_);
    SaveConfig();
    return 0;
}

} // namespace aurora
