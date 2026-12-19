#include "ui/theme.h"

namespace aurora { namespace ui {

// 设计语言：深空玻璃 / 低噪声 / 8px 网格 / 语义化强调色
static const Theme kThemes[3] = {
    {   // 0 · Obsidian Aurora（默认）
        L"Obsidian Aurora",
        RGB(14,20,32),  RGB(20,30,48),  RGB(22,32,49),  RGB(42,58,82), RGB(38,52,74),
        RGB(230,237,247), RGB(138,160,192), RGB(34,48,68),
        RGB(94,234,212), RGB(251,191,36), RGB(167,139,250), RGB(251,146,60),
        RGB(96,165,250), RGB(251,113,133), RGB(74,222,128), RGB(148,163,184),
        L"Microsoft YaHei UI"
    },
    {   // 1 · Glacier Paper（浅色）
        L"Glacier Paper",
        RGB(242,246,252), RGB(226,235,247), RGB(255,255,255), RGB(214,224,238), RGB(196,210,230),
        RGB(28,40,58), RGB(100,118,145), RGB(222,231,242),
        RGB(13,148,136), RGB(217,119,6), RGB(124,58,237), RGB(234,88,12),
        RGB(37,99,235), RGB(225,29,72), RGB(22,163,74), RGB(100,116,139),
        L"Microsoft YaHei UI"
    },
    {   // 2 · Graphite Studio（中性）
        L"Graphite Studio",
        RGB(24,26,30), RGB(34,37,43), RGB(30,33,39), RGB(56,61,70), RGB(50,55,64),
        RGB(232,234,238), RGB(150,156,168), RGB(46,50,58),
        RGB(45,212,191), RGB(250,204,21), RGB(192,132,252), RGB(251,146,60),
        RGB(96,165,250), RGB(244,63,94), RGB(74,222,128), RGB(148,163,184),
        L"Microsoft YaHei UI"
    }
};

int ThemeCount() { return 3; }
int ThemeOptionCount() { return ThemeCount() + 1; }

int ResolveTheme(int option, bool systemLight) {
    if (option == ThemeCount()) return systemLight ? 1 : 0;  // 跟随系统：深→Obsidian，浅→Glacier
    if (option < 0 || option > ThemeCount()) return 0;
    return option;
}

const Theme& GetTheme(int index) {
    if (index < 0 || index >= ThemeCount()) index = 0;
    return kThemes[index];
}

COLORREF AccentColor(Accent a, const Theme& t) {
    switch (a) {
    case Accent::Cyan:   return t.cyan;
    case Accent::Amber:  return t.amber;
    case Accent::Violet: return t.violet;
    case Accent::Orange: return t.orange;
    case Accent::Blue:   return t.blue;
    case Accent::Rose:   return t.rose;
    case Accent::Green:  return t.green;
    case Accent::Gray:   return t.gray;
    }
    return t.cyan;
}

const wchar_t* FontFaceFor(const Theme& t) { return t.fontFace; }

} } // namespace aurora::ui
