#include "ui/overlay.h"
#include "platform/win32_utils.h"

namespace aurora { namespace ui {

Overlay::Overlay() : hwnd_(NULL), inst_(NULL), dragging_(false), hovered_(false) {
    dragOffset_.x = dragOffset_.y = 0;
    dragOrigin_.x = dragOrigin_.y = 0;
}

Overlay::~Overlay() { if (hwnd_) DestroyWindow(hwnd_); }

HWND Overlay::Hwnd() const { return hwnd_; }
bool Overlay::Hovered() const { return hovered_; }
void Overlay::SetHovered(bool h) { hovered_ = h; }
bool Overlay::Dragging() const { return dragging_; }

bool Overlay::Create(HINSTANCE inst, WNDPROC proc, void* ctx) {
    inst_ = inst;
    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = 0;
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.hCursor = static_cast<HCURSOR>(LoadCursorW(NULL, IDC_ARROW));
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"AuroraOverlayClass";
    RegisterClassExW(&wc);

    hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
                            L"AuroraOverlayClass", L"Aurora System Pulse", WS_POPUP,
                            0, 0, 268, 400, NULL, NULL, inst, ctx);
    if (!hwnd_) return false;
    SetWindowLongPtrW(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
    return true;
}

void Overlay::ApplyConfig(const Config& cfg, const LayoutMetrics& lm) {
    if (!hwnd_) return;
    int w = lm.width, h = lm.height;
    BYTE alpha = static_cast<BYTE>((cfg.alpha * 255) / 100);
    SetLayeredWindowAttributes(hwnd_, 0, alpha, LWA_ALPHA);

    POINT p;
    if (cfg.posX < 0 || cfg.posY < 0)
        p = win::WorkAreaTopRight(w, h, ScaleValue(16, lm.scale));
    else { p.x = cfg.posX; p.y = cfg.posY; }

    SetWindowPos(hwnd_, cfg.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST,
                 p.x, p.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, h + 1, lm.cardRadius + 2, lm.cardRadius + 2);
    SetWindowRgn(hwnd_, rgn, TRUE);   // 系统接管 rgn 生命周期
}

void Overlay::Draw(const Snapshot& s, const Config& cfg, const HistoryBank& hist,
                   const LayoutMetrics& lm, int themeIndex) {
    if (!hwnd_) return;
    HDC dc = GetDC(hwnd_);
    if (!dc) return;
    renderer_.Render(dc, lm.width, lm.height, s, cfg, hist, lm, GetTheme(themeIndex), hovered_);
    ReleaseDC(hwnd_, dc);
}

void Overlay::Show(bool visible) {
    if (!hwnd_) return;
    ShowWindow(hwnd_, visible ? SW_SHOW : SW_HIDE);
    if (visible) {
        SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
}

void Overlay::BeginDrag(POINT cursor) {
    if (!hwnd_) return;
    RECT r;
    GetWindowRect(hwnd_, &r);
    dragging_ = true;
    dragOrigin_.x = r.left; dragOrigin_.y = r.top;
    dragOffset_.x = cursor.x - r.left;
    dragOffset_.y = cursor.y - r.top;
    (void)dragOrigin_;
}

void Overlay::UpdateDrag(POINT cursor) {
    if (!dragging_ || !hwnd_) return;
    SetWindowPos(hwnd_, NULL, cursor.x - dragOffset_.x, cursor.y - dragOffset_.y, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void Overlay::EndDrag() { dragging_ = false; }

void Overlay::SavePosition(Config& cfg) const {
    if (!hwnd_) return;
    RECT r;
    if (GetWindowRect(hwnd_, &r)) { cfg.posX = static_cast<int>(r.left); cfg.posY = static_cast<int>(r.top); }
}

} } // namespace aurora::ui
