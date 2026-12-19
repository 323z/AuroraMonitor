// 快捷电源动作（系统原生 API + powrprof 动态绑定）
#pragma once
#include "common.h"
#include <string>

namespace aurora { namespace power {

enum class Action { Reboot = 0, Shutdown, Lock, Sleep };
const wchar_t* Name(Action a);
bool Execute(Action a, HWND owner, String& err);   // 失败文字写入 err

} } // namespace aurora::power
