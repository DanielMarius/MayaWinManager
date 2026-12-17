#pragma once
#include <string>

inline constexpr const wchar_t NativeManagerBuildRevision[] = L"Rev 80";

inline std::wstring NativeManagerTitle(const std::wstring &version, bool images, long long maxContext,
                                       const std::wstring &managerVersion = L"",
                                       const std::wstring &managerChannel = L"",
                                       const std::wstring &buildRevision = L"")
{
    const auto context = maxContext > 0 ? std::to_wstring(maxContext / 1000) + L"K Context" : L"Context unavailable";
    std::wstring title = L"Strata Engine | Maya " + version;
    if (!managerVersion.empty())
    {
        title += L" | Win-Manager " + managerVersion;
        if (!managerChannel.empty() && managerChannel != L"main")
            title += L"-" + managerChannel;
        if (!buildRevision.empty()) title += L" " + buildRevision;
    }
    title += images ? L" | Vision ON | " : L" | Vision OFF | ";
    title += context;
    return title;
}
