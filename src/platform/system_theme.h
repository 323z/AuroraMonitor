// 系统深浅外观检测（Windows 10+ 注册表 + 经典系统色兜底）
#pragma once
#include "common.h"

namespace aurora { namespace systheme {

enum class Mode { Dark = 0, Light = 1 };

// 读取 HKCU\...\Themes\Personalize\AppsUseLightTheme；
// 老系统/读取失败时按 COLOR_WINDOW 亮度判断。
Mode Query();

// 供 WM_SETTINGCHANGE("ImmersiveColorSet") 触发后的轻量复核：
// 与上次内部缓存比较，变化返回 true 并更新缓存。
bool ConsumeChange();

// 系统 UI 语言 → 本地化编号（与 core/i18n.h 的 Locale 一致）：
// 0 简体中文 / 1 繁體中文 / 2 English (UK) / 3 English (US)。
// 依据 GetUserDefaultUILanguage 的 LANGID：中文按子语言区分简繁，
// 英语按子语言区分英美，其余语言回退到 3（美式英语）。
int DetectLocale();

} } // namespace aurora::systheme
