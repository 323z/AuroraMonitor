// 系统托盘图标：双击显隐、右键菜单由 Application 组织
#pragma once
#include "common.h"

namespace aurora { namespace ui {

// 与 res/aurora.rc 中的资源 ID 一一对应
static const int kIconIdDark  = 101;
static const int kIconIdLight = 102;

class TrayIcon {
public:
    TrayIcon();
    bool Add(HINSTANCE inst, HWND hwnd, UINT callbackMsg);
    void Remove();
    void SetTip(const wchar_t* text);
    void SetIcon(HICON icon);
    bool Added() const;
    // 从 exe 资源按指定尺寸加载 HICON（调用方负责 DestroyIcon）
    static HICON LoadIconResource(HINSTANCE inst, int resourceId, int size);
private:
    NOTIFYICONDATAW nid_;
    bool added_;
};

} } // namespace aurora::ui
