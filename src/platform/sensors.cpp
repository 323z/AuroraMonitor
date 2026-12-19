#include "platform/sensors.h"
#include "platform/wmi_compat.h"
#include "platform/win32_utils.h"
#include "core/logic.h"
#ifndef AURORA_SELFTEST
  #include <pdh.h>   // 必须置于全局作用域：内含 windows.h 与 extern "C" 声明
#endif
#include <cstdlib>
#include <cwchar>
#include <vector>
#include "core/i18n.h"

namespace aurora {
namespace {

// ---------------------------------------------------------------- NVML (NVIDIA)
struct NvmlProvider {
    // nvml.h 中 DECLDIR 仅控制 dllimport/dllexport，函数本身使用默认 __cdecl；
    // x86 目标下若误用 __stdcall 会造成栈失衡，这里严格按 SDK 头文件约定。
    typedef int (*FnInit)(void);
    typedef int (*FnGetHandle)(unsigned int, void**);
    typedef int (*FnGetTemp)(void*, int, unsigned int*);
    typedef int (*FnGetUsage)(void*, void*);
    typedef int (*FnShutdown)(void);
    HMODULE lib; void* dev;
    FnInit init; FnGetHandle getHandle; FnGetTemp getTemp; FnGetUsage getUsage; FnShutdown shutdown;
    struct Usage { unsigned int gpu; unsigned int memory; };

    NvmlProvider() : lib(NULL), dev(NULL), init(NULL), getHandle(NULL), getTemp(NULL),
                     getUsage(NULL), shutdown(NULL) {}
    bool Open() {
        lib = LoadLibraryW(L"nvml.dll");
        if (!lib) return false;
        init      = win::ResolveProc<FnInit>(lib, "nvmlInit_v2");
        getHandle = win::ResolveProc<FnGetHandle>(lib, "nvmlDeviceGetHandleByIndex_v2");
        getTemp   = win::ResolveProc<FnGetTemp>(lib, "nvmlDeviceGetTemperature");
        getUsage  = win::ResolveProc<FnGetUsage>(lib, "nvmlDeviceGetUtilizationRates");
        shutdown  = win::ResolveProc<FnShutdown>(lib, "nvmlShutdown");
        if (!init || !getHandle || !getTemp || !getUsage) { Close(); return false; }
        if (init() != 0) { Close(); return false; }
        if (getHandle(0, &dev) != 0) { Close(); return false; }
        return true;
    }
    void Close() {
        if (shutdown) shutdown();
        if (lib) FreeLibrary(lib);
        lib = NULL; dev = NULL;
    }
    bool Available() const { return dev != NULL; }
    bool Temperature(double& out) const {
        unsigned int t = 0;
        if (!getTemp || getTemp(dev, 0, &t) != 0) return false;   // NVML_TEMPERATURE_GPU = 0
        out = static_cast<double>(t); return true;
    }
    bool Utilization(double& out) const {
        Usage u = {0, 0};
        if (!getUsage || getUsage(dev, &u) != 0) return false;
        out = static_cast<double>(u.gpu); return true;
    }
};

// ---------------------------------------------------------------- ADL (AMD, x86)
struct AdlTemperature { int iSize; int iTemperature; };
struct AdlProvider {
    // AMD 官方示例：ADL 导出函数为默认 __cdecl，仅内存分配回调为 __stdcall。
    typedef int (*FnCreate)(void*, int);
    typedef int (*FnDestroy)(void);
    typedef int (*FnTempGet)(int, int, AdlTemperature*);
    HMODULE lib; FnCreate create; FnDestroy destroy; FnTempGet tempGet;
    AdlProvider() : lib(NULL), create(NULL), destroy(NULL), tempGet(NULL) {}
    static void* CALLBACK Alloc(int size) { return malloc(static_cast<size_t>(size)); }
    bool Open() {
#ifdef _WIN64
        lib = LoadLibraryW(L"atiadlxx.dll");   // 64 位进程
#else
        lib = LoadLibraryW(L"atiadlxy.dll");   // 32 位进程（TDM-GCC x86 目标）
#endif
        if (!lib) return false;
        create  = win::ResolveProc<FnCreate>(lib, "ADL_Main_Control_Create");
        destroy = win::ResolveProc<FnDestroy>(lib, "ADL_Main_Control_Destroy");
        tempGet = win::ResolveProc<FnTempGet>(lib, "ADL_Overdrive5_Temperature_Get");
        if (!create || !tempGet) { Close(); return false; }
        if (create(reinterpret_cast<void*>(&Alloc), 1) != 0) { Close(); return false; }
        return true;
    }
    void Close() { if (destroy) destroy(); if (lib) FreeLibrary(lib); lib = NULL; }
    bool Temperature(double& out) const {
        if (!tempGet) return false;
        AdlTemperature t; t.iSize = sizeof(AdlTemperature); t.iTemperature = 0;
        if (tempGet(0, 0, &t) != 0) return false;
        out = static_cast<double>(t.iTemperature) / 1000.0;   // 毫摄氏度
        return out > -50.0 && out < 150.0;
    }
};

// ---------------------------------------------------------------- PDH (GPU 引擎回退)
#ifndef AURORA_SELFTEST
  // 直接使用系统头的结构布局与常量，避免自行定义结构体在 x86 上产生对齐/ABI 偏差
  typedef PDH_FMT_COUNTERVALUE_ITEM_W AuroraPdhItemW;
  static const DWORD kAuroraPdhFmtDouble = PDH_FMT_DOUBLE;
#else
  struct AuroraPdhValue {
      DWORD CStatus;
      union { LONG longValue; double doubleValue; LONGLONG largeValue; LPCSTR pAnsiStringValue; LPCWSTR pWideStringValue; };
  };
  struct AuroraPdhItemW { LPCWSTR szName; AuroraPdhValue FmtValue; };
  static const DWORD kAuroraPdhFmtDouble = 0x00000200;
#endif
struct PdhProvider {
    typedef LONG (WINAPI* FnOpen)(LPCWSTR, DWORD_PTR, HANDLE*);
    typedef LONG (WINAPI* FnAdd)(HANDLE, LPCWSTR, DWORD_PTR, HANDLE*);
    typedef LONG (WINAPI* FnCollect)(HANDLE);
    typedef LONG (WINAPI* FnArray)(HANDLE, DWORD, DWORD*, DWORD*, AuroraPdhItemW*);
    typedef LONG (WINAPI* FnClose)(HANDLE);
    HMODULE lib; HANDLE query, counter;
    FnOpen open; FnAdd add; FnCollect collect; FnArray array; FnClose close;
    PdhProvider() : lib(NULL), query(NULL), counter(NULL), open(NULL), add(NULL),
                    collect(NULL), array(NULL), close(NULL) {}
    bool Open() {
        lib = LoadLibraryW(L"pdh.dll");
        if (!lib) return false;
        open    = win::ResolveProc<FnOpen>(lib, "PdhOpenQueryW");
        add     = win::ResolveProc<FnAdd>(lib, "PdhAddEnglishCounterW");
        collect = win::ResolveProc<FnCollect>(lib, "PdhCollectQueryData");
        array   = win::ResolveProc<FnArray>(lib, "PdhGetFormattedCounterArrayW");
        close   = win::ResolveProc<FnClose>(lib, "PdhCloseQuery");
        if (!open || !add || !collect || !array || !close) { Close(); return false; }
        if (open(NULL, 0, &query) != 0) { Close(); return false; }
        if (add(query, L"\\GPU Engine(*)\\Utilization Percentage", 0, &counter) != 0) { Close(); return false; }
        collect(query);   // 首个采样点用于建立基线
        return true;
    }
    void Close() { if (close && query) close(query); if (lib) FreeLibrary(lib); lib = NULL; query = counter = NULL; }
    bool Utilization(double& out) const {
        if (!collect || !array || collect(query) != 0) return false;
        DWORD bytes = 0, items = 0;
        array(counter, kAuroraPdhFmtDouble, &bytes, &items, NULL);  // PDH_FMT_DOUBLE
        if (bytes == 0 || items == 0) return false;
        std::vector<unsigned char> buf(bytes + 16, 0);
        if (array(counter, kAuroraPdhFmtDouble, &bytes, &items,
                  reinterpret_cast<AuroraPdhItemW*>(&buf[0])) != 0) return false;
        const AuroraPdhItemW* it = reinterpret_cast<const AuroraPdhItemW*>(&buf[0]);
        double peak = 0;
        for (DWORD i = 0; i < items; ++i)
            if (it[i].FmtValue.CStatus == 0 && it[i].FmtValue.doubleValue > peak)
                peak = it[i].FmtValue.doubleValue;
        out = Clamp(peak, 0.0, 100.0);
        return items > 0;
    }
};

// ---------------------------------------------------------------- WMI 会话
struct WmiSession {
    wmi::Locator*  loc;
    wmi::Services* cim;
    wmi::Services* root;
    WmiSession() : loc(NULL), cim(NULL), root(NULL) {}

    bool Connect(wmi::Services** out, const wchar_t* ns) {
        BSTR b = SysAllocString(ns);
        HRESULT hr = loc->ConnectServer(b, NULL, NULL, NULL, 0, NULL, NULL, out);
        SysFreeString(b);
        return SUCCEEDED(hr) && *out != NULL;
    }
    bool Open() {
        HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        if (FAILED(hr) && hr != static_cast<HRESULT>(0x80010106)) return false; // RPC_E_CHANGED_MODE
        CoInitializeSecurity(NULL, -1, NULL, NULL, RPC_C_AUTHN_LEVEL_DEFAULT,
                             RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE, NULL);
        hr = CoCreateInstance(wmi::kClsidWbemLocator, NULL, CLSCTX_INPROC_SERVER,
                              wmi::kIidWbemLocator, reinterpret_cast<void**>(&loc));
        if (FAILED(hr) || !loc) return false;
        bool a = Connect(&cim, L"root\\cimv2");
        bool b = Connect(&root, L"root\\wmi");
        return a || b;
    }
    void Close() {
        if (cim) { cim->Release(); cim = NULL; }
        if (root) { root->Release(); root = NULL; }
        if (loc) { loc->Release(); loc = NULL; }
        CoUninitialize();
    }
    static double VariantToDouble(const VARIANT& v, bool& ok) {
        ok = false;
        switch (v.vt) {
        case VT_I4:   ok = true; return static_cast<double>(v.lVal);
        case VT_UI4:  ok = true; return static_cast<double>(v.ulVal);
        case VT_R8:   ok = true; return v.dblVal;
        case VT_BSTR: if (v.bstrVal) { ok = true; return wcstod(v.bstrVal, NULL); } break;
        default: break;
        }
        return 0.0;
    }
    // 取至多 8 个对象的指定属性的最大值
    double QueryMax(wmi::Services* svc, const wchar_t* query, const wchar_t* prop, bool& ok) {
        ok = false;
        if (!svc) return 0.0;
        BSTR lang = SysAllocString(L"WQL");
        BSTR q    = SysAllocString(query);
        wmi::Enumerator* en = NULL;
        HRESULT hr = svc->ExecQuery(lang, q, wmi::kFlagForwardOnly | wmi::kFlagReturnImmediately,
                                    NULL, &en);
        SysFreeString(lang); SysFreeString(q);
        if (FAILED(hr) || !en) return 0.0;
        double best = -1e30;
        for (int k = 0; k < 8; ++k) {
            wmi::ClassObject* obj = NULL; ULONG ret = 0;
            hr = en->Next(wmi::kInfinite, 1, &obj, &ret);
            if (FAILED(hr) || !ret || !obj) break;
            VARIANT v; VariantInit(&v);
            bool good = false;
            double val = 0;
            if (SUCCEEDED(obj->Get(prop, 0, &v, NULL, NULL))) val = VariantToDouble(v, good);
            if (good) { ok = true; if (val > best) best = val; }
            VariantClear(&v);
            obj->Release();
        }
        en->Release();
        return ok ? best : 0.0;
    }
};

void SetNum(Snapshot& s, MetricId id, double v, bool valid) {
    MetricValue& m = s.values[static_cast<int>(id)];
    m.valid = valid; m.num = v;
}
void SetText(Snapshot& s, MetricId id, const std::wstring& t, double num) {
    MetricValue& m = s.values[static_cast<int>(id)];
    m.valid = true; m.text = t; m.num = num;
}

} // anonymous namespace

// ---------------------------------------------------------------- SensorHub
enum { kDiagWmiCim = 1, kDiagWmiRoot = 2, kDiagNvml = 4, kDiagAdl = 8, kDiagPdh = 16 };

SensorHub::SensorHub()
    : prevIdle_(0), prevKernel_(0), prevUser_(0), haveCpuBaseline_(false),
      nvml_(NULL), pdh_(NULL), adl_(NULL), thread_(NULL), stop_(false),
      cCpuTemp_(0), cVcore_(0), cProbeV_(0), cGpuTemp_(0), cGpuUsage_(0),
      vCpuTemp_(false), vVcore_(false), vProbeV_(false), vGpuTemp_(false), vGpuUsage_(false),
      diagMask_(0) {
    InitializeCriticalSection(&cs_);
    nvml_ = new NvmlProvider(); pdh_ = new PdhProvider(); adl_ = new AdlProvider();
    int mask = 0;
    if (static_cast<NvmlProvider*>(nvml_)->Open()) mask |= kDiagNvml;
    if (static_cast<PdhProvider*>(pdh_)->Open())  mask |= kDiagPdh;
    if (static_cast<AdlProvider*>(adl_)->Open())  mask |= kDiagAdl;
    diagMask_ = mask;
}

SensorHub::~SensorHub() {
    Stop();
    static_cast<NvmlProvider*>(nvml_)->Close(); delete static_cast<NvmlProvider*>(nvml_);
    static_cast<PdhProvider*>(pdh_)->Close();  delete static_cast<PdhProvider*>(pdh_);
    static_cast<AdlProvider*>(adl_)->Close();  delete static_cast<AdlProvider*>(adl_);
    DeleteCriticalSection(&cs_);
}

void SensorHub::Start() {
    if (thread_) return;
    stop_ = false;
    thread_ = CreateThread(NULL, 0, &SensorHub::WmiThreadProc, this, 0, NULL);
}

void SensorHub::Stop() {
    if (!thread_) return;
    stop_ = true;
    WaitForSingleObject(thread_, 6000);
    CloseHandle(thread_);
    thread_ = NULL;
}

DWORD WINAPI SensorHub::WmiThreadProc(LPVOID p) {
    static_cast<SensorHub*>(p)->WmiLoop();
    return 0;
}

void SensorHub::WmiLoop() {
    WmiSession session;
    bool opened = session.Open();
    if (opened) {
        EnterCriticalSection(&cs_);
        if (session.cim)  diagMask_ |= kDiagWmiCim;
        if (session.root) diagMask_ |= kDiagWmiRoot;
        LeaveCriticalSection(&cs_);
    }
    NvmlProvider& nv = *static_cast<NvmlProvider*>(nvml_);
    AdlProvider&   ad = *static_cast<AdlProvider*>(adl_);
    PdhProvider&   pd = *static_cast<PdhProvider*>(pdh_);

    while (!stop_) {
        double cpuTemp = 0, vcore = 0, probeV = 0, gpuTemp = 0, gpuUsage = 0;
        bool tOk = false, vOk = false, pOk = false, gT = false, gU = false;

        if (opened) {
            bool ok = false;
            // MSAcpi_ThermalZoneTemperature.CurrentTemperature : 十分之一开尔文
            double raw = session.QueryMax(session.root,
                L"SELECT CurrentTemperature FROM MSAcpi_ThermalZoneTemperature",
                L"CurrentTemperature", ok);
            if (ok && raw > 1000) { cpuTemp = raw / 10.0 - 273.15; tOk = cpuTemp > -50 && cpuTemp < 150; }
            if (!tOk) {
                raw = session.QueryMax(session.cim,
                    L"SELECT CurrentReading FROM Win32_TemperatureProbe", L"CurrentReading", ok);
                if (ok && raw > 1000) { cpuTemp = raw / 10.0 - 273.15; tOk = cpuTemp > -50 && cpuTemp < 150; }
            }
            // Win32_Processor.CurrentVoltage : 十分之一伏
            raw = session.QueryMax(session.cim,
                L"SELECT CurrentVoltage FROM Win32_Processor", L"CurrentVoltage", ok);
            if (ok && raw > 0) { vcore = raw / 10.0; vOk = vcore < 5.0; }
            // Win32_VoltageProbe.CurrentReading : 十分之一伏
            raw = session.QueryMax(session.cim,
                L"SELECT CurrentReading FROM Win32_VoltageProbe", L"CurrentReading", ok);
            if (ok && raw > 0) { probeV = raw / 10.0; pOk = probeV < 20.0; }
        }
        if (nv.Available()) { gT = nv.Temperature(gpuTemp); gU = nv.Utilization(gpuUsage); }
        if (!gT) gT = ad.Temperature(gpuTemp);
        if (!gU) gU = pd.Utilization(gpuUsage);

        Publish(cpuTemp, vcore, probeV, gpuTemp, gpuUsage, tOk, vOk, pOk, gT, gU);
        // 慢速采样 3 秒，快速数据（NVML）同步刷新
        for (int i = 0; i < 12 && !stop_; ++i) Sleep(250);
    }
    if (opened) session.Close();
}

void SensorHub::Publish(double cpuTemp, double vcore, double probeV, double gpuTemp, double gpuUsage,
                        bool tOk, bool vOk, bool pOk, bool gTempOk, bool gUseOk) {
    EnterCriticalSection(&cs_);
    cCpuTemp_ = cpuTemp; cVcore_ = vcore; cProbeV_ = probeV; cGpuTemp_ = gpuTemp; cGpuUsage_ = gpuUsage;
    vCpuTemp_ = tOk; vVcore_ = vOk; vProbeV_ = pOk; vGpuTemp_ = gTempOk; vGpuUsage_ = gUseOk;
    LeaveCriticalSection(&cs_);
}

void SensorHub::Sample(Snapshot& out) {
    win::StampLocalTime(out);

    // CPU 利用率：系统时间差（原生、无需 PDH）
    FILETIME idle, kernel, user;
    if (GetSystemTimes(&idle, &kernel, &user)) {
        unsigned long long i = win::FileTimeToU64(idle);
        unsigned long long k = win::FileTimeToU64(kernel);
        unsigned long long u = win::FileTimeToU64(user);
        if (haveCpuBaseline_) {
            double dk = static_cast<double>(k - prevKernel_) + static_cast<double>(u - prevUser_);
            double di = static_cast<double>(i - prevIdle_);
            double usage = (dk > 0) ? (1.0 - di / dk) * 100.0 : 0.0;
            SetNum(out, MetricId::CpuUsage, Clamp(usage, 0.0, 100.0), true);
        }
        prevIdle_ = i; prevKernel_ = k; prevUser_ = u; haveCpuBaseline_ = true;
    }

    MEMORYSTATUSEX ms;
    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms))
        SetNum(out, MetricId::MemUsage, static_cast<double>(ms.dwMemoryLoad), true);

    EnterCriticalSection(&cs_);
    double cpuTemp = cCpuTemp_, vcore = cVcore_, probeV = cProbeV_, gpuTemp = cGpuTemp_, gpuUsage = cGpuUsage_;
    bool tOk = vCpuTemp_, vOk = vVcore_, pOk = vProbeV_, gT = vGpuTemp_, gU = vGpuUsage_;
    int mask = diagMask_;
    LeaveCriticalSection(&cs_);

    if (!gU) gU = static_cast<PdhProvider*>(pdh_)->Utilization(gpuUsage);
    SetNum(out, MetricId::CpuTemp, cpuTemp, tOk);
    SetNum(out, MetricId::GpuUsage, gpuUsage, gU);
    SetNum(out, MetricId::GpuTemp, gpuTemp, gT);
    SetNum(out, MetricId::CpuVoltage, vcore, vOk);
    SetNum(out, MetricId::SensorVoltage, probeV, pOk);

    unsigned long long sec = out.tickMs / 1000ULL;
    SetText(out, MetricId::Uptime, FormatUptime(sec), static_cast<double>(sec));
    SetText(out, MetricId::Explorer, TR(SK::Detecting), 0);

    String note;
    if (!(mask & kDiagWmiRoot)) note += TR(SK::NoteAcpi);
    if (!(mask & kDiagNvml) && !(mask & kDiagAdl)) note += TR(SK::NoteGpuTemp);
    if (!(mask & kDiagPdh) && !(mask & kDiagNvml)) note += TR(SK::NoteGpuUsage);
    out.note = Trim(note);
}

String SensorHub::Diagnostic() const {
    EnterCriticalSection(&cs_);
    int m = diagMask_;
    LeaveCriticalSection(&cs_);
    String s = TR(SK::DiagBase);
    if (m & kDiagWmiCim) s += L"(CIMV2 OK)";
    if (m & kDiagWmiRoot) s += L"(ACPI OK)";
    if (m & kDiagNvml) s += L" | GPU: NVML";
    if (m & kDiagAdl)  s += TR(SK::DiagAdl);
    if (m & kDiagPdh)  s += TR(SK::DiagPdh);
    return s;
}

} // namespace aurora
