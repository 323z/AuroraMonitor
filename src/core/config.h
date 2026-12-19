// 配置层：UTF-8 INI，纯 C++11 fstream，不依赖 GetPrivateProfile* 的编码歧义
#pragma once
#include "core/metrics.h"
#include <string>

namespace aurora {

struct Config {
    bool show[kMetricCount];
    bool alwaysOnTop;
    bool lockPosition;
    bool guardExplorer;
    int  explorerPolicy;   // 0=询问 1=自动重启 2=仅提示
    int  alpha;            // 60..100
    int  refreshMs;        // 500..10000
    int  themeIndex;       // 0..2 固定配色；3 = 跟随系统深浅（默认）
    int  language;         // 0 简体 / 1 繁體 / 2 En-GB / 3 En-US；4 = 跟随系统语言（默认）
    int  compact;          // 0/1
    int  scalePct;         // 80..150
    int  posX, posY;       // <0 = 吸附右上角
    bool recordOnStart;

    Config();
    void SetDefaults();
    int  VisibleCount() const;
};

// INI 文本 <-> 结构（可单测）
bool LoadFromText(const std::string& text, Config& cfg);
std::string SaveToText(const Config& cfg);
bool LoadFile(const std::string& path, Config& cfg);
bool SaveFile(const std::string& path, const Config& cfg);

} // namespace aurora
