// 平台工具：路径、进程、权限、DPI、时间、启动（仅 Win32 原生 API）
#pragma once
#include "common.h"
#include "core/metrics.h"
#include <string>

namespace aurora { namespace win {

String ModuleDir();                    // exe 所在目录，含尾部反斜杠
std::string ModuleDirUtf8();
bool EnsureDir(const String& path);
String Join(const String& dir, const wchar_t* child);

void EnableDpiAwareness();
int  SystemScalePct();                 // 依据 DPI 的缩放建议
POINT WorkAreaTopRight(int width, int height, int margin);

bool IsProcessRunning(const wchar_t* exeName);
DWORD FindProcessId(const wchar_t* exeName);
bool Launch(const String& file, const String& params = String(), const wchar_t* verb = L"open");

bool EnableShutdownPrivilege();
unsigned long long FileTimeToU64(const FILETIME& ft);
void StampLocalTime(Snapshot& s);      // 填充 tickMs + 年月日时分秒

// 动态加载辅助：避免链接可能为编译器所缺的导入库
void* LoadProc(const wchar_t* dll, const char* proc);

// GetProcAddress 返回 FARPROC（INT_PTR(*)()），直接 reinterpret_cast 到具体函数
// 指针类型会被 GCC 的 -Wcast-function-type 判为不兼容转换。先经 void* 中转，
// 是 Win32 动态绑定的惯用写法，且在 32/64 位 MinGW 下均无告警。
template <typename Fn>
Fn ResolveProc(HMODULE lib, const char* name) {
    return reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(lib, name)));
}

} } // namespace aurora::win
