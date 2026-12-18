#pragma once

namespace MayaWindowsStartup
{
// The Manager owns its own sign-in entry.
inline constexpr wchar_t ManagerStartupRunValue[] = L"MayaXSWinManager";

inline bool AutoStartRequiresManager(bool managerAtSignIn, bool startMayaAtSignIn)
{
    return managerAtSignIn && startMayaAtSignIn;
}

inline bool ShouldStartMaya(bool launchedAtSignIn, bool startMayaAtSignIn)
{
    return launchedAtSignIn && startMayaAtSignIn;
}
}
