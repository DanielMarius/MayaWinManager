#pragma once

#include <windows.h>

// The Broker owns Maya for as long as its named mutex exists. If Windows
// cannot tell us whether the mutex exists, treat ownership as active.
inline bool MayaBrokerProcessPresent() noexcept
{
    HANDLE mutex = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\MayaXS.WinManager.MayaBroker");
    if (mutex)
    {
        CloseHandle(mutex);
        return true;
    }
    return GetLastError() != ERROR_FILE_NOT_FOUND;
}
