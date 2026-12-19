#include "ui/settings.h"
#include "core/metrics.h"
#include "core/logic.h"
#include "ui/theme.h"
#include "core/i18n.h"

namespace aurora { namespace ui {
namespace {

const UINT kIdCheckBase = 100;
const UINT kIdAlpha     = 200;
const UINT kIdRefresh   = 201;
const UINT kIdTheme     = 202;
const UINT kIdCompact   = 203;
const UINT kIdTopMost   = 204;
const UINT kIdLock      = 205;
const UINT kIdGuard     = 206;
const UINT kIdPolicy    = 207;
const UINT kIdLanguage  = 208;
const UINT kIdApply     = 3;

class SettingsDialog {
public:
    Config* cfg;
    HWND hwnd;
    bool done, accepted;
    HWND owner;
    HFONT font;

    SettingsDialog() : cfg(NULL), hwnd(NULL), done(false), accepted(false), owner(NULL), font(NULL) {}

    static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        SettingsDialog* self = reinterpret_cast<SettingsDialog*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (m == WM_CREATE || !self) {
            if (m == WM_CREATE) return DefWindowProcW(h, m, w, l);
            return DefWindowProcW(h, m, w, l);
        }
        switch (m) {
        case WM_COMMAND:
            switch (LOWORD(w)) {
            case IDOK:     self->Read(); self->accepted = true;  self->Finish(); return 0;
            case IDCANCEL: self->accepted = false; self->Finish(); return 0;
            case kIdApply: self->Read(); return 0;
            }
            return 0;
        case WM_CLOSE: self->accepted = false; self->Finish(); return 0;
        case WM_DESTROY: self->done = true; return 0;
        }
        return DefWindowProcW(h, m, w, l);
    }

    void Finish() { done = true; EnableWindow(owner, TRUE); DestroyWindow(hwnd); }
    void Read();
    HWND Make(const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, UINT id);
    bool Build(HINSTANCE inst);
    int  Run();
};

HWND SettingsDialog::Make(const wchar_t* cls, const wchar_t* text, DWORD style,
                          int x, int y, int w, int h, UINT id) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             hwnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), NULL, NULL);
    if (c && font) SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    return c;
}

void SettingsDialog::Read() {
    for (int i = 0; i < kMetricCount; ++i) {
        HWND c = GetDlgItem(hwnd, kIdCheckBase + i);
        cfg->show[i] = (SendMessageW(c, BM_GETCHECK, 0, 0) == BST_CHECKED);
    }
    wchar_t buf[32];
    GetWindowTextW(GetDlgItem(hwnd, kIdAlpha), buf, 32);
    cfg->alpha = ParseInt(ToUtf8(std::wstring(buf)), cfg->alpha, 60, 100);

    int sel = static_cast<int>(SendMessageW(GetDlgItem(hwnd, kIdRefresh), CB_GETCURSEL, 0, 0));
    const int rates[4] = {500, 1000, 2000, 5000};
    cfg->refreshMs = rates[(sel < 0 || sel > 3) ? 1 : sel];
    sel = static_cast<int>(SendMessageW(GetDlgItem(hwnd, kIdTheme), CB_GETCURSEL, 0, 0));
    cfg->themeIndex = (sel < 0 || sel >= ThemeOptionCount()) ? ThemeCount() : sel;
    sel = static_cast<int>(SendMessageW(GetDlgItem(hwnd, kIdPolicy), CB_GETCURSEL, 0, 0));
    cfg->explorerPolicy = (sel < 0 || sel > 2) ? 0 : sel;
    sel = static_cast<int>(SendMessageW(GetDlgItem(hwnd, kIdLanguage), CB_GETCURSEL, 0, 0));
    cfg->language = (sel < 0 || sel > i18n::Auto) ? i18n::Auto : sel;

    cfg->compact     = SendMessageW(GetDlgItem(hwnd, kIdCompact), BM_GETCHECK, 0, 0) == BST_CHECKED;
    cfg->alwaysOnTop = SendMessageW(GetDlgItem(hwnd, kIdTopMost), BM_GETCHECK, 0, 0) == BST_CHECKED;
    cfg->lockPosition= SendMessageW(GetDlgItem(hwnd, kIdLock), BM_GETCHECK, 0, 0) == BST_CHECKED;
    cfg->guardExplorer=SendMessageW(GetDlgItem(hwnd, kIdGuard), BM_GETCHECK, 0, 0) == BST_CHECKED;
}

static void AddComboItem(HWND c, const wchar_t* text) {
    SendMessageW(c, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
}

bool SettingsDialog::Build(HINSTANCE inst) {
    font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = &SettingsDialog::Proc;
    wc.hInstance = inst;
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    wc.hCursor = static_cast<HCURSOR>(LoadCursorW(NULL, IDC_ARROW));
    wc.lpszClassName = L"AuroraSettingsClass";
    RegisterClassExW(&wc);

    int W = 430, H = 540;
    RECT rc = {0,0,0,0};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &rc, 0);
    int x = rc.left + (rc.right - rc.left - W) / 2;
    int y = rc.top + (rc.bottom - rc.top - H) / 2;
    hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, L"AuroraSettingsClass",
                           TR(SK::TitleSettings), WS_POPUP | WS_CAPTION | WS_SYSMENU,
                           x, y, W, H, owner, NULL, inst, NULL);
    if (!hwnd) return false;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

    Make(L"STATIC", TR(SK::DisplayHint), 0, 18, 14, 390, 20, 900);
    for (int i = 0; i < kMetricCount; ++i) {
        int cx = 18 + (i % 2) * 200;
        int cy = 42 + (i / 2) * 26;
        HWND c = Make(L"BUTTON", i18n::MetricLabel(i), BS_AUTOCHECKBOX | WS_TABSTOP, cx, cy, 190, 22, kIdCheckBase + i);
        SendMessageW(c, BM_SETCHECK, cfg->show[i] ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    Make(L"STATIC", TR(SK::AppearanceGroup), 0, 18, 176, 200, 20, 901);
    Make(L"STATIC", TR(SK::OpacityRange), 0, 18, 202, 130, 20, 902);
    HWND e = Make(L"EDIT", Format(L"%d", cfg->alpha).c_str(), ES_AUTOHSCROLL | ES_NUMBER,
                  158, 200, 60, 22, kIdAlpha);
    SendMessageW(e, EM_LIMITTEXT, 3, 0);
    Make(L"STATIC", TR(SK::Refresh), 0, 240, 202, 70, 20, 903);
    HWND r = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 312, 200, 100, 120, kIdRefresh);
    AddComboItem(r, L"0.5 s"); AddComboItem(r, L"1 s"); AddComboItem(r, L"2 s"); AddComboItem(r, L"5 s");
    int ri = cfg->refreshMs <= 500 ? 0 : (cfg->refreshMs <= 1000 ? 1 : (cfg->refreshMs <= 2000 ? 2 : 3));
    SendMessageW(r, CB_SETCURSEL, ri, 0);

    Make(L"STATIC", TR(SK::Theme), 0, 18, 232, 130, 20, 904);
    HWND t = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 158, 230, 254, 120, kIdTheme);
    for (int i = 0; i < ThemeCount(); ++i) AddComboItem(t, GetTheme(i).name);
    AddComboItem(t, TR(SK::ThemeAuto));
    SendMessageW(t, CB_SETCURSEL, (cfg->themeIndex < 0 || cfg->themeIndex >= ThemeOptionCount()) ? ThemeCount() : cfg->themeIndex, 0);

    struct { UINT id; const wchar_t* text; bool on; } checks[4] = {
        {kIdCompact, TR(SK::Compact), cfg->compact != 0},
        {kIdTopMost, TR(SK::TopMost), cfg->alwaysOnTop},
        {kIdLock,    TR(SK::LockPosHint), cfg->lockPosition},
        {kIdGuard,   TR(SK::GuardToggle), cfg->guardExplorer}
    };
    for (int i = 0; i < 4; ++i) {
        HWND c = Make(L"BUTTON", checks[i].text, BS_AUTOCHECKBOX | WS_TABSTOP,
                      18 + (i % 2) * 200, 262 + (i / 2) * 26, 190, 22, checks[i].id);
        SendMessageW(c, BM_SETCHECK, checks[i].on ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    Make(L"STATIC", TR(SK::Policy), 0, 18, 320, 150, 20, 905);
    HWND p = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 158, 318, 254, 120, kIdPolicy);
    AddComboItem(p, TR(SK::PolicyAsk)); AddComboItem(p, TR(SK::PolicyAuto)); AddComboItem(p, TR(SK::PolicyNotice));
    SendMessageW(p, CB_SETCURSEL, cfg->explorerPolicy, 0);

    Make(L"STATIC", TR(SK::SensorHint), 0, 18, 352, 400, 20, 906);
    Make(L"STATIC", TR(SK::LanguageLabel), 0, 18, 378, 130, 20, 907);
    HWND lg = Make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 158, 376, 254, 120, kIdLanguage);
    for (int i = 0; i < i18n::kLocaleCount; ++i) AddComboItem(lg, i18n::LocaleName(i));
    AddComboItem(lg, i18n::LocaleName(i18n::Auto));
    SendMessageW(lg, CB_SETCURSEL,
                 (cfg->language < 0 || cfg->language > i18n::Auto) ? i18n::Auto : cfg->language, 0);
    Make(L"BUTTON", TR(SK::OK), BS_DEFPUSHBUTTON | WS_TABSTOP, 200, 440, 68, 28, IDOK);
    Make(L"BUTTON", TR(SK::Cancel), BS_PUSHBUTTON | WS_TABSTOP, 276, 440, 68, 28, IDCANCEL);
    Make(L"BUTTON", TR(SK::Apply), BS_PUSHBUTTON | WS_TABSTOP, 352, 440, 60, 28, kIdApply);
    return true;
}

int SettingsDialog::Run() {
    EnableWindow(owner, FALSE);
    ShowWindow(hwnd, SW_SHOW);
    MSG msg;
    while (!done) {
        if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { PostMessageW(NULL, WM_QUIT, 0, 0); break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        } else Sleep(10);
    }
    EnableWindow(owner, TRUE);
    return accepted ? IDOK : IDCANCEL;
}

} // anonymous

bool ShowSettings(HINSTANCE inst, HWND owner, Config& cfg) {
    SettingsDialog d;
    d.cfg = &cfg;
    d.owner = owner;
    if (!d.Build(inst)) return false;
    int r = d.Run();
    return r == IDOK;
}

} } // namespace aurora::ui
