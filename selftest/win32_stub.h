// Aurora Monitor 自检桩：仅在 -DAURORA_SELFTEST 下使用。
// 目的：在无 Windows 环境下的 Linux/g++ 上，对全部 Win32 翻译单元执行 -fsyntax-only
// 语法与类型检查；声明签名与 MSDN / mingw-w64 头文件保持同构。
// 该头文件不参与 Windows 目标构建（build.bat / BUILD.md 不使用它）。
#pragma once
#include <cstddef>
#include <cstring>

#define WINAPI
#define CALLBACK
#define STDMETHODCALLTYPE
#define CONST const
#define TRUE 1
#define FALSE 0
#ifndef NULL
#define NULL 0
#endif
#define ZeroMemory(p,n) (memset((p), 0, (n)))
#define LOWORD(x) ((WORD)(((ULONG_PTR)(x)) & 0xFFFF))
#define MAX_PATH 260
#define INFINITE 0xFFFFFFFFu
#define INVALID_HANDLE_VALUE ((HANDLE)(long long)-1)

typedef int BOOL; typedef unsigned char BYTE; typedef unsigned short WORD;
typedef unsigned int DWORD; typedef unsigned long ULONG; typedef long LONG;
typedef unsigned int UINT; typedef int INT; typedef void* LPVOID; typedef const void* LPCVOID;
typedef void* HANDLE; typedef void* HWND; typedef void* HDC; typedef void* HINSTANCE;
typedef void* HMODULE; typedef void* HICON; typedef void* HMENU; typedef void* HBRUSH;
typedef void* HPEN; typedef void* HFONT; typedef void* HBITMAP; typedef void* HGDIOBJ;
typedef void* HRGN; typedef void* HANDLE_PTR; typedef unsigned long long UINT_PTR;
typedef unsigned long long ULONGLONG; typedef long long LONGLONG;
typedef unsigned long ULONG_PTR; typedef ULONG_PTR DWORD_PTR; typedef long LONG_PTR; typedef long INT_PTR; typedef size_t SIZE_T;
typedef unsigned char BOOLEAN; typedef void* HCURSOR;
typedef INT_PTR (WINAPI* FARPROC)(void);
typedef DWORD COLORREF; typedef unsigned long long WPARAM; typedef long long LPARAM;
typedef void* HKEY; typedef BYTE* LPBYTE;
typedef long long LRESULT; typedef long HRESULT; typedef unsigned short VARTYPE;
typedef unsigned long CIMTYPE; typedef wchar_t* BSTR; typedef wchar_t* LPWSTR;
typedef const wchar_t* LPCWSTR; typedef char* LPSTR; typedef const char* LPCSTR;
typedef unsigned short ATOM; typedef void* LPSECURITY_ATTRIBUTES;

typedef struct _GUID { unsigned long Data1; unsigned short Data2, Data3; unsigned char Data4[8]; } GUID;
typedef GUID IID; typedef GUID CLSID; typedef const IID& REFIID; typedef const CLSID& REFCLSID;

typedef struct _POINT { LONG x, y; } POINT;
typedef struct _RECT { LONG left, top, right, bottom; } RECT; typedef RECT* LPRECT;
typedef struct _SIZE { LONG cx, cy; } SIZE;
typedef struct _FILETIME { DWORD dwLowDateTime, dwHighDateTime; } FILETIME;
typedef struct _SYSTEMTIME { WORD wYear,wMonth,wDayOfWeek,wDay,wHour,wMinute,wSecond,wMilliseconds; } SYSTEMTIME;
typedef struct _MEMORYSTATUSEX { DWORD dwLength; DWORD dwMemoryLoad; ULONGLONG ullTotalPhys, ullAvailPhys, ullTotalPageFile, ullAvailPageFile, ullTotalVirtual, ullAvailVirtual, ullAvailExtendedVirtual; } MEMORYSTATUSEX;
typedef struct _PROCESSENTRY32W { DWORD dwSize; DWORD cntUsage; DWORD th32ProcessID; ULONG_PTR th32DefaultHeapID; DWORD th32ModuleID; DWORD cntThreads; DWORD th32ParentProcessID; LONG pcPriClassBase; DWORD dwFlags; wchar_t szExeFile[260]; } PROCESSENTRY32W;
typedef struct _NOTIFYICONDATAW { DWORD cbSize; HWND hWnd; UINT uID; UINT uFlags; UINT uCallbackMessage; HICON hIcon; wchar_t szTip[128]; DWORD dwState; DWORD dwStateMask; wchar_t szInfo[256]; UINT uTimeoutVersion; wchar_t szInfoTitle[64]; DWORD dwInfoFlags; GUID guidItem; HICON hBalloonIcon; } NOTIFYICONDATAW;
typedef struct _WNDCLASSEXW { UINT cbSize; UINT style; LRESULT (CALLBACK* lpfnWndProc)(HWND,UINT,WPARAM,LPARAM); int cbClsExtra, cbWndExtra; HINSTANCE hInstance; HICON hIcon, hIconSm; void* hCursor; HBRUSH hbrBackground; LPCWSTR lpszMenuName, lpszClassName; } WNDCLASSEXW;
typedef struct _MSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; } MSG; typedef MSG* LPMSG;
typedef struct _LUID { DWORD LowPart; LONG HighPart; } LUID;
typedef struct _LUID_AND_ATTRIBUTES { LUID Luid; DWORD Attributes; } LUID_AND_ATTRIBUTES;
typedef struct _TOKEN_PRIVILEGES { DWORD PrivilegeCount; LUID_AND_ATTRIBUTES Privileges[1]; } TOKEN_PRIVILEGES;
typedef struct _CRITICAL_SECTION { void* DebugInfo; LONG LockCount, RecursionCount; HANDLE OwningThread, LockSemaphore; ULONG_PTR SpinCount; } CRITICAL_SECTION;

struct VARIANT {
    VARTYPE vt; WORD wReserved1, wReserved2, wReserved3;
    union {
        LONG lVal; DWORD ulVal; INT intVal; UINT uintVal; double dblVal;
        LONGLONG llVal; ULONGLONG ullVal; BSTR bstrVal; void* pdispVal; BYTE bVal;
    };
};

struct IUnknown {
    virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) = 0;
    virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
    virtual ULONG STDMETHODCALLTYPE Release() = 0;
};

// ---- 消息 / 窗口样式 ----
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_CLOSE 0x0010
#define WM_PAINT 0x000F
#define WM_TIMER 0x0113
#define WM_COMMAND 0x0111
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_RBUTTONUP 0x0205
#define WM_MOUSEMOVE 0x0200
#define WM_CONTEXTMENU 0x007B
#define WM_CTLCOLORSTATIC 0x0138
#define WM_APP 0x8000
#define WM_USER 0x0400
#define WM_QUIT 0x0012
#define WM_LBUTTONDBLCLK 0x0203
#define PM_REMOVE 0x0001
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define FILE_ATTRIBUTE_DIRECTORY 0x00000010u
#define LOGPIXELSX 88
#define WM_SETTINGCHANGE 0x001A
#define COLOR_WINDOW 5
#define KEY_READ 0x20019
#define REG_DWORD 4
#define IMAGE_ICON 1
#define LR_DEFAULTCOLOR 0x0000
#define GetRValue(c) ((BYTE)(c))
#define GetGValue(c) ((BYTE)(((WORD)(c)) >> 8))
#define GetBValue(c) ((BYTE)((DWORD)(c) >> 16))
#define MAKEINTRESOURCEW(i) ((LPWSTR)(ULONG_PTR)((WORD)(i)))
#define IDI_AURORA_DARK 101
#define IDI_AURORA_LIGHT 102
#define HKEY_CURRENT_USER reinterpret_cast<HKEY>(static_cast<ULONG_PTR>(0x80000001UL))
#define WS_POPUP 0x80000000u
#define WS_CHILD 0x40000000u
#define WS_VISIBLE 0x10000000u
#define WS_CAPTION 0x00C00000u
#define WS_SYSMENU 0x00080000u
#define WS_BORDER 0x00800000u
#define WS_TABSTOP 0x00010000u
#define WS_EX_LAYERED 0x00080000u
#define WS_EX_TOOLWINDOW 0x00000080u
#define WS_EX_TOPMOST 0x00000008u
#define WS_EX_NOACTIVATE 0x08000000u
#define WS_EX_DLGMODALFRAME 0x00000001u
#define WS_EX_CLIENTEDGE 0x00000200u
#define SW_SHOW 5
#define SW_HIDE 0
#define SW_RESTORE 9
#define CW_USEDEFAULT ((int)0x80000000)
#define GWLP_USERDATA (-21)
#define GWL_WNDPROC (-4)
#define HWND_TOPMOST ((HWND)-1)
#define HWND_NOTOPMOST ((HWND)-2)
#define SWP_NOSIZE 0x0001
#define SWP_NOMOVE 0x0002
#define SWP_NOACTIVATE 0x0010
#define SWP_SHOWWINDOW 0x0040
#define MF_STRING 0x0000u
#define MF_POPUP 0x0010u
#define MF_SEPARATOR 0x0800u
#define MF_CHECKED 0x0008u
#define MF_UNCHECKED 0x0000u
#define MF_GRAYED 0x0001u
#define TPM_RIGHTBUTTON 0x0002u
#define TPM_LEFTALIGN 0x0000u
#define TPM_RETURNCMD 0x0100u
#define MB_OK 0x00000000u
#define MB_YESNO 0x00000004u
#define MB_ICONINFORMATION 0x00000040u
#define MB_ICONWARNING 0x00000030u
#define MB_ICONQUESTION 0x00000020u
#define IDOK 1
#define IDYES 6
#define IDCANCEL 2
#define IDNO 7
#define DT_LEFT 0x0000
#define DT_RIGHT 0x0002
#define DT_CENTER 0x0001
#define DT_VCENTER 0x0004
#define DT_SINGLELINE 0x0020
#define DT_END_ELLIPSIS 0x8000
#define DT_CALCRECT 0x0400
#define SRCCOPY 0x00CC0020u
#define TRANSPARENT 1
#define OPAQUE 2
#define PS_SOLID 0
#define FW_NORMAL 400
#define FW_BOLD 700
#define DEFAULT_CHARSET 1
#define OUT_DEFAULT_PRECIS 0
#define CLIP_DEFAULT_PRECIS 0
#define DEFAULT_QUALITY 0
#define DEFAULT_PITCH 0
#define FF_DONTCARE 0
#define ANSI_CHARSET 0
#define DEFAULT_GUI_FONT 17
#define WHITE_BRUSH 0
#define RGB(r,g,b) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)))
#define IDC_ARROW ((LPCWSTR)32512)
#define IDI_APPLICATION ((LPCWSTR)32512)
#define LWA_ALPHA 0x00000002u
#define NIM_ADD 0
#define NIM_MODIFY 1
#define NIM_DELETE 2
#define NIF_MESSAGE 1
#define NIF_ICON 2
#define NIF_TIP 4
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SPI_GETWORKAREA 0x0030
#define EWX_LOGOFF 0
#define EWX_SHUTDOWN 1
#define EWX_REBOOT 2
#define EWX_FORCE 4
#define EWX_POWEROFF 8
#define SE_SHUTDOWN_NAME L"SeShutdownPrivilege"
#define TOKEN_ADJUST_PRIVILEGES 0x0020
#define TOKEN_QUERY 0x0008
#define SE_PRIVILEGE_ENABLED 0x00000002u
#define TH32CS_SNAPPROCESS 0x00000002u
#define PROCESS_TERMINATE 1
#define PROCESS_QUERY_INFORMATION 0x0400
#define ERROR_SUCCESS 0
#define S_OK ((HRESULT)0)
#define S_FALSE ((HRESULT)1)
#define FAILED(hr) ((hr) < 0)
#define SUCCEEDED(hr) ((hr) >= 0)
#define WBEM_FLAG_FORWARD_ONLY 0x20
#define WBEM_FLAG_RETURN_IMMEDIATELY 0x10
#define WBEM_INFINITE 0xFFFFFFFFu
#define WBEM_E_FAILED 0x80041001u
#define CLSCTX_INPROC_SERVER 1
#define COINIT_APARTMENTTHREADED 0x2
#define COINIT_MULTITHREADED 0x0
#define RPC_C_AUTHN_LEVEL_DEFAULT 0
#define RPC_C_IMP_LEVEL_IMPERSONATE 3
#define EOAC_NONE 0
#define VT_I4 3
#define VT_R4 4
#define VT_R8 5
#define VT_BSTR 8
#define VT_UI4 19
#define VT_UI1 17
#define VT_EMPTY 0
#define VT_NULL 1
#define BN_CLICKED 0
#define ES_AUTOHSCROLL 0x0080
#define ES_NUMBER 0x2000
#define BS_AUTOCHECKBOX 0x0003
#define BS_DEFPUSHBUTTON 0x0001
#define BS_PUSHBUTTON 0x0000
#define CBS_DROPDOWNLIST 0x0003
#define CB_ADDSTRING 0x0143
#define CB_SETCURSEL 0x014E
#define CB_GETCURSEL 0x0147
#define BM_GETCHECK 0x00F0
#define BM_SETCHECK 0x00F1
#define BST_CHECKED 1
#define BST_UNCHECKED 0
#define EM_LIMITTEXT 0x00C5
#define WM_SETFONT 0x0030
#define SWP_NOZORDER 0x0004
#define GCLP_HBRBACKGROUND (-10)

extern "C" {
typedef LRESULT (CALLBACK* WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef DWORD (WINAPI* LPTHREAD_START_ROUTINE)(LPVOID);
typedef void (CALLBACK* TIMERPROC)(HWND, UINT, UINT_PTR, DWORD);

ATOM RegisterClassExW(const WNDCLASSEXW*);
HWND CreateWindowExW(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
LRESULT DefWindowProcW(HWND, UINT, WPARAM, LPARAM);
LRESULT SendMessageW(HWND, UINT, WPARAM, LPARAM);
BOOL PostMessageW(HWND, UINT, WPARAM, LPARAM);
BOOL GetMessageW(LPMSG, HWND, UINT, UINT);
BOOL TranslateMessage(const MSG*);
LRESULT DispatchMessageW(const MSG*);
void PostQuitMessage(int);
UINT_PTR SetTimer(HWND, UINT_PTR, UINT, TIMERPROC);
BOOL KillTimer(HWND, UINT_PTR);
BOOL InvalidateRect(HWND, const RECT*, BOOL);
BOOL GetClientRect(HWND, LPRECT);
BOOL GetWindowRect(HWND, LPRECT);
HDC GetDC(HWND);
int ReleaseDC(HWND, HDC);
HDC CreateCompatibleDC(HDC);
HBITMAP CreateCompatibleBitmap(HDC, int, int);
HGDIOBJ SelectObject(HDC, HGDIOBJ);
BOOL DeleteObject(HGDIOBJ);
BOOL DeleteDC(HDC);
BOOL BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD);
int FillRect(HDC, const RECT*, HBRUSH);
int FrameRect(HDC, const RECT*, HBRUSH);
BOOL RoundRect(HDC, int, int, int, int, int, int);
BOOL Rectangle(HDC, int, int, int, int);
BOOL Polyline(HDC, const POINT*, int);
BOOL MoveToEx(HDC, int, int, POINT*);
BOOL LineTo(HDC, int, int);
HBRUSH CreateSolidBrush(COLORREF);
HPEN CreatePen(int, int, COLORREF);
int SetBkMode(HDC, int);
COLORREF SetTextColor(HDC, COLORREF);
int DrawTextW(HDC, LPCWSTR, int, LPRECT, UINT);
HFONT CreateFontW(int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,LPCWSTR);
HGDIOBJ GetStockObject(int);
HRGN CreateRoundRectRgn(int, int, int, int, int, int);
int SetWindowRgn(HWND, HRGN, BOOL);
BOOL SetLayeredWindowAttributes(HWND, COLORREF, BYTE, DWORD);
BOOL SetWindowPos(HWND, HWND, int, int, int, int, UINT);
BOOL SetWindowTextW(HWND, LPCWSTR);
int GetWindowTextW(HWND, LPWSTR, int);
LONG GetWindowLongW(HWND, int);
LONG SetWindowLongW(HWND, int, LONG);
LONG_PTR GetWindowLongPtrW(HWND, int);
LONG_PTR SetWindowLongPtrW(HWND, int, LONG_PTR);
BOOL IsWindow(HWND);
HWND SetFocus(HWND);
BOOL ShowWindow(HWND, int);
BOOL UpdateWindow(HWND);
BOOL DestroyWindow(HWND);
void* LoadCursorW(HINSTANCE, LPCWSTR);
HICON LoadIconW(HINSTANCE, LPCWSTR);
BOOL SetForegroundWindow(HWND);
HMENU CreatePopupMenu(void);
HMENU CreateMenu(void);
BOOL DestroyMenu(HMENU);
BOOL AppendMenuW(HMENU, UINT, UINT_PTR, LPCWSTR);
BOOL InsertMenuW(HMENU, UINT, UINT, UINT_PTR, LPCWSTR);
DWORD CheckMenuItem(HMENU, UINT, UINT);
BOOL EnableMenuItem(HMENU, UINT, UINT);
BOOL TrackPopupMenu(HMENU, UINT, int, int, int, HWND, const RECT*);
int MessageBoxW(HWND, LPCWSTR, LPCWSTR, UINT);
HINSTANCE ShellExecuteW(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, int);
BOOL Shell_NotifyIconW(DWORD, NOTIFYICONDATAW*);
BOOL GetSystemTimes(FILETIME*, FILETIME*, FILETIME*);
BOOL GlobalMemoryStatusEx(MEMORYSTATUSEX*);
HANDLE CreateToolhelp32Snapshot(DWORD, DWORD);
BOOL Process32FirstW(HANDLE, PROCESSENTRY32W*);
BOOL Process32NextW(HANDLE, PROCESSENTRY32W*);
BOOL CloseHandle(HANDLE);
HANDLE OpenProcess(DWORD, BOOL, DWORD);
HWND FindWindowW(LPCWSTR, LPCWSTR);
BOOL ExitWindowsEx(UINT, DWORD);
BOOL LockWorkStation(void);
BOOL OpenProcessToken(HANDLE, DWORD, HANDLE*);
BOOL LookupPrivilegeValueW(LPCWSTR, LPCWSTR, LUID*);
BOOL AdjustTokenPrivileges(HANDLE, BOOL, TOKEN_PRIVILEGES*, DWORD, TOKEN_PRIVILEGES*, DWORD*);
HANDLE GetCurrentProcess(void);
HMODULE LoadLibraryW(LPCWSTR);
FARPROC GetProcAddress(HMODULE, LPCSTR);
BOOL FreeLibrary(HMODULE);
HRESULT CoInitializeEx(LPVOID, DWORD);
HRESULT CoInitializeSecurity(LPVOID, LONG, LPVOID, LPVOID, DWORD, DWORD, LPVOID, DWORD, LPVOID);
HRESULT CoCreateInstance(REFCLSID, IUnknown*, DWORD, REFIID, void**);
void CoUninitialize(void);
BSTR SysAllocString(const wchar_t*);
void SysFreeString(BSTR);
void VariantInit(VARIANT*);
HRESULT VariantClear(VARIANT*);
DWORD GetModuleFileNameW(HMODULE, LPWSTR, DWORD);
BOOL CreateDirectoryW(LPCWSTR, LPSECURITY_ATTRIBUTES);
void GetLocalTime(SYSTEMTIME*);
ULONGLONG GetTickCount64(void);
int GetSystemMetrics(int);
BOOL SystemParametersInfoW(UINT, UINT, LPVOID, UINT);
HANDLE CreateThread(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, DWORD*);
DWORD WaitForSingleObject(HANDLE, DWORD);
void InitializeCriticalSection(CRITICAL_SECTION*);
void EnterCriticalSection(CRITICAL_SECTION*);
void LeaveCriticalSection(CRITICAL_SECTION*);
void DeleteCriticalSection(CRITICAL_SECTION*);
void Sleep(DWORD);
DWORD GetCurrentThreadId(void);
BOOL GetExitCodeProcess(HANDLE, DWORD*);
DWORD GetFileAttributesW(LPCWSTR);
int GetDeviceCaps(HDC, int);
DWORD GetLastError(void);
HWND GetDlgItem(HWND, int);
BOOL GetCursorPos(POINT*);
HWND SetCapture(HWND);
BOOL ReleaseCapture(void);
BOOL PeekMessageW(LPMSG, HWND, UINT, UINT, UINT);
BOOL EnableWindow(HWND, BOOL);
LONG RegOpenKeyExW(HKEY, LPCWSTR, DWORD, DWORD, HKEY*);
LONG RegQueryValueExW(HKEY, LPCWSTR, DWORD*, DWORD*, LPBYTE, DWORD*);
LONG RegCloseKey(HKEY);
COLORREF GetSysColor(int);
HICON LoadImageW(HINSTANCE, LPCWSTR, UINT, int, int, UINT);
BOOL DestroyIcon(HICON);
WORD GetUserDefaultUILanguage(void);
} // extern "C"
