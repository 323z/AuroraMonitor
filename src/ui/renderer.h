// GDI 双缓冲渲染器：品牌头 / 指标卡片 / 进度条 / 迷你趋势线 / 状态栏
#pragma once
#include "common.h"
#include "core/config.h"
#include "core/metrics.h"
#include "ui/theme.h"

namespace aurora { namespace ui {

class Renderer {
public:
    Renderer();
    ~Renderer();
    bool Render(HDC dst, int width, int height,
                const Snapshot& s, const Config& cfg, const HistoryBank& hist,
                const LayoutMetrics& lm, const Theme& th, bool hover);

private:
    bool EnsureBuffer(HDC ref, int w, int h);
    void BuildFonts(const Theme& th, const LayoutMetrics& lm);
    void ReleaseFonts();
    void DrawHeader(HDC dc, const Snapshot& s, const LayoutMetrics& lm, const Theme& th, bool hover);
    void DrawRow(HDC dc, int index, int y, const Snapshot& s, const HistoryBank& hist,
                 const LayoutMetrics& lm, const Theme& th);
    void DrawFooter(HDC dc, const Snapshot& s, const Config& cfg,
                    const LayoutMetrics& lm, const Theme& th);

    HDC mem_; HBITMAP bmp_, oldBmp_; int w_, h_;
    HFONT fBrand_, fLabel_, fValue_, fTiny_;
};

} } // namespace aurora::ui
