#include "ui/inputdlg.h"
#include "core/i18n.h"

namespace aurora { namespace ui {
namespace {

const UINT kIdEdit = 300;

class InputDialog {
public:
    HWND hwnd, owner;
    bool done, accepted;
    HFONT font;
    String result;
    InputDialog() : hwnd(NULL), owner(NULL), done(false), accepted(false), font(NULL) {}

    static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        InputDialog* self = reinterpret_cast<InputDialog*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (!self) return DefWindowProcW(h, m, w, l);
        switch (m) {
        case WM_COMMAND:
            if (LOWORD(w) == IDOK) {
                wchar_t buf[1024];
                GetWindowTextW(GetDlgItem(h, kIdEdit), buf, 1024);
                self->result = Trim(String(buf));
                self->accepted = true;
                self->Finish();
                return 0;
            }
            if (LOWORD(w) == IDCANCEL) { self->accepted = false; self->Finish(); return 0; }
            return 0;
        case WM_CLOSE: self->accepted = false; self->Finish(); return 0;
        case WM_DESTROY: self->done = true; return 0;
        }
        return DefWindowProcW(h, m, w, l);
    }
    void Finish() { done = true; EnableWindow(owner, TRUE); DestroyWindow(hwnd); }
    HWND Make(const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, UINT id) {
        HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                                 hwnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), NULL, NULL);
        if (c && font) SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        return c;
    }
    bool Build(HINSTANCE inst, const wchar_t* title, const wchar_t* prompt, const wchar_t* initial) {
        font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        WNDCLASSEXW wc; ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc); wc.lpfnWndProc = &InputDialog::Proc; wc.hInstance = inst;
        wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
        wc.hCursor = static_cast<HCURSOR>(LoadCursorW(NULL, IDC_ARROW));
        wc.lpszClassName = L"AuroraInputClass";
        RegisterClassExW(&wc);
        int W = 420, H = 170;
        RECT rc = {0,0,0,0};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &rc, 0);
        hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, L"AuroraInputClass", title,
                               WS_POPUP | WS_CAPTION | WS_SYSMENU,
                               rc.left + (rc.right - rc.left - W)/2,
                               rc.top + (rc.bottom - rc.top - H)/2, W, H, owner, NULL, inst, NULL);
        if (!hwnd) return false;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        Make(L"STATIC", prompt, 0, 18, 16, 380, 22, 901);
        HWND e = Make(L"EDIT", initial ? initial : L"", ES_AUTOHSCROLL | WS_TABSTOP,
                      18, 44, 380, 26, kIdEdit);
        SendMessageW(e, EM_LIMITTEXT, 900, 0);
        SetFocus(e);
        Make(L"BUTTON", TR(SK::OK), BS_DEFPUSHBUTTON | WS_TABSTOP, 240, 92, 74, 28, IDOK);
        Make(L"BUTTON", TR(SK::Cancel), BS_PUSHBUTTON | WS_TABSTOP, 324, 92, 74, 28, IDCANCEL);
        return true;
    }
    bool Run() {
        EnableWindow(owner, FALSE);
        ShowWindow(hwnd, SW_SHOW);
        MSG msg;
        while (!done) {
            if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) { PostMessageW(NULL, WM_QUIT, 0, 0); break; }
                TranslateMessage(&msg); DispatchMessageW(&msg);
            } else Sleep(10);
        }
        EnableWindow(owner, TRUE);
        return accepted;
    }
};

} // anonymous

bool ShowInput(HINSTANCE inst, HWND owner, const wchar_t* title,
               const wchar_t* prompt, const wchar_t* initial, String& out) {
    InputDialog d;
    d.owner = owner;
    if (!d.Build(inst, title, prompt, initial)) return false;
    if (!d.Run()) return false;
    out = d.result;
    return !out.empty();
}

} } // namespace aurora::ui
