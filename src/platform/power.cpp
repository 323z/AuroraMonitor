#include "platform/power.h"
#include "platform/win32_utils.h"
#include "core/i18n.h"

namespace aurora { namespace power {

const wchar_t* Name(Action a) {
    switch (a) {
    case Action::Reboot:   return TR(SK::PowerReboot);
    case Action::Shutdown: return TR(SK::PowerShutdown);
    case Action::Lock:     return TR(SK::PowerLock);
    case Action::Sleep:    return TR(SK::PowerSleep);
    }
    return TR(SK::Unknown);
}

bool Execute(Action a, HWND owner, String& err) {
    (void)owner;
    err.clear();
    switch (a) {
    case Action::Reboot:
    case Action::Shutdown: {
        if (!win::EnableShutdownPrivilege()) { err = TR(SK::PrivilegeFail); return false; }
        UINT flag = (a == Action::Reboot) ? EWX_REBOOT : EWX_SHUTDOWN;
        if (!ExitWindowsEx(flag, 0)) { err = TR(SK::ExitWindowsFail); return false; }
        return true;
    }
    case Action::Lock:
        if (!LockWorkStation()) { err = TR(SK::LockWorkStationFail); return false; }
        return true;
    case Action::Sleep: {
        typedef BOOLEAN (WINAPI* SetSuspendStateFn)(BOOLEAN, BOOLEAN, BOOLEAN);
        SetSuspendStateFn fn = reinterpret_cast<SetSuspendStateFn>(
            win::LoadProc(L"powrprof.dll", "SetSuspendState"));
        if (!fn) { err = TR(SK::SuspendUnavailable); return false; }
        if (!fn(FALSE, FALSE, FALSE)) { err = TR(SK::SleepRefused); return false; }
        return true;
    }
    }
    err = TR(SK::UnknownAction);
    return false;
}

} } // namespace aurora::power
