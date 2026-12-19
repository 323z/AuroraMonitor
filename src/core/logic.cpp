#include "core/logic.h"
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace aurora {

std::wstring FormatNumber(double v, int decimals) {
    if (decimals < 0) decimals = 0;
    if (decimals > 3) decimals = 3;
    std::wostringstream os;
    os << std::fixed << std::setprecision(decimals) << v;
    return os.str();
}

std::wstring FormatPercent(double v, bool valid) {
    if (!valid || v < 0) return L"--.- %";
    if (v > 100) v = 100;
    return FormatNumber(v, 1) + L" %";
}

std::wstring FormatTemp(double v, bool valid) {
    if (!valid || v <= -200) return L"--.- C";
    return FormatNumber(v, 1) + L" \x00B0" L"C";
}

std::wstring FormatVolt(double v, bool valid) {
    if (!valid || v <= 0) return L"--.-- V";
    return FormatNumber(v, 2) + L" V";
}

static std::wstring TwoDigits(unsigned long long v) {
    std::wostringstream os;
    os << std::setfill(L'0') << std::setw(2) << v;
    return os.str();
}

std::wstring FormatUptime(unsigned long long seconds) {
    unsigned long long h = seconds / 3600;
    unsigned long long m = (seconds % 3600) / 60;
    unsigned long long s = seconds % 60;
    return TwoDigits(h) + L":" + TwoDigits(m) + L":" + TwoDigits(s);
}

std::wstring FormatClock(int h, int m, int s) {
    return TwoDigits(static_cast<unsigned long long>(h)) + L":" +
           TwoDigits(static_cast<unsigned long long>(m)) + L":" +
           TwoDigits(static_cast<unsigned long long>(s));
}

std::wstring FormatBytes(unsigned long long bytes) {
    const wchar_t* units[] = {L"B", L"KB", L"MB", L"GB", L"TB"};
    double v = static_cast<double>(bytes);
    int u = 0;
    while (v >= 1024.0 && u < 4) { v /= 1024.0; ++u; }
    return FormatNumber(v, u == 0 ? 0 : 1) + L" " + units[u];
}

bool ParseBool(const std::string& s, bool def) {
    if (s.empty()) return def;
    if (s == "1" || s == "true" || s == "yes" || s == "on") return true;
    if (s == "0" || s == "false" || s == "no" || s == "off") return false;
    return def;
}

int ParseInt(const std::string& s, int def, int lo, int hi) {
    if (s.empty()) return def;
    char* end = 0;
    long v = strtol(s.c_str(), &end, 10);
    if (end == s.c_str()) return def;
    if (v < lo) return lo;
    if (v > hi) return hi;
    return static_cast<int>(v);
}

double ParseDouble(const std::string& s, double def) {
    if (s.empty()) return def;
    char* end = 0;
    double v = strtod(s.c_str(), &end);
    if (end == s.c_str()) return def;
    return v;
}

int ScaleValue(int v, int scalePct) {
    return (v * scalePct + 50) / 100;
}

LayoutMetrics ComputeLayout(const LayoutSpec& spec) {
    int sc = spec.scale;
    if (sc < 75) sc = 75;
    if (sc > 250) sc = 250;
    LayoutMetrics m;
    m.scale       = sc;
    m.pad         = ScaleValue(spec.compact ? 10 : 14, sc);
    m.headerH     = ScaleValue(spec.compact ? 40 : 52, sc);
    m.footerH     = ScaleValue(spec.compact ? 22 : 28, sc);
    m.rowH        = ScaleValue(spec.compact ? 34 : 44, sc);
    m.rowGap      = ScaleValue(spec.compact ? 4 : 6, sc);
    m.cardRadius  = ScaleValue(8, sc);
    int rows = spec.visibleRows;
    if (rows < 0) rows = 0;
    if (rows > 16) rows = 16;
    m.width = ScaleValue(spec.compact ? 232 : 268, sc);
    m.height = m.headerH + m.pad + (rows > 0 ? rows * m.rowH + (rows - 1) * m.rowGap : m.rowH)
               + m.pad + m.footerH;
    m.contentLeft  = m.pad;
    m.contentRight = m.width - m.pad;
    return m;
}

std::string JoinUtf8(const std::vector<std::string>& parts, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i) out += sep;
        out += parts[i];
    }
    return out;
}

std::vector<std::string> SplitUtf8(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == sep) { out.push_back(cur); cur.clear(); }
        else cur.push_back(s[i]);
    }
    out.push_back(cur);
    return out;
}

} // namespace aurora
