#include "platform/explorer_watch.h"
#include "platform/win32_utils.h"
#include "core/logic.h"
#include "core/i18n.h"

namespace aurora {

ExplorerWatch::ExplorerWatch()
    : enabled_(true), policy_(0), wasAlive_(true), missingTicks_(0), prompted_(false) {}

void ExplorerWatch::Configure(bool enabled, int policy) {
    enabled_ = enabled;
    policy_ = (policy < 0 || policy > 2) ? 0 : policy;
}

bool ExplorerWatch::Probe() {
    // Shell_TrayWnd 由 explorer.exe 创建，是 shell 存活的强信号；
    // 同时校验进程表，避免"窗口存在但进程已僵死"或反之的边界情况。
    HWND tray = FindWindowW(L"Shell_TrayWnd", NULL);
    if (tray && win::IsProcessRunning(L"explorer.exe")) return true;
    return win::IsProcessRunning(L"explorer.exe");
}

bool ExplorerWatch::IsAlive() const { return wasAlive_; }
bool ExplorerWatch::Prompted() const { return prompted_; }

bool ExplorerWatch::Restart() {
    // 直接启动 explorer.exe：若 shell 已崩溃，Windows 会将其注册为桌面 shell；
    // 若只是托盘窗口异常，explorer 自身会复用已有实例。
    return win::Launch(L"explorer.exe");
}

void ExplorerWatch::Tick(HWND owner, Snapshot& s) {
    bool alive = Probe();
    s.explorerAlive = alive;
    const MetricId id = MetricId::Explorer;
    MetricValue& mv = s.values[static_cast<int>(id)];
    mv.valid = true;
    mv.text = alive ? TR(SK::ShellRunning) : TR(SK::ShellStopped);
    mv.num = alive ? 1.0 : 0.0;

    if (alive) {
        wasAlive_ = true;
        missingTicks_ = 0;
        prompted_ = false;
        return;
    }
    wasAlive_ = false;
    if (!enabled_) return;
    if (missingTicks_ < 3) { ++missingTicks_; return; }   // 3 秒去抖，兼容 explorer 正常重启
    if (prompted_) return;

    prompted_ = true;
    if (policy_ == 2) {
        MessageBoxW(owner, TR(SK::GuardNotice),
                    TR(SK::TitleStatus), MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (policy_ == 0) {
        int r = MessageBoxW(owner,
            TR(SK::GuardCrashAsk),
            TR(SK::TitleGuard), MB_YESNO | MB_ICONQUESTION);
        if (r != IDYES) return;
    }
    if (!Restart())
        MessageBoxW(owner, TR(SK::GuardRestartFail),
                    L"Aurora", MB_OK | MB_ICONWARNING);
}

} // namespace aurora
