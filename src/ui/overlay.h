// 无边框分层悬浮窗：右上角吸附 / 圆角 / 透明度 / 置顶 / 拖动 / 双缓冲绘制
#pragma once
#include "common.h"
#include "core/config.h"
#include "core/metrics.h"
#include "core/logic.h"
#include "ui/renderer.h"
#include "ui/theme.h"

namespace aurora { namespace ui {

class Overlay {
public:
    Overlay();
    ~Overlay();

    bool Create(HINSTANCE inst, WNDPROC proc, void* ctx);
    void ApplyConfig(const Config& cfg, const LayoutMetrics& lm);
    void Draw(const Snapshot& s, const Config& cfg, const HistoryBank& hist,
              const LayoutMetrics& lm, int themeIndex);
    void Show(bool visible);
    void SetHovered(bool h);
    bool Hovered() const;
    void BeginDrag(POINT cursor);
    void UpdateDrag(POINT cursor);
    void EndDrag();
    bool Dragging() const;
    void SavePosition(Config& cfg) const;
    HWND Hwnd() const;

private:
    HWND hwnd_;
    HINSTANCE inst_;
    Renderer renderer_;
    bool dragging_, hovered_;
    POINT dragOffset_, dragOrigin_;
};

} } // namespace aurora::ui
