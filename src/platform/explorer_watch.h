// Explorer 运行状况守护：去抖检测 -> 询问/自动/提示 -> 重启 shell
#pragma once
#include "common.h"
#include "core/metrics.h"

namespace aurora {

class ExplorerWatch {
public:
    ExplorerWatch();
    void Configure(bool enabled, int policy);   // 0=询问 1=自动重启 2=仅提示
    void Tick(HWND owner, Snapshot& s);         // 每帧调用（去抖 3 秒）
    bool Restart();
    bool IsAlive() const;
    bool Prompted() const;

private:
    static bool Probe();
    bool enabled_;
    int  policy_;
    bool wasAlive_;
    int  missingTicks_;
    bool prompted_;
};

} // namespace aurora
