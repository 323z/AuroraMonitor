// 悬浮窗模式自定义显示内容 + 外观 / 采样 / 守护策略设置（纯 Win32 子控件，无 .rc 资源）
#pragma once
#include "common.h"
#include "core/config.h"

namespace aurora { namespace ui {

bool ShowSettings(HINSTANCE inst, HWND owner, Config& cfg);

} } // namespace aurora::ui
