#include "platform/tray.h"
#include <cwchar>
#include "core/i18n.h"

namespace aurora { namespace ui {

TrayIcon::TrayIcon() : added_(false) { ZeroMemory(&nid_, sizeof(nid_)); }

bool TrayIcon::Add(HINSTANCE inst, HWND hwnd, UINT callbackMsg) {
    ZeroMemory(&nid_, sizeof(nid_));
    nid_.cbSize = sizeof(NOTIFYICONDATAW);
    nid_.hWnd = hwnd;
    nid_.uID = 1;
    nid_.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid_.uCallbackMessage = callbackMsg;
    nid_.hIcon = LoadIconResource(inst, kIconIdDark, 16);
    if (!nid_.hIcon)
        nid_.hIcon = static_cast<HICON>(LoadIconW(inst, IDI_APPLICATION));  // 资源缺失时兜底
    wcsncpy(nid_.szTip, TR(SK::TrayTip), 127);
    nid_.szTip[127] = 0;
    added_ = Shell_NotifyIconW(NIM_ADD, &nid_) != FALSE;
    return added_;
}

void TrayIcon::Remove() {
    if (!added_) return;
    Shell_NotifyIconW(NIM_DELETE, &nid_);
    added_ = false;
}

void TrayIcon::SetTip(const wchar_t* text) {
    if (!added_ || !text) return;
    wcsncpy(nid_.szTip, text, 127);
    nid_.szTip[127] = 0;
    Shell_NotifyIconW(NIM_MODIFY, &nid_);
}

void TrayIcon::SetIcon(HICON icon) {
    if (!added_ || !icon) return;
    nid_.hIcon = icon;
    Shell_NotifyIconW(NIM_MODIFY, &nid_);
}

HICON TrayIcon::LoadIconResource(HINSTANCE inst, int resourceId, int size) {
    return static_cast<HICON>(LoadImageW(inst, MAKEINTRESOURCEW(resourceId),
                                         IMAGE_ICON, size, size, LR_DEFAULTCOLOR));
}

bool TrayIcon::Added() const { return added_; }

} } // namespace aurora::ui
