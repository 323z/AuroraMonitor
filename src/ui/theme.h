// 自有 UI 设计系统：三套配色 + 强调色语义 + 字体刻度
#pragma once
#include "common.h"
#include "core/metrics.h"

namespace aurora { namespace ui {

struct Theme {
    const wchar_t* name;
    COLORREF bg, bgTop, card, cardEdge, border, text, sub, grid;
    COLORREF cyan, amber, violet, orange, blue, rose, green, gray;
    const wchar_t* fontFace;
};

const Theme& GetTheme(int index);
int ThemeCount();          // 实际配色数量（3）
int ThemeOptionCount();    // 设置项数量（3 套配色 + 跟随系统 = 4）
int ResolveTheme(int option, bool systemLight);  // 3=跟随系统 → 0 深 / 1 浅
COLORREF AccentColor(Accent a, const Theme& t);
const wchar_t* FontFaceFor(const Theme& t);

} } // namespace aurora::ui
