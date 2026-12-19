#include "platform/win32_utils.h"
#include "core/encoding.h"

namespace aurora { namespace win {

String ModuleDir() {
    wchar_t buf[MAX_PATH + 1];
    DWORD n = GetModuleFileNameW(NULL, buf, MAX_PATH);
    if (n == 0) return L".\\";
    String s(buf, n);
    size_t p = s.find_last_of(L"\\/");
    if (p == String::npos) return L".\\";
    return s.substr(0, p + 1);
}

std::string ModuleDirUtf8() { return ToUtf8(ModuleDir()); }

String Join(const String& dir, const wchar_t* child) {
    String s = dir;
    if (!s.empty() && s[s.size()-1] != L'\\' && s[s.size()-1] != L'/') s += L"\\";
    s += child;
    return s;
}

bool EnsureDir(const String& path) {
    if (path.empty()) return false;
    CreateDirectoryW(path.c_str(), NULL);
    DWORD a = GetFileAttributesW(path.c_str());
    return (a != INVALID_FILE_ATTRIBUTES) && ((a & FILE_ATTRIBUTE_DIRECTORY) != 0);
}

void EnableDpiAwareness() {
    typedef BOOL (WINAPI* SetProcessDPIAwareFn)(void);
    HMODULE h = LoadLibraryW(L"user32.dll");
    if (!h) return;
    SetProcessDPIAwareFn fn = ResolveProc<SetProcessDPIAwareFn>(h, "SetProcessDPIAware");
    if (fn) fn();
    FreeLibrary(h);
}

int SystemScalePct() {
    HDC dc = GetDC(NULL);
    if (!dc) return 100;
    int dpi = GetDeviceCaps(dc, LOGPIXELSX);
    ReleaseDC(NULL, dc);
    if (dpi <= 0) return 100;
    int pct = (dpi * 100) / 96;
    return pct < 80 ? 80 : (pct > 150 ? 150 : pct);
}

POINT WorkAreaTopRight(int width, int height, int margin) {
    RECT rc = {0, 0, 0, 0};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &rc, 0)) {
        rc.right = GetSystemMetrics(SM_CXSCREEN);
        rc.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    POINT p;
    p.x = rc.right - width - margin;
    p.y = rc.top + margin;
    if (p.x < rc.left) p.x = rc.left;
    (void)height;
    return p;
}

bool IsProcessRunning(const wchar_t* exeName) { return FindProcessId(exeName) != 0; }

// 进程名均为 ASCII，自写比较避免 _wcsicmp 在各 MinGW CRT 实现上的差异
static bool EqualsNoCase(const wchar_t* a, const wchar_t* b) {
    for (; *a && *b; ++a, ++b) {
        wchar_t x = *a, y = *b;
        if (x >= L'A' && x <= L'Z') x = static_cast<wchar_t>(x - L'A' + L'a');
        if (y >= L'A' && y <= L'Z') y = static_cast<wchar_t>(y - L'A' + L'a');
        if (x != y) return false;
    }
    return *a == 0 && *b == 0;
}

DWORD FindProcessId(const wchar_t* exeName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe;
    ZeroMemory(&pe, sizeof(pe));
    pe.dwSize = sizeof(pe);
    DWORD found = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (EqualsNoCase(pe.szExeFile, exeName)) { found = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

bool Launch(const String& file, const String& params, const wchar_t* verb) {
    HINSTANCE r = ShellExecuteW(NULL, verb, file.c_str(),
                                params.empty() ? NULL : params.c_str(), NULL, SW_SHOW);
    return reinterpret_cast<INT_PTR>(r) > 32;
}

bool EnableShutdownPrivilege() {
    HANDLE token = NULL;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token))
        return false;
    LUID luid;
    if (!LookupPrivilegeValueW(NULL, SE_SHUTDOWN_NAME, &luid)) { CloseHandle(token); return false; }
    TOKEN_PRIVILEGES tp;
    ZeroMemory(&tp, sizeof(tp));
    tp.PrivilegeCount = 1;
    tp.Privileges[0].Luid = luid;
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    BOOL ok = AdjustTokenPrivileges(token, FALSE, &tp, sizeof(tp), NULL, NULL);
    DWORD err = GetLastError();
    CloseHandle(token);
    return ok && err == ERROR_SUCCESS;
}

unsigned long long FileTimeToU64(const FILETIME& ft) {
    return (static_cast<unsigned long long>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
}

void StampLocalTime(Snapshot& s) {
    s.tickMs = static_cast<unsigned long long>(GetTickCount64());
    SYSTEMTIME st;
    GetLocalTime(&st);
    s.year = st.wYear; s.month = st.wMonth; s.day = st.wDay;
    s.hour = st.wHour; s.minute = st.wMinute; s.second = st.wSecond;
}

void* LoadProc(const wchar_t* dll, const char* proc) {
    HMODULE h = LoadLibraryW(dll);
    if (!h) return NULL;
    void* p = reinterpret_cast<void*>(GetProcAddress(h, proc));
    if (!p) FreeLibrary(h);
    return p;   // 进程生命周期内常驻；特意不 FreeLibrary，避免函数指针悬空
}

} } // namespace aurora::win
