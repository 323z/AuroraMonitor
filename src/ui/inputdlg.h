// 通用输入对话框：用于「打开应用 / 自定义路径」
#pragma once
#include "common.h"

namespace aurora { namespace ui {

// 返回 true 且 out 为用户输入（已 Trim）
bool ShowInput(HINSTANCE inst, HWND owner, const wchar_t* title,
               const wchar_t* prompt, const wchar_t* initial, String& out);

} } // namespace aurora::ui
