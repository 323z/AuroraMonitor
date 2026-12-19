// Aurora Monitor 单元测试主程序（宿主运行，不调用 Win32）
#include "core/logic.h"
#include "core/metrics.h"
#include "core/config.h"
#include "core/exporter.h"
#include "core/encoding.h"
#include "ui/theme.h"
#include "platform/tray.h"
#include "platform/system_theme.h"
#include "core/i18n.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <iostream>
#include <fstream>
#include <iterator>

static int g_total = 0, g_fail = 0;
#define CHECK(cond, name) do { \
    ++g_total; \
    if (!(cond)) { ++g_fail; std::cout << "  FAIL: " << name << " (line " << __LINE__ << ")\n"; } \
} while (0)

using namespace aurora;

static void TestFormat() {
    std::cout << "[format]\n";
    CHECK(FormatNumber(3.14159, 2) == L"3.14", "FormatNumber 2 decimals");
    CHECK(FormatNumber(2.0, 0) == L"2", "FormatNumber 0 decimals");
    CHECK(FormatPercent(42.36, true) == L"42.4 %", "FormatPercent");
    CHECK(FormatPercent(120.0, true) == L"100.0 %", "FormatPercent clamp");
    CHECK(FormatPercent(0, false) == L"--.- %", "FormatPercent invalid");
    CHECK(FormatTemp(56.26, true) == L"56.3 \x00B0" L"C", "FormatTemp");
    CHECK(FormatVolt(1.234, true) == L"1.23 V", "FormatVolt");
    CHECK(FormatUptime(3661) == L"01:01:01", "FormatUptime");
    CHECK(FormatClock(9, 5, 3) == L"09:05:03", "FormatClock");
    CHECK(FormatBytes(2048) == L"2.0 KB", "FormatBytes");
    CHECK(FormatBytes(1024ULL*1024ULL*1024ULL*3ULL) == L"3.0 GB", "FormatBytes GB");
    CHECK(ParseBool("yes", false), "ParseBool yes");
    CHECK(!ParseBool("0", true), "ParseBool 0");
    CHECK(ParseBool("junk", true), "ParseBool default");
    CHECK(ParseInt("500", 100, 60, 100) == 100, "ParseInt clamp high");
    CHECK(ParseInt("abc", 100, 0, 200) == 100, "ParseInt fallback");
    CHECK(ParseDouble("1.25", 0) > 1.249 && ParseDouble("1.25", 0) < 1.251, "ParseDouble");
    CHECK(JoinUtf8(SplitUtf8("a,b,c", ','), ",") == "a,b,c", "Split/Join round trip");
    CHECK(SplitUtf8("a,,b", ',').size() == 3, "Split keeps empty");
    CHECK(ScaleValue(100, 150) == 150, "ScaleValue");
}

static void TestRing() {
    std::cout << "[ring buffer]\n";
    RingBuffer<double, 5> r;
    CHECK(r.empty() && r.capacity() == 5, "empty/capacity");
    CHECK(r.average() == 0.0, "average empty");
    for (int i = 1; i <= 8; ++i) r.push(static_cast<double>(i));
    CHECK(r.size() == 5, "bounded size");
    CHECK(r.at(0) == 4.0 && r.back() == 8.0, "FIFO eviction");
    CHECK(r.max() == 8.0, "max");
    CHECK(r.average() == 6.0, "average");
    r.clear(); CHECK(r.empty(), "clear");
}

static void TestLayout() {
    std::cout << "[layout]\n";
    LayoutSpec a = {100, 8, 0};
    LayoutMetrics m = ComputeLayout(a);
    int expected = m.headerH + m.pad + 8*m.rowH + 7*m.rowGap + m.pad + m.footerH;
    CHECK(m.height == expected, "height math");
    CHECK(m.width == 268 && m.scale == 100, "default width/scale");
    LayoutSpec b = {100, 8, 1};
    LayoutMetrics c = ComputeLayout(b);
    CHECK(c.width < m.width && c.height < m.height, "compact smaller");
    LayoutSpec d = {150, 8, 0};
    LayoutMetrics e = ComputeLayout(d);
    CHECK(e.width > m.width && e.height > m.height, "scale 150 larger");
    LayoutSpec z = {100, 0, 0};
    LayoutMetrics zz = ComputeLayout(z);
    CHECK(zz.height > zz.headerH + zz.footerH, "zero rows still has body");
    LayoutSpec big = {250, 16, 0};
    CHECK(ComputeLayout(big).height > e.height, "16 rows");
    CHECK(m.contentRight == m.width - m.pad, "contentRight");
}

static void TestTheme() {
    std::cout << "[theme]\n";
    CHECK(ui::ThemeCount() == 3, "three palettes");
    CHECK(ui::ThemeOptionCount() == 4, "four options incl. auto");
    CHECK(ui::ResolveTheme(3, false) == 0, "auto dark -> Obsidian");
    CHECK(ui::ResolveTheme(3, true) == 1, "auto light -> Glacier");
    CHECK(ui::ResolveTheme(0, true) == 0, "explicit dark keeps dark");
    CHECK(ui::ResolveTheme(1, false) == 1, "explicit light keeps light");
    CHECK(ui::ResolveTheme(2, true) == 2, "Graphite independent of system");
    CHECK(ui::ResolveTheme(-1, false) == 0 && ui::ResolveTheme(99, true) == 0, "invalid option fallback");
    CHECK(std::wstring(ui::GetTheme(3).name) == std::wstring(ui::GetTheme(0).name), "GetTheme clamps");
    CHECK(ui::AccentColor(Accent::Cyan, ui::GetTheme(0)) != ui::AccentColor(Accent::Cyan, ui::GetTheme(1)),
          "dark/light cyan differ");
    CHECK(ui::kIconIdDark == 101 && ui::kIconIdLight == 102, "icon resource ids");
}

static void TestI18n() {
    std::cout << "[i18n]\n";
    const int n = i18n::StringCount();
    CHECK(n == 107, "string table size");
    CHECK(i18n::kLocaleCount == 4, "four locales");
    std::vector<std::wstring> t[4];
    for (int loc = 0; loc < 4; ++loc) {
        i18n::SetLocale(loc);
        CHECK(i18n::CurrentLocale() == loc, "SetLocale/CurrentLocale");
        for (int k = 0; k < n; ++k) t[loc].push_back(i18n::Text(k));
    }
    int empty = 0, gbUs = 0, cnTw = 0;
    for (int k = 0; k < n; ++k) {
        for (int loc = 0; loc < 4; ++loc) if (t[loc][k].empty()) ++empty;
        if (t[2][k] != t[3][k]) ++gbUs;
        if (t[0][k] != t[1][k]) ++cnTw;
    }
    CHECK(empty == 0, "no empty string in any locale");
    CHECK(gbUs >= 8, "en-GB vs en-US spelling differences");
    CHECK(cnTw >= 40, "zh-CN vs zh-TW differences");
    CHECK(i18n::ResolveLocale(i18n::Auto, 0) == 0 &&
          i18n::ResolveLocale(i18n::Auto, 2) == 2 &&
          i18n::ResolveLocale(i18n::Auto, 99) == 0, "auto language resolve");
    CHECK(i18n::ResolveLocale(1, 3) == 1 && i18n::ResolveLocale(-5, 2) == 0,
          "fixed language independent of system");
    for (int i = 0; i <= i18n::Auto; ++i)
        CHECK(std::wstring(i18n::LocaleName(i)).size() > 0, "locale name non-empty");
    CHECK(std::wstring(i18n::LocaleName(0)) != std::wstring(i18n::LocaleName(1)), "zh names differ");
    CHECK(std::wstring(i18n::LocaleName(2)) != std::wstring(i18n::LocaleName(3)), "en names differ");
    const wchar_t* faces[4];
    for (int loc = 0; loc < 4; ++loc) { i18n::SetLocale(loc); faces[loc] = i18n::FontFace(); }
    CHECK(std::wstring(faces[0]) == L"Microsoft YaHei UI", "zh-CN font");
    CHECK(std::wstring(faces[1]) == L"Microsoft JhengHei UI", "zh-TW font");
    CHECK(std::wstring(faces[2]) == L"Segoe UI" && std::wstring(faces[3]) == L"Segoe UI", "en fonts");
    i18n::SetLocale(0);
    CHECK(std::wstring(i18n::CopyrightNotice()).find(L"323z") != std::wstring::npos &&
          std::wstring(i18n::CopyrightNotice()).find(L"元宝") != std::wstring::npos &&
          std::wstring(i18n::CopyrightNotice()).find(L"MIT") != std::wstring::npos,
          "zh-CN copyright notice");
    i18n::SetLocale(1);
    CHECK(std::wstring(i18n::CopyrightNotice()).find(L"元寶") != std::wstring::npos, "zh-TW copyright notice");
    i18n::SetLocale(2);
    std::wstring cr = i18n::CopyrightNotice();
    CHECK(cr.find(L"323z") != std::wstring::npos && cr.find(L"Yuanbao") != std::wstring::npos &&
          cr.find(L"licence") != std::wstring::npos, "en-GB copyright notice");
    i18n::SetLocale(3);
    cr = i18n::CopyrightNotice();
    CHECK(cr.find(L"MIT license") != std::wstring::npos, "en-US copyright notice");
    for (int i = 0; i < 9; ++i)
        CHECK(std::wstring(i18n::MetricLabel(i)).size() > 0, "metric label non-empty");
    CHECK(std::wstring(i18n::MetricLabel(-1)).empty() && std::wstring(i18n::MetricLabel(9)).empty(),
          "metric label bounds");
    i18n::SetLocale(0);
    CHECK(std::wstring(i18n::MetricLabel(0)) == L"CPU 利用率", "zh-CN metric label");
    i18n::SetLocale(2);
    CHECK(std::wstring(i18n::MetricLabel(0)) == L"CPU load", "en-GB metric label");
    i18n::SetLocale(0);
    CHECK(systheme::DetectLocale() == 3, "unknown system language falls back to en-US");
}

static void TestConfig() {
    std::cout << "[config]\n";
    Config c;
    CHECK(c.VisibleCount() == kMetricCount - 1, "default visible count");
    CHECK(c.alpha == 94 && c.refreshMs == 1000 && c.themeIndex == 3 && c.language == 4,
          "defaults (theme/language = follow system)");
    CHECK(!c.show[static_cast<int>(MetricId::SensorVoltage)], "sensor voltage hidden by default");
    std::string text = SaveToText(c);
    CHECK(text.find("[Display]") != std::string::npos, "section Display");
    CHECK(text.find("CpuUsage=1") != std::string::npos, "key CpuUsage");
    Config d;
    d.SetDefaults();
    d.show[0] = false; d.alpha = 72; d.refreshMs = 2000; d.themeIndex = 2;
    d.compact = 1; d.scalePct = 125; d.guardExplorer = false; d.explorerPolicy = 1; d.language = 2;
    CHECK(SaveToText(d).find("Language=2") != std::string::npos, "Language key serialized");
    CHECK(LoadFromText(SaveToText(d), c), "load ok");
    CHECK(!c.show[0] && c.alpha == 72 && c.refreshMs == 2000, "round trip 1");
    CHECK(c.themeIndex == 2 && c.compact == 1 && c.scalePct == 125 && c.language == 2, "round trip 2");
    CHECK(!c.guardExplorer && c.explorerPolicy == 1, "round trip guard");
    CHECK(c.VisibleCount() == kMetricCount - 2, "visible count after change");
    Config e; e.SetDefaults();
    CHECK(LoadFromText("[Window]\nAlpha=999\nRefreshMs=1\nScalePct=999\nTheme=3\nLanguage=99\n[Guard]\nExplorerPolicy=99\n", e), "clamp load");
    CHECK(e.alpha == 100 && e.refreshMs == 500 && e.scalePct == 150 && e.explorerPolicy == 2, "clamping");
    CHECK(e.themeIndex == 3 && e.language == 4, "theme/language auto accepted and clamped");
    Config f; f.SetDefaults(); f.themeIndex = 1;
    CHECK(LoadFromText(SaveToText(f), f) && f.themeIndex == 1, "theme round trip");
    CHECK(LoadFromText(";comment\n\n[Display]\nCpuTemp=0\n", e), "comments/blank lines");
    CHECK(!e.show[1], "comment parse");
}

static void TestMetrics() {
    std::cout << "[metrics]\n";
    CHECK(kMetricCount == 9, "metric count");
    CHECK(std::wstring(MetaAt(0).label) == L"CPU 利用率", "meta label");
    CHECK(std::string(MetaAt(0).csvName) == "CPU利用率(%)", "meta csv");
    Snapshot s;
    s.values[0].valid = true; s.values[0].num = 12.345;
    s.values[1].valid = true; s.values[1].num = 63.4;
    s.values[5].valid = true; s.values[5].num = 1.208;
    s.values[7].valid = true; s.values[7].text = L"运行中";
    CHECK(ValueText(MetricId::CpuUsage, s) == L"12.3 %", "ValueText percent");
    CHECK(ValueText(MetricId::CpuTemp, s) == L"63.4 \x00B0" L"C", "ValueText temp");
    CHECK(ValueText(MetricId::CpuVoltage, s) == L"1.21 V", "ValueText volt");
    CHECK(ValueText(MetricId::Explorer, s) == L"运行中", "ValueText text");
    CHECK(ValueText(MetricId::GpuUsage, s) == L"--.- %", "ValueText invalid");
    HistoryBank h;
    for (int i = 0; i < 70; ++i) { s.values[0].num = static_cast<double>(i); h.push(s); }
    CHECK(h.series(MetricId::CpuUsage).size() == 60, "history bounded");
    CHECK(h.last(MetricId::CpuUsage) == 69.0, "history last");
    CHECK(h.series(MetricId::CpuUsage).max() == 69.0, "history max");
    h.clear(); CHECK(h.series(MetricId::CpuUsage).empty(), "history clear");
}

static void TestEncoding() {
    std::cout << "[encoding]\n";
    std::wstring w = L"Aurora 状态 温度 \x00B0" L"C";
    std::string u = ToUtf8(w);
    CHECK(FromUtf8(u) == w, "utf8 round trip");
    CHECK(ToUtf8(L"ABC") == "ABC", "ascii");
    CHECK(FromUtf8(std::string("\xE4\xB8\xAD")) == L"\x4E2D", "utf8 chinese");
    CHECK(ToUtf8(L"\x4E2D") == std::string("\xE4\xB8\xAD"), "chinese to utf8");
}

static void TestExporter() {
    std::cout << "[csv export]\n";
    Snapshot s;
    s.year = 2026; s.month = 12; s.day = 19; s.hour = 9; s.minute = 5; s.second = 3;
    s.values[0].valid = true; s.values[0].num = 33.3;
    s.values[1].valid = true; s.values[1].num = 55.5;
    s.values[7].valid = true; s.values[7].text = L"运行中";
    s.values[8].valid = true; s.values[8].num = 3600; s.values[8].text = L"01:00:00";
    s.explorerAlive = true; s.recording = true;
    CHECK(CsvExporter::Timestamp(s) == "2026-12-19 09:05:03", "timestamp");
    std::string header = CsvExporter::Header();
    CHECK(header.size() > 3 && (unsigned char)header[0] == 0xEF, "BOM");
    CHECK(header.find("CPU利用率(%)") != std::string::npos, "header columns");
    std::string row = CsvExporter::Row(s);
    CHECK(row.find("33.3") != std::string::npos && row.find("55.5") != std::string::npos, "row values");
    CHECK(row.find("运行中") != std::string::npos, "explorer status exported as UTF-8");
    CHECK(row.find(",1,1\n") != std::string::npos, "row flags");
    std::vector<std::string> cols = SplitUtf8(row.substr(0, row.size()-1), ',');
    std::vector<std::string> hcols = SplitUtf8(header.substr(3, header.size()-4), ',');
    CHECK(cols.size() == hcols.size(), "column count matches header");

    const std::string dir = "selftest/build/exports";
    CsvExporter ex;
    ex.SetDirectory(dir);
    CHECK(ex.Directory() == dir, "set directory");
    CHECK(ex.StartRecording(s), "start recording");
    CHECK(ex.IsRecording(), "recording state");
    CHECK(ex.Append(s) && ex.Append(s), "append rows");
    CHECK(ex.Lines() == 2, "line count");
    std::string f = ex.CurrentFile();
    ex.StopRecording();
    CHECK(!ex.IsRecording(), "stop recording");
    std::ifstream in(f.c_str(), std::ios::binary);
    std::string got((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(got.find("\xEF\xBB\xBF") == 0, "file BOM");
    CHECK(SplitUtf8(got, '\n').size() == 4, "file lines header + 2 rows");
    CHECK(ex.ExportSnapshot(s), "snapshot export");
    std::cout << "  exported: " << f << "\n";
}

int main() {
    std::cout << "=== Aurora Monitor self-test ===\n";
    TestFormat();
    TestRing();
    TestLayout();
    TestTheme();
    TestI18n();
    TestConfig();
    TestMetrics();
    TestEncoding();
    TestExporter();
    std::cout << "=== " << g_total << " checks, " << g_fail << " failures ===\n";
    return g_fail ? 1 : 0;
}
