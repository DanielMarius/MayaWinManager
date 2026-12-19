#include "monitor_window_geometry.h"
#include "sidebar_layout.h"

#include <cassert>

int main()
{
    for (int i = 0; i < NativeSidebarCount; ++i)
    {
        assert(NativeSidebarIndexFromControlId(NativeSidebarControlId(i)) == i);
        assert(NativeSidebarControlId(i) != 111 && NativeSidebarControlId(i) != 112);
    }
    assert(NativeSidebarIndexFromControlId(111) == -1 && NativeSidebarIndexFromControlId(112) == -1);
    assert(!NativeWindowPlacementChanged({20, 30, 220, 130}, 20, 30, 200, 100));
    assert(NativeWindowPlacementChanged({20, 30, 220, 130}, 21, 30, 200, 100));
    assert(NativeWindowPlacementChanged({20, 30, 220, 130}, 20, 31, 200, 100));
    assert(NativeWindowPlacementChanged({20, 30, 220, 130}, 20, 30, 199, 100));
    assert(NativeWindowPlacementChanged({20, 30, 220, 130}, 20, 30, 200, 99));

    const auto primaryMaximum = NativeMonitorMaximumTrackSize({0, 0, 1920, 1040});
    assert(primaryMaximum.width == 1920 && primaryMaximum.height == 1040);
    const NativeWindowRect monitorTwoForResize{1920, 0, 3200, 720};
    const NativeWindowRect monitorThreeForResize{3840, 0, 5200, 768};
    const auto resizeFollowsPointer = NativeManagerResizeWorkArea(
        true, monitorThreeForResize, monitorTwoForResize);
    assert(resizeFollowsPointer.left == 3840 && resizeFollowsPointer.right == 5200 &&
           resizeFollowsPointer.bottom == 768);
    const auto resizeFallsBackToWindow = NativeManagerResizeWorkArea(
        false, monitorThreeForResize, monitorTwoForResize);
    assert(resizeFallsBackToWindow.left == 1920 && resizeFallsBackToWindow.right == 3200 &&
           resizeFallsBackToWindow.bottom == 720);
    const auto invalidPointerAreaFallsBack = NativeManagerResizeWorkArea(
        true, {0, 0, 0, 0}, monitorTwoForResize);
    assert(invalidPointerAreaFallsBack.left == 1920 && invalidPointerAreaFallsBack.bottom == 720);
    const auto primaryMinimum = NativeClampMinimumWindowSize({960, 600}, {0, 0, 1920, 1040});
    assert(primaryMinimum.width == 960 && primaryMinimum.height == 600);

    const NativeWindowRect scaledSecondary{1920, 0, 2773, 480};
    const auto secondaryMaximum = NativeMonitorMaximumTrackSize(scaledSecondary);
    assert(secondaryMaximum.width == 853 && secondaryMaximum.height == 480);
    const auto secondaryMinimum = NativeClampMinimumWindowSize({960, 600}, scaledSecondary);
    assert(secondaryMinimum.width == 511 && secondaryMinimum.height == 288);
    assert(secondaryMinimum.width < secondaryMaximum.width &&
           secondaryMinimum.height < secondaryMaximum.height);

    const auto secondaryNearEdge = NativeClampWindowToWorkArea(
        {1900, 10, 3150, 710}, {1920, 0, 3200, 720});
    assert(secondaryNearEdge.left == 1920 && secondaryNearEdge.top == 10 &&
           secondaryNearEdge.right == 3170 && secondaryNearEdge.bottom == 710);
    const auto secondaryFullSize = NativeClampWindowToWorkArea(
        {1900, -2, 3202, 722}, {1920, 0, 3200, 720});
    assert(secondaryFullSize.left == 1920 && secondaryFullSize.top == 0 &&
           secondaryFullSize.right == 3200 && secondaryFullSize.bottom == 720);

    const auto centered = NativeInitialWindowRect(scaledSecondary, {1440, 960});
    assert(centered.left == 1941 && centered.top == 12 &&
           centered.right == 2751 && centered.bottom == 468);

    const NativeWindowRect thirdMonitor{3840, 0, 5200, 768};
    const auto thirdMaximum = NativeMonitorMaximumTrackSize(thirdMonitor);
    assert(thirdMaximum.width == 1360 && thirdMaximum.height == 768);
    const auto thirdMinimum = NativeClampMinimumWindowSize({960, 600}, thirdMonitor);
    assert(thirdMinimum.width == 816 && thirdMinimum.height == 460);
    const auto thirdInitial = NativeInitialWindowRect(thirdMonitor, {1440, 960});
    assert(thirdInitial.left == 3874 && thirdInitial.top == 19 &&
           thirdInitial.right == 5166 && thirdInitial.bottom == 748);
    const auto thirdNearEdge = NativeClampWindowToWorkArea(
        {3900, 0, 5201, 768}, thirdMonitor);
    assert(thirdNearEdge.left == 3899 && thirdNearEdge.top == 0 &&
           thirdNearEdge.right == 5200 && thirdNearEdge.bottom == 768);

    const NativeWindowRect monitorTwo{1920, 0, 3200, 720};
    const auto monitorTwoMinimum = NativeClampMinimumWindowSize({960, 600}, monitorTwo);
    assert(monitorTwoMinimum.width == 768 && monitorTwoMinimum.height == 432);
    const auto monitorTwoFit = NativeClampWindowToWorkArea(
        {1900, -8, 3208, 728}, monitorTwo);
    assert(monitorTwoFit.left == 1920 && monitorTwoFit.top == 0 &&
           monitorTwoFit.right == 3200 && monitorTwoFit.bottom == 720);

    const NativeWindowRect monitorThree{3840, 0, 5200, 768};
    const auto monitorThreeMinimum = NativeClampMinimumWindowSize({960, 600}, monitorThree);
    assert(monitorThreeMinimum.width == 816 && monitorThreeMinimum.height == 460);
    const auto monitorThreeFit = NativeClampWindowToWorkArea(
        {3820, -12, 5220, 780}, monitorThree);
    assert(monitorThreeFit.left == 3840 && monitorThreeFit.top == 0 &&
           monitorThreeFit.right == 5200 && monitorThreeFit.bottom == 768);

    const auto regularSidebar = NativeSidebarNavLayoutFor(645, true);
    assert(regularSidebar.itemHeight == 27 && regularSidebar.itemStep == 29 &&
           regularSidebar.itemCount == 13 &&
           132 + 12 * regularSidebar.itemStep + regularSidebar.itemHeight <= regularSidebar.modelCardTop - 8);
    const auto smallSidebar = NativeSidebarNavLayoutFor(432, true);
    assert(smallSidebar.itemHeight == 11 && smallSidebar.itemStep == 13 &&
           smallSidebar.itemCount == 13 &&
           132 + 12 * smallSidebar.itemStep + smallSidebar.itemHeight <= smallSidebar.modelCardTop - 8);
    const auto collapsedSidebar = NativeSidebarNavLayoutFor(432, false, false);
    assert(collapsedSidebar.itemHeight == 25 && collapsedSidebar.itemStep == 27 &&
           collapsedSidebar.itemCount == 6 &&
           132 + 5 * collapsedSidebar.itemStep + collapsedSidebar.itemHeight <= collapsedSidebar.modelCardTop - 8);
    const auto compactSettingsMenu = NativeSidebarNavLayoutFor(432, true, false);
    assert(compactSettingsMenu.itemCount == 6 &&
           132 + 5 * compactSettingsMenu.itemStep + compactSettingsMenu.itemHeight <= compactSettingsMenu.modelCardTop - 8);
    assert(NativeSidebarNavIndexAt(4, false) == 9 && NativeSidebarNavIndexAt(5, false) == 7 &&
           NativeSidebarNavIndexAt(6, false) == -1);
    assert(NativeSidebarMenuVisibilityChanged(false, true) &&
           NativeSidebarMenuVisibilityChanged(true, false) &&
           !NativeSidebarMenuVisibilityChanged(true, true));
    assert(NativeSidebarNavIndexAt(6, true) == 6 && NativeSidebarNavIndexAt(7, true) == 10 &&
           NativeSidebarNavIndexAt(8, true) == 11 && NativeSidebarNavIndexAt(9, true) == 12 &&
           NativeSidebarNavIndexAt(10, true) == 8 && NativeSidebarNavIndexAt(11, true) == 9 &&
           NativeSidebarNavIndexAt(12, true) == 7);
    assert(NativeSidebarNavIndexIsSettingsChild(4) && NativeSidebarNavIndexIsSettingsChild(8) &&
           NativeSidebarNavIndexIsSettingsChild(10) && NativeSidebarNavIndexIsSettingsChild(11) &&
           !NativeSidebarNavIndexIsSettingsChild(7) && !NativeSidebarNavIndexIsSettingsChild(9));
}
