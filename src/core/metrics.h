// 指标模型：数据结构与元数据（纯 C++11，可单测）
#pragma once
#include "core/logic.h"
#include <string>

namespace aurora {

enum class MetricId {
    CpuUsage = 0,
    CpuTemp,
    GpuUsage,
    GpuTemp,
    MemUsage,
    CpuVoltage,
    SensorVoltage,
    Explorer,
    Uptime,
    Count
};

static const int kMetricCount = static_cast<int>(MetricId::Count);

enum class Accent { Cyan = 0, Amber, Violet, Orange, Blue, Rose, Green, Gray };

struct MetricMeta {
    MetricId id;
    const wchar_t* label;    // 中文标签
    const wchar_t* code;     // 英文代号（品牌排版用）
    const char*    csvName;  // CSV 列名（UTF-8）
    bool  numeric;
    double gaugeMax;         // 进度条量程
    Accent accent;
};

const MetricMeta& Meta(MetricId id);
const MetricMeta& MetaAt(int index);

struct MetricValue {
    bool valid;
    double num;
    std::wstring text;
    MetricValue() : valid(false), num(0.0) {}
};

struct Snapshot {
    unsigned long long tickMs;   // GetTickCount64
    int year, month, day, hour, minute, second;
    MetricValue values[kMetricCount];
    bool explorerAlive;
    bool recording;
    std::wstring note;           // 底部状态提示
    Snapshot();
};

// 每个指标一条 60 点历史曲线（约 1 分钟 @1s）
class HistoryBank {
public:
    void push(const Snapshot& s);
    void clear();
    const RingBuffer<double, 60>& series(MetricId id) const;
    double last(MetricId id) const;
private:
    RingBuffer<double, 60> series_[kMetricCount];
};

// 展示用文本（按指标类型选择格式化器）
std::wstring ValueText(MetricId id, const Snapshot& s);

} // namespace aurora
