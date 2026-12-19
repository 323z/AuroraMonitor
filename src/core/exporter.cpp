#include "core/exporter.h"
#include "core/encoding.h"
#include <iomanip>
#include <sstream>

namespace aurora {

static std::string Num(double v, int dec) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(dec) << v;
    return os.str();
}

static std::string StampDigits(int v, int width) {
    std::ostringstream os;
    os << std::setfill('0') << std::setw(width) << v;
    return os.str();
}

std::string CsvExporter::Timestamp(const Snapshot& s) {
    return StampDigits(s.year, 4) + "-" + StampDigits(s.month, 2) + "-" + StampDigits(s.day, 2) + " " +
           StampDigits(s.hour, 2) + ":" + StampDigits(s.minute, 2) + ":" + StampDigits(s.second, 2);
}

std::string CsvExporter::Header() {
    return std::string("\xEF\xBB\xBF") +
           "Timestamp," + MetaAt(0).csvName + "," + MetaAt(1).csvName + "," +
           MetaAt(2).csvName + "," + MetaAt(3).csvName + "," + MetaAt(4).csvName + "," +
           MetaAt(5).csvName + "," + MetaAt(6).csvName + "," + MetaAt(7).csvName + "," +
           MetaAt(8).csvName + ",ExplorerAlive,Recording\n";
}

std::string CsvExporter::Row(const Snapshot& s) {
    const char* sep = ",";
    std::ostringstream os;
    os << Timestamp(s);
    for (int i = 0; i < kMetricCount; ++i) {
        os << sep;
        const MetricValue& v = s.values[i];
        if (i == static_cast<int>(MetricId::Explorer)) os << ToUtf8(v.text);
        else if (i == static_cast<int>(MetricId::Uptime)) os << Num(v.num, 0);
        else if (v.valid) os << Num(v.num, (i == 5 || i == 6) ? 3 : 1);
    }
    os << sep << (s.explorerAlive ? "1" : "0") << sep << (s.recording ? "1" : "0") << "\n";
    return os.str();
}

CsvExporter::CsvExporter() : lines_(0) {}

CsvExporter::~CsvExporter() { StopRecording(); }

void CsvExporter::SetDirectory(const std::string& dir) { dir_ = dir; }
const std::string& CsvExporter::Directory() const { return dir_; }
const std::string& CsvExporter::CurrentFile() const { return currentFile_; }
unsigned long CsvExporter::Lines() const { return lines_; }
bool CsvExporter::IsRecording() const { return out_.is_open(); }

std::string CsvExporter::MakeFileName(const char* prefix, const Snapshot& s) const {
    std::string base = dir_.empty() ? std::string(".") : dir_;
    if (base[base.size()-1] != '/' && base[base.size()-1] != '\\') base += "/";
    base += prefix;
    base += StampDigits(s.year, 4) + StampDigits(s.month, 2) + StampDigits(s.day, 2) + "_" +
            StampDigits(s.hour, 2) + StampDigits(s.minute, 2) + StampDigits(s.second, 2) + ".csv";
    return base;
}

bool CsvExporter::WriteHeader() {
    if (!out_) return false;
    out_ << Header();
    lines_ = 0;
    return true;
}

bool CsvExporter::StartRecording(const Snapshot& s) {
    StopRecording();
    currentFile_ = MakeFileName("aurora_live_", s);
    out_.open(currentFile_.c_str(), std::ios::binary | std::ios::trunc);
    if (!out_) return false;
    return WriteHeader();
}

void CsvExporter::StopRecording() {
    if (out_.is_open()) { out_.flush(); out_.close(); }
}

bool CsvExporter::Append(const Snapshot& s) {
    if (!out_.is_open()) return false;
    out_ << Row(s);
    out_.flush();
    ++lines_;
    return static_cast<bool>(out_);
}

bool CsvExporter::ExportSnapshot(const Snapshot& s) {
    std::string name = MakeFileName("aurora_snapshot_", s);
    std::ofstream f(name.c_str(), std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f << Header() << Row(s);
    return static_cast<bool>(f);
}

} // namespace aurora
