#include "ui/renderer.h"
#include "core/logic.h"
#include "core/i18n.h"

namespace aurora { namespace ui {

namespace {
void Fill(HDC dc, int x, int y, int w, int h, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    RECT r = {x, y, x + w, y + h};
    FillRect(dc, &r, b);
    DeleteObject(b);
}
void Text(HDC dc, HFONT f, COLORREF c, const std::wstring& t, int x, int y, int w, int h, UINT flags) {
    HFONT old = static_cast<HFONT>(SelectObject(dc, f));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, c);
    RECT r = {x, y, x + w, y + h};
    DrawTextW(dc, t.c_str(), -1, &r, flags);
    SelectObject(dc, old);
}
void Round(HDC dc, int x, int y, int w, int h, int r, COLORREF fill, COLORREF edge) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN   pn = CreatePen(PS_SOLID, 1, edge);
    HBRUSH oldB = static_cast<HBRUSH>(SelectObject(dc, br));
    HPEN   oldP = static_cast<HPEN>(SelectObject(dc, pn));
    RoundRect(dc, x, y, x + w, y + h, r, r);
    SelectObject(dc, oldB); SelectObject(dc, oldP);
    DeleteObject(br); DeleteObject(pn);
}
HFONT MakeFont(int px, int weight, const wchar_t* face) {
    return CreateFontW(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, face);
}
}

Renderer::Renderer() : mem_(NULL), bmp_(NULL), oldBmp_(NULL), w_(0), h_(0),
                       fBrand_(NULL), fLabel_(NULL), fValue_(NULL), fTiny_(NULL) {}

Renderer::~Renderer() {
    ReleaseFonts();
    if (mem_) {
        if (oldBmp_) SelectObject(mem_, oldBmp_);
        if (bmp_) DeleteObject(bmp_);
        DeleteDC(mem_);
    }
}

void Renderer::ReleaseFonts() {
    HFONT fs[4] = {fBrand_, fLabel_, fValue_, fTiny_};
    for (int i = 0; i < 4; ++i) if (fs[i]) { DeleteObject(fs[i]); }
    fBrand_ = fLabel_ = fValue_ = fTiny_ = NULL;
}

void Renderer::BuildFonts(const Theme& th, const LayoutMetrics& lm) {
    ReleaseFonts();
    (void)th;
    int s = lm.scale > 0 ? lm.scale : 100;
    // 字体按界面语言选：简体雅黑 / 繁体正黑 / 英语 Segoe UI；数值统一 Consolas
    const wchar_t* face = i18n::FontFace();
    fBrand_ = MakeFont(ScaleValue(15, s), FW_BOLD,  face);
    fLabel_ = MakeFont(ScaleValue(11, s), FW_NORMAL,face);
    fValue_ = MakeFont(ScaleValue(15, s), FW_BOLD,  L"Consolas");
    fTiny_  = MakeFont(ScaleValue(9,  s), FW_NORMAL,face);
}

bool Renderer::EnsureBuffer(HDC ref, int w, int h) {
    if (mem_ && w_ == w && h_ == h) return true;
    if (mem_) {
        if (oldBmp_) SelectObject(mem_, oldBmp_);
        if (bmp_) DeleteObject(bmp_);
        DeleteDC(mem_);
    }
    mem_ = CreateCompatibleDC(ref);
    if (!mem_) return false;
    bmp_ = CreateCompatibleBitmap(ref, w, h);
    if (!bmp_) { DeleteDC(mem_); mem_ = NULL; return false; }
    oldBmp_ = static_cast<HBITMAP>(SelectObject(mem_, bmp_));
    w_ = w; h_ = h;
    return true;
}

bool Renderer::Render(HDC dst, int width, int height,
                      const Snapshot& s, const Config& cfg, const HistoryBank& hist,
                      const LayoutMetrics& lm, const Theme& th, bool hover) {
    if (!dst || !EnsureBuffer(dst, width, height)) return false;
    HDC dc = mem_;
    BuildFonts(th, lm);

    // 背景 + 顶部微渐层（纯 GDI，无 msimg32 依赖）
    Fill(dc, 0, 0, width, height, th.bg);
    for (int i = 0; i < 12; ++i)
        Fill(dc, 0, i * (lm.headerH / 12 + 1), width, lm.headerH / 12 + 1, th.bgTop);
    Fill(dc, 0, lm.headerH, width, 1, th.border);
    DrawHeader(dc, s, lm, th, hover);

    int y = lm.headerH + lm.pad;
    int row = 0;
    for (int i = 0; i < kMetricCount; ++i) {
        if (!cfg.show[i]) continue;
        DrawRow(dc, i, y, s, hist, lm, th);
        y += lm.rowH + lm.rowGap;
        ++row;
    }
    DrawFooter(dc, s, cfg, lm, th);

    BitBlt(dst, 0, 0, width, height, dc, 0, 0, SRCCOPY);
    return true;
}

void Renderer::DrawHeader(HDC dc, const Snapshot& s, const LayoutMetrics& lm,
                          const Theme& th, bool hover) {
    int p = lm.pad;
    int dot = ScaleValue(8, lm.scale);
    // 品牌色点（圆角方块模拟）
    Round(dc, p, lm.headerH / 2 - dot / 2, dot, dot, dot / 2, th.cyan, th.cyan);
    int tx = p + dot + ScaleValue(8, lm.scale);
    Text(dc, fBrand_, th.text, L"AURORA", tx, ScaleValue(7, lm.scale),
         ScaleValue(100, lm.scale), ScaleValue(20, lm.scale), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    Text(dc, fTiny_, th.sub, L"SYSTEM PULSE", tx, ScaleValue(26, lm.scale),
         ScaleValue(120, lm.scale), ScaleValue(14, lm.scale), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    // 右侧时钟
    int cw = ScaleValue(76, lm.scale);
    Text(dc, fValue_, hover ? th.cyan : th.text, FormatClock(s.hour, s.minute, s.second),
         lm.contentRight - cw, ScaleValue(12, lm.scale), cw, ScaleValue(24, lm.scale),
         DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
}

void Renderer::DrawRow(HDC dc, int index, int y, const Snapshot& s, const HistoryBank& hist,
                       const LayoutMetrics& lm, const Theme& th) {
    const MetricMeta& meta = MetaAt(index);
    MetricId id = meta.id;
    COLORREF accent = AccentColor(meta.accent, th);
    int x = lm.contentLeft, w = lm.contentRight - lm.contentLeft, h = lm.rowH;
    int r = lm.cardRadius;

    Round(dc, x, y, w, h, r, th.card, th.cardEdge);
    Fill(dc, x + ScaleValue(6, lm.scale), y + ScaleValue(8, lm.scale),
         ScaleValue(3, lm.scale), h - ScaleValue(16, lm.scale), accent);

    int tx = x + ScaleValue(14, lm.scale);
    Text(dc, fLabel_, th.text, i18n::MetricLabel(index), tx, y + ScaleValue(5, lm.scale),
         ScaleValue(120, lm.scale), ScaleValue(18, lm.scale), DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    Text(dc, fTiny_, th.sub, meta.code, tx, y + h - ScaleValue(19, lm.scale),
         ScaleValue(120, lm.scale), ScaleValue(14, lm.scale), DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    std::wstring val = ValueText(id, s);
    int vw = ScaleValue(96, lm.scale);
    Text(dc, fValue_, s.values[index].valid ? accent : th.sub, val,
         lm.contentRight - vw - ScaleValue(10, lm.scale), y + ScaleValue(4, lm.scale),
         vw, ScaleValue(22, lm.scale), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    // 迷你趋势线（数值型指标）
    if (meta.numeric) {
        const RingBuffer<double, 60>& series = hist.series(id);
        int n = static_cast<int>(series.size());
        if (n > 1) {
            int count = n > 40 ? 40 : n;
            int sx = lm.contentRight - ScaleValue(112, lm.scale);
            int sy = y + h - ScaleValue(14, lm.scale);
            int sw = ScaleValue(66, lm.scale), sh = ScaleValue(10, lm.scale);
            double mx = series.max(); if (mx <= 0) mx = meta.gaugeMax;
            std::vector<POINT> pts(static_cast<size_t>(count));
            for (int i = 0; i < count; ++i) {
                double v = series.at(static_cast<size_t>(series.size() - count + i));
                pts[i].x = sx + (sw * i) / (count - 1);
                pts[i].y = sy + sh - static_cast<int>((v / mx) * sh);
            }
            HPEN pn = CreatePen(PS_SOLID, 1, accent);
            HPEN old = static_cast<HPEN>(SelectObject(dc, pn));
            Polyline(dc, &pts[0], count);
            SelectObject(dc, old); DeleteObject(pn);
        }
        // 底部细进度条
        double ratio = s.values[index].valid ? Clamp(s.values[index].num / meta.gaugeMax, 0.0, 1.0) : 0.0;
        int barX = tx, barW = w - ScaleValue(28, lm.scale);
        int barY = y + h - ScaleValue(6, lm.scale);
        Fill(dc, barX, barY, barW, ScaleValue(2, lm.scale), th.grid);
        if (ratio > 0)
            Fill(dc, barX, barY, static_cast<int>(barW * ratio), ScaleValue(2, lm.scale), accent);
    }
}

void Renderer::DrawFooter(HDC dc, const Snapshot& s, const Config& cfg,
                          const LayoutMetrics& lm, const Theme& th) {
    int y = lm.height - lm.footerH;
    Fill(dc, 0, y, lm.width, 1, th.border);
    COLORREF state = s.explorerAlive ? th.green : th.rose;
    int dot = ScaleValue(6, lm.scale);
    Round(dc, lm.pad, y + (lm.footerH - dot) / 2, dot, dot, dot / 2, state, state);
    String status = L"SHELL " + String(s.explorerAlive ? TR(SK::StatusOk) : TR(SK::StatusDown));
    if (s.recording) status += L"   REC \x25CF";
    if (!s.note.empty()) status += L"   " + s.note;
    Text(dc, fTiny_, th.sub, status, lm.pad + dot + ScaleValue(6, lm.scale), y,
         lm.width - lm.pad * 2 - ScaleValue(60, lm.scale), lm.footerH,
         DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    String rate = Format(L"%d.%d s", cfg.refreshMs / 1000, (cfg.refreshMs % 1000) / 100);
    Text(dc, fTiny_, th.sub, rate, lm.contentRight - ScaleValue(52, lm.scale), y,
         ScaleValue(52, lm.scale), lm.footerH, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
}

} } // namespace aurora::ui
