// 实时数据导出：UTF-8 CSV（Excel 友好 BOM），纯 C++11 fstream
#pragma once
#include "core/metrics.h"
#include <fstream>
#include <string>

namespace aurora {

class CsvExporter {
public:
    CsvExporter();
    ~CsvExporter();
    void SetDirectory(const std::string& dir);
    const std::string& Directory() const;

    bool StartRecording(const Snapshot& s);   // 连续记录：每帧 Append
    void StopRecording();
    bool IsRecording() const;
    bool Append(const Snapshot& s);
    bool ExportSnapshot(const Snapshot& s);   // 一次性快照
    const std::string& CurrentFile() const;
    unsigned long Lines() const;

    static std::string Header();
    static std::string Row(const Snapshot& s);
    static std::string Timestamp(const Snapshot& s);

private:
    std::string MakeFileName(const char* prefix, const Snapshot& s) const;
    bool WriteHeader();
    std::string dir_;
    std::string currentFile_;
    std::ofstream out_;
    unsigned long lines_;
};

} // namespace aurora
