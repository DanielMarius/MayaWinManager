#pragma once
#include <string>

namespace maya_activity
{
// Only report stages that have actually been observed.
inline std::wstring Label(const std::wstring &stage, unsigned long long seconds)
{
    const auto minutes = seconds / 60;
    return L"●  " + (stage.empty() ? std::wstring(L"Waiting for Maya · processing prompt") : stage)
        + L"  ·  " + (minutes ? std::to_wstring(minutes) + L"m " : L"")
        + std::to_wstring(seconds % 60) + L"s";
}
}
