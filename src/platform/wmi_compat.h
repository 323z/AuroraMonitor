// WMI 兼容层：优先使用编译器自带的 wbemcli.h；缺失时以最小 COM 接口声明补齐。
// 全部 GUID 为静态常量，避免链接 wbemuuid（TDM-GCC x86 可能不带该导入库）。
#pragma once
#include "common.h"

#ifndef AURORA_SELFTEST
  #include <objbase.h>
  #include <oaidl.h>
  #if defined(__has_include)
    #if __has_include(<wbemcli.h>)
      #include <wbemcli.h>
      #define AURORA_WMI_SYSTEM_HEADER 1
    #endif
  #endif
#endif

namespace aurora { namespace wmi {

#ifdef AURORA_WMI_SYSTEM_HEADER
typedef IWbemLocator       Locator;
typedef IWbemServices      Services;
typedef IEnumWbemClassObject Enumerator;
typedef IWbemClassObject   ClassObject;
#else
// 与 wbemcli.h 完全一致的方法顺序（仅声明被调用者与占位符，stdcall vtable 布局一致）
struct ClassObject;
struct Enumerator : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Reset() = 0;
    virtual HRESULT STDMETHODCALLTYPE Next(LONG lTimeout, ULONG uCount, ClassObject** apObjects, ULONG* puReturned) = 0;
    virtual HRESULT STDMETHODCALLTYPE NextAsync(ULONG, void*) = 0;
    virtual HRESULT STDMETHODCALLTYPE Clone(Enumerator**) = 0;
    virtual HRESULT STDMETHODCALLTYPE Skip(LONG, ULONG) = 0;
};
struct ClassObject : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetQualifierSet(void**) = 0;
    virtual HRESULT STDMETHODCALLTYPE Get(LPCWSTR wszName, LONG lFlags, VARIANT* pVal, unsigned long* pType, LONG* plFlavor) = 0;
};
struct Services : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE M01() = 0;  // OpenNamespace
    virtual HRESULT STDMETHODCALLTYPE M02() = 0;  // CancelAsyncCall
    virtual HRESULT STDMETHODCALLTYPE M03() = 0;  // QueryObjectSink
    virtual HRESULT STDMETHODCALLTYPE M04() = 0;  // GetObject
    virtual HRESULT STDMETHODCALLTYPE M05() = 0;  // GetObjectAsync
    virtual HRESULT STDMETHODCALLTYPE M06() = 0;  // PutClass
    virtual HRESULT STDMETHODCALLTYPE M07() = 0;  // PutClassAsync
    virtual HRESULT STDMETHODCALLTYPE M08() = 0;  // DeleteClass
    virtual HRESULT STDMETHODCALLTYPE M09() = 0;  // DeleteClassAsync
    virtual HRESULT STDMETHODCALLTYPE M10() = 0;  // CreateClassEnum
    virtual HRESULT STDMETHODCALLTYPE M11() = 0;  // CreateClassEnumAsync
    virtual HRESULT STDMETHODCALLTYPE M12() = 0;  // PutInstance
    virtual HRESULT STDMETHODCALLTYPE M13() = 0;  // PutInstanceAsync
    virtual HRESULT STDMETHODCALLTYPE M14() = 0;  // DeleteInstance
    virtual HRESULT STDMETHODCALLTYPE M15() = 0;  // DeleteInstanceAsync
    virtual HRESULT STDMETHODCALLTYPE M16() = 0;  // CreateInstanceEnum
    virtual HRESULT STDMETHODCALLTYPE M17() = 0;  // CreateInstanceEnumAsync
    virtual HRESULT STDMETHODCALLTYPE ExecQuery(BSTR strQueryLanguage, BSTR strQuery, LONG lFlags,
                                               void* pCtx, Enumerator** ppEnum) = 0;
};
struct Locator : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE ConnectServer(BSTR strNetworkResource, BSTR strUser, BSTR strPassword,
                                                   BSTR strLocale, LONG lSecurityFlags, BSTR strAuthority,
                                                   void* pCtx, Services** ppNamespace) = 0;
};
#endif

// {4590F811-1D3A-11D0-891F-00AA004B2E24} CLSID_WbemLocator
static const GUID kClsidWbemLocator = {0x4590f811, 0x1d3a, 0x11d0, {0x89,0x1f,0x00,0xaa,0x00,0x4b,0x2e,0x24}};
// {DC12A687-737F-11CF-884D-00AA004B2E24} IID_IWbemLocator
static const GUID kIidWbemLocator = {0xdc12a687, 0x737f, 0x11cf, {0x88,0x4d,0x00,0xaa,0x00,0x4b,0x2e,0x24}};

static const LONG kFlagForwardOnly      = 0x20;   // WBEM_FLAG_FORWARD_ONLY
static const LONG kFlagReturnImmediately= 0x10;   // WBEM_FLAG_RETURN_IMMEDIATELY
static const LONG kInfinite             = -1;     // WBEM_INFINITE

} } // namespace aurora::wmi
