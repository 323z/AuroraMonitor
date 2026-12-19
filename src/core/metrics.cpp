#include "core/metrics.h"

namespace aurora {

static const MetricMeta kMeta[kMetricCount] = {
    { MetricId::CpuUsage,      L"CPU 利用率",   L"CPU LOAD",   "CPU利用率(%)",      true,  100.0, Accent::Cyan   },
    { MetricId::CpuTemp,       L"CPU 温度",     L"CPU TEMP",   "CPU温度(C)",        true,  100.0, Accent::Orange },
    { MetricId::GpuUsage,      L"GPU 利用率",   L"GPU LOAD",   "GPU利用率(%)",      true,  100.0, Accent::Violet },
    { MetricId::GpuTemp,       L"GPU 温度",     L"GPU TEMP",   "GPU温度(C)",        true,  100.0, Accent::Amber  },
    { MetricId::MemUsage,      L"内存占用",     L"MEMORY",     "内存利用率(%)",     true,  100.0, Accent::Blue   },
    { MetricId::CpuVoltage,    L"CPU 电压",     L"VCORE",      "CPU电压(V)",        true,   2.0,  Accent::Green  },
    { MetricId::SensorVoltage, L"传感器电压",   L"SENSOR V",   "传感器电压(V)",     true,  15.0, Accent::Green  },
    { MetricId::Explorer,      L"Explorer",     L"SHELL",      "Explorer状态",      false,   1.0, Accent::Rose   },
    { MetricId::Uptime,        L"运行时长",     L"UPTIME",     "运行时长(s)",       false,   1.0, Accent::Gray   }
};

const MetricMeta& Meta(MetricId id) {
    int i = static_cast<int>(id);
    if (i < 0 || i >= kMetricCount) i = 0;
    return kMeta[i];
}

const MetricMeta& MetaAt(int index) {
    if (index < 0 || index >= kMetricCount) index = 0;
    return kMeta[index];
}

Snapshot::Snapshot()
    : tickMs(0), year(2026), month(1), day(1), hour(0), minute(0), second(0),
      explorerAlive(true), recording(false) {}

void HistoryBank::push(const Snapshot& s) {
    for (int i = 0; i < kMetricCount; ++i)
        series_[i].push(s.values[i].valid ? s.values[i].num : 0.0);
}

void HistoryBank::clear() {
    for (int i = 0; i < kMetricCount; ++i) series_[i].clear();
}

const RingBuffer<double, 60>& HistoryBank::series(MetricId id) const {
    int i = static_cast<int>(id);
    return series_[(i < 0 || i >= kMetricCount) ? 0 : i];
}

double HistoryBank::last(MetricId id) const {
    const RingBuffer<double, 60>& r = series(id);
    return r.empty() ? 0.0 : r.back();
}

std::wstring ValueText(MetricId id, const Snapshot& s) {
    const MetricValue& v = s.values[static_cast<int>(id)];
    switch (id) {
    case MetricId::CpuUsage:
    case MetricId::GpuUsage:
    case MetricId::MemUsage:
        return FormatPercent(v.num, v.valid);
    case MetricId::CpuTemp:
    case MetricId::GpuTemp:
        return FormatTemp(v.num, v.valid);
    case MetricId::CpuVoltage:
    case MetricId::SensorVoltage:
        return FormatVolt(v.num, v.valid);
    default:
        return v.text.empty() ? L"--" : v.text;
    }
}

} // namespace aurora
