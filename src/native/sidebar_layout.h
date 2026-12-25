#pragma once

#include <algorithm>
#include <iterator>

// Navigation IDs must never overlap the engine lifecycle buttons or the profile box.
constexpr int NativeSidebarFirstId = 9700;
constexpr int NativeSidebarCount = 13;
constexpr int NativeSidebarControlId(int index) noexcept { return NativeSidebarFirstId + index; }
constexpr int NativeSidebarIndexFromControlId(int id) noexcept
{
    return id >= NativeSidebarFirstId && id < NativeSidebarFirstId + NativeSidebarCount
        ? id - NativeSidebarFirstId : -1;
}

struct NativeSidebarNavLayout
{
    int itemHeight{};
    int itemStep{};
    int modelCardTop{};
    int itemCount{};
};

inline int NativeSidebarNavIndexAt(int visibleIndex, bool settingsExpanded) noexcept
{
    constexpr int expanded[] = {0, 1, 2, 3, 4, 5, 6, 10, 11, 12, 8, 9, 7};
    constexpr int collapsed[] = {0, 1, 2, 3, 7};
    if (settingsExpanded)
        return visibleIndex >= 0 && visibleIndex < (int)std::size(expanded) ? expanded[visibleIndex] : -1;
    return visibleIndex >= 0 && visibleIndex < (int)std::size(collapsed) ? collapsed[visibleIndex] : -1;
}

inline bool NativeSidebarNavIndexIsSettingsChild(int navIndex) noexcept
{
    return navIndex == 4 || navIndex == 5 || navIndex == 6 || navIndex == 8 || navIndex == 9 || navIndex == 10 || navIndex == 11 || navIndex == 12;
}

inline bool NativeSidebarMenuVisibilityChanged(bool wasExpanded, bool isExpanded) noexcept
{
    return wasExpanded != isExpanded;
}

inline bool NativeSettingsMenuExpandedAfterClick(bool currentPageIsSettings,
                                                 bool currentlyExpanded) noexcept
{
    return currentPageIsSettings ? !currentlyExpanded : true;
}

inline bool NativeSettingsMenuClickNavigatesHome(bool currentPageIsSettingsHome) noexcept
{
    return !currentPageIsSettingsHome;
}

inline NativeSidebarNavLayout NativeSidebarNavLayoutFor(int clientHeight, bool sidebarOpen,
                                                         bool settingsExpanded = true) noexcept
{
    constexpr int top = 132, gap = 2;
    const int count = settingsExpanded ? 13 : 5;
    const int cardTop = std::max(116, clientHeight - (sidebarOpen ? 124 : 128));
    const int available = std::max(0, cardTop - 8 - top);
    const int baseHeight = sidebarOpen ? 40 : 42;
    const int itemHeight = std::clamp((available - (count - 1) * gap) / count, 10, baseHeight);
    return {itemHeight, itemHeight + gap, cardTop, count};
}
