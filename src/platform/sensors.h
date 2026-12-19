// 传感器中枢：CPU/GPU/内存/温度/电压/利用率
// 数据源（全部运行时动态绑定或系统原生 API，无第三方编译依赖）：
//   GetSystemTimes / GlobalMemoryStatusEx  : CPU 与内存利用率
//   WMI COM (root\wmi, root\cimv2)        : ACPI 热区温度、Win32_Processor 电压、电压探针
//   NVML (nvml.dll, 驱动自带)             : GPU 温度与利用率（NVIDIA）
//   ADL  (atiadlxy.dll, 驱动自带)         : GPU 温度（AMD，x86 目标）
//   PDH  (pdh.dll)                        : GPU Engine 利用率回退路径
#pragma once
#include "common.h"
#include "core/metrics.h"

namespace aurora {

class SensorHub {
public:
    SensorHub();
    ~SensorHub();

    void Start();                 // 启动 WMI 慢速采样线程
    void Stop();
    void Sample(Snapshot& out);   // UI 线程每帧调用（快速路径）
    String Diagnostic() const;    // 数据源可用性文字

private:
    SensorHub(const SensorHub&);              // = delete 风格（C++11 用私有声明）
    SensorHub& operator=(const SensorHub&);

    static DWORD WINAPI WmiThreadProc(LPVOID p);
    void WmiLoop();
    void Publish(double cpuTemp, double vcore, double probeV, double gpuTemp, double gpuUsage,
                 bool tOk, bool vOk, bool pOk, bool gTempOk, bool gUseOk);

    // 快速路径状态
    unsigned long long prevIdle_, prevKernel_, prevUser_;
    bool haveCpuBaseline_;
    void* nvml_;                 // 匿名结构指针，见 sensors.cpp
    void* pdh_;                  // 同上
    void* adl_;
    // 慢速路径缓存
    mutable CRITICAL_SECTION cs_;
    HANDLE thread_;
    volatile bool stop_;
    double cCpuTemp_, cVcore_, cProbeV_, cGpuTemp_, cGpuUsage_;
    bool vCpuTemp_, vVcore_, vProbeV_, vGpuTemp_, vGpuUsage_;
    mutable int diagMask_;       // 位掩码：数据源可用性
};

} // namespace aurora
