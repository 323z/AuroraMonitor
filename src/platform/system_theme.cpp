#include "platform/system_theme.h"

namespace aurora { namespace systheme {

static const wchar_t* kPersonalizeKey =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";

Mode Query() {
    HKEY h = NULL;
    DWORD value = 0, size = sizeof(value), type = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kPersonalizeKey, 0, KEY_READ, &h) == ERROR_SUCCESS) {
        LONG r = RegQueryValueExW(h, L"AppsUseLightTheme", NULL, &type,
                                  reinterpret_cast<LPBYTE>(&value), &size);
        RegCloseKey(h);
        if (r == ERROR_SUCCESS && type == REG_DWORD && size == sizeof(DWORD))
            return value ? Mode::Light : Mode::Dark;
    }
    // 兜底：Vista/7/8 或注册表被策略隐藏时，用窗口背景色亮度判断深浅
    COLORREF c = GetSysColor(COLOR_WINDOW);
    int lum = (static_cast<int>(GetRValue(c)) * 299 +
               static_cast<int>(GetGValue(c)) * 587 +
               static_cast<int>(GetBValue(c)) * 114) / 1000;
    return lum > 140 ? Mode::Light : Mode::Dark;
}

bool ConsumeChange() {
    static bool initialized = false;
    static Mode last = Mode::Dark;
    Mode now = Query();
    if (!initialized) { initialized = true; last = now; return false; }
    if (now == last) return false;
    last = now;
    return true;
}

int DetectLocale() {
    // 不依赖 winnls.h 的 LANG_CHINESE / LANG_ENGLISH 宏：直接用 LANGID 数值，
    // 主语言在低 10 位（0x09 = 英语，0x04 = 中文），高 6 位为子语言。
    WORD langId = GetUserDefaultUILanguage();
    WORD primary = static_cast<WORD>(langId & 0x03FF);
    if (primary == 0x04) {
        switch (langId) {
        case 0x0404:  // zh-TW
        case 0x0C04:  // zh-HK
        case 0x1404:  // zh-MO
            return 1; // 繁體中文
        default:
            return 0; // zh-CN / zh-SG 等 → 简体中文
        }
    }
    if (primary == 0x09) {
        switch (langId) {
        case 0x0809:  // en-GB
        case 0x1809:  // en-IE
        case 0x0C09:  // en-AU
        case 0x1409:  // en-NZ
        case 0x1009:  // en-CA
        case 0x2009:  // en-JM
            return 2; // English (UK)
        default:
            return 3; // en-US 及其它英语变体 → English (US)
        }
    }
    return 3;         // 其它语言界面回退到美式英语
}

} } // namespace aurora::systheme
