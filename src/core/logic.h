// 纯逻辑层：不依赖 Win32，可在任意 C++11 编译器上做单元测试
#pragma once
#include <deque>
#include <vector>
#include <string>
#include <cstddef>

namespace aurora {

// 定长环形缓冲：历史曲线 / 滑动平均
template <typename T, std::size_t N>
class RingBuffer {
public:
    RingBuffer() {}
    void push(const T& v) {
        if (buf_.size() >= N) buf_.pop_front();
        buf_.push_back(v);
    }
    std::size_t size() const { return buf_.size(); }
    std::size_t capacity() const { return N; }
    bool empty() const { return buf_.empty(); }
    const T& at(std::size_t i) const { return buf_[i]; }
    const T& back() const { return buf_.back(); }
    T max() const {
        if (buf_.empty()) return T();
        T m = buf_[0];
        for (std::size_t i = 1; i < buf_.size(); ++i) if (buf_[i] > m) m = buf_[i];
        return m;
    }
    double average() const {
        if (buf_.empty()) return 0.0;
        double s = 0;
        for (std::size_t i = 0; i < buf_.size(); ++i) s += static_cast<double>(buf_[i]);
        return s / static_cast<double>(buf_.size());
    }
    void clear() { buf_.clear(); }
private:
    std::deque<T> buf_;
};

// 数值格式化（自研，避免 std::to_wstring 在旧 MinGW 上的实现差异）
std::wstring FormatNumber(double v, int decimals);
std::wstring FormatPercent(double v, bool valid);
std::wstring FormatTemp(double v, bool valid);
std::wstring FormatVolt(double v, bool valid);
std::wstring FormatUptime(unsigned long long seconds);
std::wstring FormatClock(int h, int m, int s);
std::wstring FormatBytes(unsigned long long bytes);

// INI 文本解析辅助
bool ParseBool(const std::string& s, bool def);
int  ParseInt(const std::string& s, int def, int lo, int hi);
double ParseDouble(const std::string& s, double def);

// 布局度量：悬浮窗排版计算（纯函数，便于自检与 DPI 复现）
struct LayoutSpec {
    int scale;          // 百分比，100 = 96dpi
    int visibleRows;    // 启用的指标行数
    int compact;        // 1 = 紧凑模式
};
struct LayoutMetrics {
    int width, height;
    int scale;
    int pad, headerH, footerH, rowH, rowGap, cardRadius;
    int contentLeft, contentRight;
};
LayoutMetrics ComputeLayout(const LayoutSpec& spec);
int ScaleValue(int v, int scalePct);

// 轻度工具
std::string JoinUtf8(const std::vector<std::string>& parts, const std::string& sep);
std::vector<std::string> SplitUtf8(const std::string& s, char sep);

} // namespace aurora
