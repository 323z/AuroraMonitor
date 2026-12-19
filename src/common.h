// Aurora Monitor - 公共头：平台抽象开关 + C++11 通用工具
// 目标：TDM-GCC (x86) / -std=c++11 / 仅系统原生库
#pragma once

#if defined(AURORA_SELFTEST)
  // Linux 自检模式：由 selftest/win32_stub.h 提供同构的 Win32 声明，仅用于语法/类型检查
  #include "selftest/win32_stub.h"
#else
  #ifndef UNICODE
    #define UNICODE
  #endif
  #ifndef _UNICODE
    #define _UNICODE
  #endif
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #ifndef _WIN32_WINNT
    #define _WIN32_WINNT 0x0600   // Vista+ : GetTickCount64 / PdhAddEnglishCounterW / 分层窗口
  #endif
  #include <windows.h>
  #include <shellapi.h>
  #include <shlwapi.h>
  #include <tlhelp32.h>
  #include <commctrl.h>
#endif

#include <string>
#include <vector>
#include <deque>
#include <algorithm>
#include <cstdio>
#include <cstdarg>
#include <cwchar>
#include <fstream>
#include <sstream>
#include "core/encoding.h"

namespace aurora {

typedef std::wstring String;
typedef std::string  Utf8String;

// ---------- 字符串 / 编码 ----------
inline String Format(const wchar_t* fmt, ...) {
    wchar_t buf[512];
    va_list ap;
    va_start(ap, fmt);
#if defined(AURORA_SELFTEST)
    vswprintf(buf, 512, fmt, ap);
#else
    _vsnwprintf(buf, 511, fmt, ap);
#endif
    buf[511] = 0;
    va_end(ap);
    return String(buf);
}

inline double Clamp(double v, double lo, double hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

inline String Trim(const String& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    while (b > a && (s[b-1] == L' ' || s[b-1] == L'\t' || s[b-1] == L'\r' || s[b-1] == L'\n')) --b;
    return s.substr(a, b - a);
}

} // namespace aurora
