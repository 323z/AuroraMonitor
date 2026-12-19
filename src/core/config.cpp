#include "core/config.h"
#include <fstream>
#include <sstream>
#include <vector>

namespace aurora {

static const char* kSectionDisplay = "Display";
static const char* kSectionWindow  = "Window";
static const char* kSectionGuard   = "Guard";

Config::Config() { SetDefaults(); }

void Config::SetDefaults() {
    for (int i = 0; i < kMetricCount; ++i) show[i] = true;
    show[static_cast<int>(MetricId::SensorVoltage)] = false;  // 多数主板无探针，默认不占位
    alwaysOnTop = true;
    lockPosition = false;
    guardExplorer = true;
    explorerPolicy = 0;
    alpha = 94;
    refreshMs = 1000;
    themeIndex = 3;   // 3 = 跟随系统深浅；0/1/2 为固定配色
    language = 4;     // 4 = 跟随系统语言；0..3 为固定语言
    compact = 0;
    scalePct = 100;
    posX = -1;
    posY = -1;
    recordOnStart = false;
}

int Config::VisibleCount() const {
    int n = 0;
    for (int i = 0; i < kMetricCount; ++i) if (show[i]) ++n;
    return n;
}

static std::string KeyOf(const std::string& line) {
    size_t p = line.find('=');
    return (p == std::string::npos) ? std::string() : line.substr(0, p);
}
static std::string ValOf(const std::string& line) {
    size_t p = line.find('=');
    return (p == std::string::npos) ? std::string() : line.substr(p + 1);
}

bool LoadFromText(const std::string& text, Config& cfg) {
    std::istringstream is(text);
    std::string line, section;
    while (std::getline(is, line)) {
        if (!line.empty() && line[line.size()-1] == '\r') line.erase(line.size()-1);
        std::string t;
        for (size_t i = 0; i < line.size(); ++i)
            if (line[i] != ' ' && line[i] != '\t') t += line[i];
        if (t.empty() || t[0] == ';' || t[0] == '#') continue;
        if (t[0] == '[' && t[t.size()-1] == ']') { section = t.substr(1, t.size()-2); continue; }
        std::string key = KeyOf(t), val = ValOf(t);
        if (key.empty()) continue;

        if (section == kSectionDisplay) {
            // 键名使用 ASCII 别名，避免宽字符代号（含空格）参与 INI 解析
            if (key == "CpuUsage")      cfg.show[0] = ParseBool(val, cfg.show[0]);
            else if (key == "CpuTemp")  cfg.show[1] = ParseBool(val, cfg.show[1]);
            else if (key == "GpuUsage") cfg.show[2] = ParseBool(val, cfg.show[2]);
            else if (key == "GpuTemp")  cfg.show[3] = ParseBool(val, cfg.show[3]);
            else if (key == "MemUsage") cfg.show[4] = ParseBool(val, cfg.show[4]);
            else if (key == "CpuVoltage")    cfg.show[5] = ParseBool(val, cfg.show[5]);
            else if (key == "SensorVoltage") cfg.show[6] = ParseBool(val, cfg.show[6]);
            else if (key == "Explorer")      cfg.show[7] = ParseBool(val, cfg.show[7]);
            else if (key == "Uptime")        cfg.show[8] = ParseBool(val, cfg.show[8]);
        } else if (section == kSectionWindow) {
            if (key == "AlwaysOnTop") cfg.alwaysOnTop = ParseBool(val, cfg.alwaysOnTop);
            else if (key == "LockPosition") cfg.lockPosition = ParseBool(val, cfg.lockPosition);
            else if (key == "Alpha") cfg.alpha = ParseInt(val, cfg.alpha, 60, 100);
            else if (key == "RefreshMs") cfg.refreshMs = ParseInt(val, cfg.refreshMs, 500, 10000);
            else if (key == "Theme") cfg.themeIndex = ParseInt(val, cfg.themeIndex, 0, 3);
            else if (key == "Language") cfg.language = ParseInt(val, cfg.language, 0, 4);
            else if (key == "Compact") cfg.compact = ParseInt(val, cfg.compact, 0, 1);
            else if (key == "ScalePct") cfg.scalePct = ParseInt(val, cfg.scalePct, 80, 150);
            else if (key == "PosX") cfg.posX = ParseInt(val, cfg.posX, -10000, 10000);
            else if (key == "PosY") cfg.posY = ParseInt(val, cfg.posY, -10000, 10000);
            else if (key == "RecordOnStart") cfg.recordOnStart = ParseBool(val, cfg.recordOnStart);
        } else if (section == kSectionGuard) {
            if (key == "GuardExplorer") cfg.guardExplorer = ParseBool(val, cfg.guardExplorer);
            else if (key == "ExplorerPolicy") cfg.explorerPolicy = ParseInt(val, cfg.explorerPolicy, 0, 2);
        }
    }
    return true;
}

std::string SaveToText(const Config& cfg) {
    static const char* names[kMetricCount] = {
        "CpuUsage", "CpuTemp", "GpuUsage", "GpuTemp", "MemUsage",
        "CpuVoltage", "SensorVoltage", "Explorer", "Uptime"
    };
    std::ostringstream os;
    os << "; Aurora Monitor 配置 / UTF-8\n";
    os << "[" << kSectionDisplay << "]\n";
    for (int i = 0; i < kMetricCount; ++i)
        os << names[i] << "=" << (cfg.show[i] ? "1" : "0") << "\n";
    os << "\n[" << kSectionWindow << "]\n";
    os << "AlwaysOnTop=" << (cfg.alwaysOnTop ? "1" : "0") << "\n";
    os << "LockPosition=" << (cfg.lockPosition ? "1" : "0") << "\n";
    os << "Alpha=" << cfg.alpha << "\n";
    os << "RefreshMs=" << cfg.refreshMs << "\n";
    os << "Theme=" << cfg.themeIndex << "\n";
    os << "Language=" << cfg.language << "\n";
    os << "Compact=" << cfg.compact << "\n";
    os << "ScalePct=" << cfg.scalePct << "\n";
    os << "PosX=" << cfg.posX << "\n";
    os << "PosY=" << cfg.posY << "\n";
    os << "RecordOnStart=" << (cfg.recordOnStart ? "1" : "0") << "\n";
    os << "\n[" << kSectionGuard << "]\n";
    os << "GuardExplorer=" << (cfg.guardExplorer ? "1" : "0") << "\n";
    os << "ExplorerPolicy=" << cfg.explorerPolicy << "\n";
    return os.str();
}

bool LoadFile(const std::string& path, Config& cfg) {
    std::ifstream f(path.c_str(), std::ios::binary);
    if (!f) return false;
    std::ostringstream ss; ss << f.rdbuf();
    return LoadFromText(ss.str(), cfg);
}

bool SaveFile(const std::string& path, const Config& cfg) {
    std::ofstream f(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f << SaveToText(cfg);
    return static_cast<bool>(f);
}

} // namespace aurora
