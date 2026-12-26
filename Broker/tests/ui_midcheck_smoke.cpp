#include "../../src/native/model_profile_discovery.h"
#include "../../src/native/chat_menu_policy.h"
#include "../../src/native/model_switch_result.h"
#include "../../src/native/model_delete.h"
#include "../../src/native/model_details.h"
#include "../../src/native/broker_mode_toggle.h"
#include "../../src/native/page_scroll_policy.h"
#include "../../src/native/sidebar_layout.h"
#include "../../src/native/thought_display.h"
#include "../../src/native/monitor_window_geometry.h"
#include "../../src/native/maya_install_policy.h"
#include "../../src/native/update_preflight.h"
#include "../../src/native/comfy_package_policy.h"
#include "../../src/maya_bootstrap.h"
#include "../src/broker_stop_policy.h"
#include <cassert>
#include <iostream>

int main()
{
    constexpr std::uint64_t GiB = 1024ULL * 1024ULL * 1024ULL;
    const auto comfyNvidia = NativeEvaluateComfyPackagePreflight(
        {true, true, 6 * GiB, {L"NVIDIA GeForce RTX 4080"}});
    assert(comfyNvidia.ready && comfyNvidia.nvidiaDetected && !comfyNvidia.amdDetected);
    assert(comfyNvidia.gpuSummary.find(L"NVIDIA") != std::wstring::npos);
    const auto comfyAmd = NativeEvaluateComfyPackagePreflight(
        {true, true, 6 * GiB, {L"AMD Radeon RX 7900"}});
    assert(comfyAmd.ready && comfyAmd.amdDetected && !comfyAmd.nvidiaDetected);
    const auto comfyCpu = NativeEvaluateComfyPackagePreflight({true, true, 6 * GiB, {}});
    assert(comfyCpu.ready && comfyCpu.gpuSummary.find(L"CPU-only") != std::wstring::npos);
    const auto comfyLowDisk = NativeEvaluateComfyPackagePreflight(
        {true, true, 2 * GiB - 1, {L"NVIDIA GeForce RTX 4080"}});
    assert(!comfyLowDisk.ready && comfyLowDisk.blocker.find(L"2 GiB") != std::wstring::npos);
    const auto comfyLegacyWindows = NativeEvaluateComfyPackagePreflight(
        {true, false, 6 * GiB, {L"NVIDIA GeForce RTX 4080"}});
    assert(!comfyLegacyWindows.ready && comfyLegacyWindows.blocker.find(L"Windows 10") != std::wstring::npos);
    const auto comfy32Bit = NativeEvaluateComfyPackagePreflight(
        {false, true, 6 * GiB, {L"NVIDIA GeForce RTX 4080"}});
    assert(!comfy32Bit.ready && comfy32Bit.blocker.find(L"64-bit") != std::wstring::npos);
    const auto comfyAlternateBuildLocation = NativeEvaluateComfyPackagePreflight(
        {true, true, 2 * GiB, {L"NVIDIA GeForce RTX 4080"}});
    assert(comfyAlternateBuildLocation.ready &&
           comfyAlternateBuildLocation.gpuSummary.find(L"4.85 GiB") != std::wstring::npos);

    PWSTR programFilesValue = nullptr;
    assert(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_ProgramFiles, KF_FLAG_DEFAULT, nullptr, &programFilesValue)));
    const std::filesystem::path programFiles(programFilesValue);
    CoTaskMemFree(programFilesValue);
    assert(MayaBootstrapPathUnderProgramFiles(programFiles / L"Maya-XS"));
    assert(MayaBootstrapPathUnderProgramFiles(programFiles / L"mAyA-xS"));
    assert(!MayaBootstrapPathUnderProgramFiles(programFiles));
    assert(!MayaBootstrapPathUnderProgramFiles(programFiles.parent_path() /
        (programFiles.filename().wstring() + L" Backup") / L"Maya-XS"));
    assert(!MayaBootstrapPathUnderProgramFiles(programFiles / L".." / L"Windows" / L"Maya-XS"));
    assert(NativeMayaInstallTargetFromParent(L"C:\\Program Files") ==
           std::filesystem::path(L"C:\\Program Files\\Maya"));
    assert(NativeMayaInstallTargetFromParent(L"D:\\Models\\Maya-XS") ==
           std::filesystem::path(L"D:\\Models\\Maya-XS"));
    assert(NativeMayaInstallPathEndsWithProductFolder(L"D:\\Models\\mAyA-xS"));
    assert(NativeChatModelButtonName("deepseek-v4.1-flash") == "DeepSeek V4.1 Flash");
    assert(NativeChatModelButtonName("deepseek-v4.1-flash-abliterated") == "DeepSeek V4.1 Flash Abliterated");
    assert(NativeBrokerModeSwitchTarget(false));
    assert(!NativeBrokerModeSwitchTarget(true));
    assert(!NativeBrokerModeSwitchTarget(true, true, true));
    assert(NativeBrokerModeSwitchTarget(false, true, false));
    assert(!NativeBrokerModeSwitchTarget(false, false, true));
    assert(NativeBrokerModeSwitchTarget(false, false, false));
    assert(std::string_view(NativeBrokerModeSwitchOperation(true)) == "enable");
    assert(std::string_view(NativeBrokerModeSwitchOperation(false)) == "switch-to-maya");
    assert(std::string_view(NativeBrokerModeSwitchOperation(false, true, false, false)) == "switch-to-maya");
    assert(std::string_view(NativeBrokerModeSwitchOperation(false, false, true, true)) == "disable");
    assert(NativeBrokerModeSwitchOperation(false, false, false, true) == nullptr);
    assert(NativeBrokerModeSwitchOperation(false, false, true, false) == nullptr);
    assert(std::string_view(NativeBrokerModeSwitchOperation(true, false, false, false)) == "enable");
    for (const auto operation : {"snapshot", "status", "accounts", "tree", "gallery", "preflight"})
        assert(NativeBrokerModeSwitchCanWaitForBrokerOperation(operation));
    for (const auto operation : {"enable", "disable", "download", "account-add", "media-generate"})
        assert(!NativeBrokerModeSwitchCanWaitForBrokerOperation(operation));
    assert(NativeBrokerModeSwitchMayProceedAfterStatus("ready", false, true));
    assert(!NativeBrokerModeSwitchMayProceedAfterStatus("ready", false, false));
    assert(!NativeBrokerModeSwitchMayProceedAfterStatus("ready", true, true));
    assert(!NativeBrokerModeSwitchMayProceedAfterStatus("disabled", false, true));
    assert(!NativeBrokerModeSwitchMayProceedAfterStatus("unknown", false, true));
    assert(NativeBrokerSwitchControlEnabled(false, false, false, false));
    assert(!NativeBrokerSwitchControlEnabled(true, false, false, false));
    assert(!NativeBrokerSwitchControlEnabled(false, true, false, false));
    assert(!NativeBrokerSwitchControlEnabled(false, false, true, false));
    assert(!NativeBrokerModeSwitchBlocksBackgroundStatusPoll(false, false, false, false));
    assert(NativeBrokerModeSwitchBlocksBackgroundStatusPoll(true, false, false, false));
    assert(NativeBrokerModeSwitchBlocksBackgroundStatusPoll(false, true, false, false));
    assert(NativeBrokerModeSwitchBlocksBackgroundStatusPoll(false, false, true, false));
    assert(NativeBrokerModeSwitchBlocksBackgroundStatusPoll(false, false, false, true));
    assert(!NativeBrokerSwitchControlEnabled(false, false, false, true));
    assert(NativeBrokerWorkerTimeoutMs("disable") == 32U * 60U * 1000U);
    assert(NativeBrokerWorkerTimeoutMs("switch-to-maya") == 32U * 60U * 1000U);
    assert(NativeBrokerWorkerTimeoutMs("enable") == 4U * 60U * 60U * 1000U);
    assert(NativeBrokerWorkerTimeoutMs("download") == 3U * 60U * 60U * 1000U);
    assert(NativeBrokerWorkerTimeoutMs("status") == 180U * 1000U);
    const int expandedNav[] = {0, 1, 2, 3, 4, 5, 6, 10, 11, 12, 8, 9, 7};
    const int collapsedNav[] = {0, 1, 2, 3, 7};
    for (int i = 0; i < (int)std::size(expandedNav); ++i)
        assert(NativeSidebarNavIndexAt(i, true) == expandedNav[i]);
    for (int i = 0; i < (int)std::size(collapsedNav); ++i)
        assert(NativeSidebarNavIndexAt(i, false) == collapsedNav[i]);
    assert(NativeSettingsMenuExpandedAfterClick(false, false));
    assert(NativeSettingsMenuExpandedAfterClick(false, true));
    assert(!NativeSettingsMenuExpandedAfterClick(true, true));
    assert(NativeSettingsMenuExpandedAfterClick(true, false));
    assert(NativeSettingsMenuClickNavigatesHome(false));
    assert(!NativeSettingsMenuClickNavigatesHome(true));
    assert(BrokerStopServiceExited(true, true));
    assert(!BrokerStopServiceExited(true, false));
    assert(!BrokerStopServiceExited(false, true));
    assert(BrokerStopShouldStartMaya(true, false));
    assert(BrokerStopShouldStartMaya(false, true));
    assert(!BrokerStopShouldStartMaya(false, false));
    assert(BrokerStopMayaStateRestored(true, false, true, true, true, true, false));
    assert(BrokerStopMayaStateRestored(true, false, true, true, false, false, false));
    assert(!BrokerStopMayaStateRestored(true, false, true, true, true, false, false));
    assert(!BrokerStopMayaStateRestored(true, false, false, true, true, true, false));
    assert(BrokerStopMayaStateRestored(false, false, false, false, false, false, true));
    assert(!BrokerStopMayaStateRestored(false, false, false, false, false, false, false));
    assert(BrokerStopMayaStateRestored(false, true, true, true, false, true, false));
    assert(!BrokerStopMayaStateRestored(false, true, false, true, false, true, false));
    assert(!BrokerStopMayaStateRestored(false, true, true, false, false, true, false));
    assert(!BrokerStopMayaStateRestored(false, true, true, true, false, false, false));
    assert(MayaUpdateOnlyVersionConflict("ead92c80\n100644 1 VERSION\nAuto-merging VERSION\nCONFLICT (content): Merge conflict in VERSION\n"));
    assert(!MayaUpdateOnlyVersionConflict("CONFLICT (content): Merge conflict in VERSION\nCONFLICT (content): Merge conflict in src/file.cpp\n"));
    assert(!MayaUpdateOnlyVersionConflict("CONFLICT (modify/delete): VERSION deleted in Maya\n"));
    assert(!MayaUpdateOnlyVersionConflict("Git command failed without conflict details\n"));
    assert(MayaUpdateManagerFallbackForBlocker("Local tracked changes conflict with Maya v1.1.88; the source was not changed."));
    assert(!MayaUpdateManagerFallbackForBlocker("Maya's CUDA dependency preflight failed."));
    assert(MayaUpdateCheckBrokerMediaGateFallback("Maya is reserved for a media job. Retry after the Broker restores the model."));
    assert(!MayaUpdateCheckBrokerMediaGateFallback("Maya Broker is changing its engine state; retry shortly."));
    assert(!MayaUpdateCheckBrokerMediaGateFallback("Maya's update endpoint could not be reached."));

    assert(NativePageScrollLimit(690, 700) == 0);
    assert(NativePageScrollLimit(740, 700) == 40);
    assert(NativePageContentAbsoluteBottom(80, 120) == 200);
    assert(NativePageContentAbsoluteBottom(200, 0) == 200);
    assert(NativePageScrollClamp(55, 40) == 40);
    assert(NativePageScrolledY(92, 40, true) == 92);
    assert(NativePageScrolledY(150, 40, false) == 110);
    assert(!NativePageChildCanScrollVertically(0, 0, 100, 20, 120));
    assert(NativePageChildCanScrollVertically(10, 0, 100, 20, 120));
    assert(NativePageChildCanScrollVertically(80, 0, 100, 20, -120));
    assert(!NativePageChildCanScrollVertically(81, 0, 100, 20, -120));
    assert(NativePageHeaderBottom == 136);
    assert(NativePageGenericContentTop == 150 && NativePageGenericContentTop > NativePageHeaderBottom);
    assert(NativePageScrollViewportTop(false) == NativePageHeaderBottom);
    assert(NativePageScrollViewportTop(true) == NativePageHeaderBottom);
    assert(NativePageScrollViewportTopForScale(false, 760) == NativePageHeaderBottom);
    assert(NativePageScrollViewportTopForScale(true, 760) == NativePageHeaderBottom);
    assert(NativePageScrollViewportTopForScale(true, 900) == NativePageHeaderBottom);
    assert(NativePageScrollViewportTopForScale(true, 1000) == NativePageHeaderBottom);
    assert(NativePageScrollTrackTop(false) == NativePageHeaderBottom + 18);
    assert(NativePageScrollTrackTop(true) == NativePageHeaderBottom + 18);
    assert(NativePageScrollTrackTopForScale(false, 760) == 150);
    assert(NativePageScrollTrackTopForScale(true, 760) == 150);
    assert(NativePageScrollTrackTopForScale(true, 1000) == NativePageHeaderBottom + 18);
    assert(NativePageViewportHeight(720) == 562);
    assert(NativePageViewportHeight(720, NativePageScrollViewportTop(true)) == 562);
    const auto genericHeaderGap = NativePageClipChildRegion(
        NativePageHeaderBottom, NativePageGenericContentTop, NativePageScrollViewportTop(true), 700);
    assert(genericHeaderGap.visible && genericHeaderGap.full);
    const auto genericContent = NativePageClipChildRegion(
        NativePageGenericContentTop, NativePageGenericContentTop + 50,
        NativePageScrollViewportTop(true), 700);
    assert(genericContent.visible && genericContent.full && genericContent.top == 0 && genericContent.bottom == 50);
    const auto topClip = NativePageClipChildRegion(100, 300, NativePageHeaderBottom, 280);
    assert(topClip.visible && !topClip.full && topClip.top == 36 && topClip.bottom == 180);
    const int smallDisplaySettingsTop = NativePageScrollViewportTopForScale(true, 760);
    const auto smallDisplayScrolledClip = NativePageClipChildRegion(
        NativePageScrolledY(smallDisplaySettingsTop, 30, false),
        NativePageScrolledY(smallDisplaySettingsTop + 50, 30, false),
        smallDisplaySettingsTop, 700);
    assert(smallDisplaySettingsTop == NativePageHeaderBottom);
    assert(smallDisplayScrolledClip.visible && !smallDisplayScrolledClip.full &&
           smallDisplayScrolledClip.top == 30 && smallDisplayScrolledClip.bottom == 50);
    const auto fullClip = NativePageClipChildRegion(150, 200, NativePageScrollViewportTop(true), 700);
    assert(fullClip.visible && fullClip.full && fullClip.top == 0 && fullClip.bottom == 50);
    const auto scrolledOut = NativePageClipChildRegion(
        NativePageScrolledY(150, 80, false), NativePageScrolledY(200, 80, false),
        NativePageScrollViewportTop(true), 700);
    const auto restored = NativePageClipChildRegion(150, 200, NativePageScrollViewportTop(true), 700);
    assert(!scrolledOut.visible && restored.visible && restored.full);
    assert(NativePageWheelBubbles(true, false, false));
    assert(!NativePageWheelBubbles(false, false, false));
    assert(!NativePageWheelBubbles(true, true, false));
    assert(!NativePageWheelBubbles(true, false, true));
    const auto clipped = NativePageClipChild(110, 150, NativePageHeaderBottom, 700);
    assert(clipped.visible && clipped.top == NativePageHeaderBottom && clipped.bottom == 150);
    assert(!NativePageClipChild(90, 120, NativePageHeaderBottom, 700).visible);
    assert(ThoughtLinkRequestsCollapse(true));
    assert(!ThoughtLinkRequestsCollapse(false));
    assert(!ThoughtLinkEventIsDuplicate(false, 0, "", 42, "chat:0"));
    assert(ThoughtLinkEventIsDuplicate(true, 42, "chat:0", 42, "chat:0"));
    assert(!ThoughtLinkEventIsDuplicate(true, 42, "chat:0", 43, "chat:0"));
    assert(!ThoughtLinkEventIsDuplicate(true, 42, "chat:0", 42, "chat:1"));

    long thoughtSectionStart = 2, thoughtSectionEnd = 34;
    long hideLinkStart = 25, hideLinkEnd = 39;
    ShiftThoughtRangeAfterInsert(thoughtSectionStart, thoughtSectionEnd, 16, 8);
    ShiftThoughtRangeAfterInsert(hideLinkStart, hideLinkEnd, 16, 8);
    assert(thoughtSectionStart == 2 && thoughtSectionEnd == 42);
    assert(hideLinkStart == 33 && hideLinkEnd == 47);

    std::set<std::string> expandedThoughts, collapsedThoughts;
    const std::string thoughtKey = "chat:0";
    SetThoughtExpansion(expandedThoughts, collapsedThoughts, thoughtKey, true);
    SetThoughtExpansion(expandedThoughts, collapsedThoughts, thoughtKey, false);
    const bool duplicateHideEvent = ThoughtLinkEventIsDuplicate(
        true, 42, thoughtKey, 42, thoughtKey);
    if (!duplicateHideEvent)
        SetThoughtExpansion(expandedThoughts, collapsedThoughts, thoughtKey, true);
    assert(!ThoughtIsExpanded(expandedThoughts, collapsedThoughts, thoughtKey, false));

    const NativeWindowRect monitor2Work{1920, 0, 3200, 720};
    const NativeWindowRect restoredAcrossDisplays{1920, 0, 3360, 960};
    const auto monitor2Fit = NativeClampWindowToWorkArea(restoredAcrossDisplays, monitor2Work);
    assert(monitor2Fit.left >= monitor2Work.left && monitor2Fit.top >= monitor2Work.top);
    assert(monitor2Fit.right <= monitor2Work.right && monitor2Fit.bottom <= monitor2Work.bottom);
    assert(monitor2Fit.right - monitor2Fit.left == 1280);
    assert(monitor2Fit.bottom - monitor2Fit.top == 720);
    const auto contained = NativeClampWindowToWorkArea({1950, 24, 2800, 620}, monitor2Work);
    assert(contained.left == 1950 && contained.top == 24 && contained.right == 2800 && contained.bottom == 620);
    const auto monitor2Minimum = NativeClampMinimumWindowSize({1440, 960}, monitor2Work);
    assert(monitor2Minimum.width == 768 && monitor2Minimum.height == 432);
    const NativeWindowRect monitor2ResizeWork{1920, 0, 3200, 680};
    const auto monitor2ResizeMinimum = NativeClampMinimumWindowSize({976, 644}, monitor2ResizeWork);
    const auto monitor2ResizeMaximum = NativeMonitorMaximumTrackSize(monitor2ResizeWork);
    assert(monitor2ResizeMinimum.width == 768 && monitor2ResizeMinimum.height == 408);
    assert(monitor2ResizeMinimum.width < monitor2ResizeMaximum.width &&
           monitor2ResizeMinimum.height < monitor2ResizeMaximum.height);
    const NativeWindowRect monitor3Work{3840, 0, 5200, 728};
    const auto monitor3ResizeMinimum = NativeClampMinimumWindowSize({976, 644}, monitor3Work);
    const auto monitor3ResizeMaximum = NativeMonitorMaximumTrackSize(monitor3Work);
    assert(monitor3ResizeMinimum.width == 816 && monitor3ResizeMinimum.height == 436);
    assert(monitor3ResizeMinimum.width < monitor3ResizeMaximum.width &&
           monitor3ResizeMinimum.height < monitor3ResizeMaximum.height);
    const auto monitor1Track = NativeMonitorMaximumTrackSize({0, 0, 1920, 1040});
    assert(monitor1Track.width == 1920 && monitor1Track.height == 1040);
    const auto monitor2Track = NativeMonitorMaximumTrackSize({1920, 0, 3200, 720});
    assert(monitor2Track.width == 1280 && monitor2Track.height == 720);
    assert(monitor2Track.width < 3200 - 1920 + 1360);
    const auto monitor3Track = NativeMonitorMaximumTrackSize({3840, 0, 5200, 768});
    assert(monitor3Track.width == 1360 && monitor3Track.height == 768);
    const auto insetWorkTrack = NativeMonitorMaximumTrackSize({1920, 28, 3200, 680});
    assert(insetWorkTrack.width == 1280 && insetWorkTrack.height == 652);
    const auto monitor1Initial = NativeInitialWindowRect({0, 0, 1920, 1040}, {1440, 960});
    assert(monitor1Initial.right - monitor1Initial.left == 1440);
    assert(monitor1Initial.bottom - monitor1Initial.top == 960);
    const auto monitor2Initial = NativeInitialWindowRect({1920, 0, 3200, 720}, {1440, 960});
    assert(monitor2Initial.left >= 1920 && monitor2Initial.top >= 0);
    assert(monitor2Initial.right <= 3200 && monitor2Initial.bottom <= 720);
    assert(monitor2Initial.right - monitor2Initial.left == 1216);
    assert(monitor2Initial.bottom - monitor2Initial.top == 684);
    const auto monitor3Initial = NativeInitialWindowRect({3840, 0, 5200, 768}, {1440, 960});
    assert(monitor3Initial.left >= 3840 && monitor3Initial.top >= 0);
    assert(monitor3Initial.right <= 5200 && monitor3Initial.bottom <= 768);
    assert(monitor3Initial.right - monitor3Initial.left == 1292);
    assert(monitor3Initial.bottom - monitor3Initial.top == 729);

    const std::filesystem::path profilePath = L"C:\\Maya\\maya-ds4.json";
    const Json profile = {
        {"model_name", "deepseek-v4.1-flash"},
        {"exe", "maya-ds4.exe"},
        {"args", Json::array({"--pack", "C:/Maya/models/DeepSeek", "--max-context", "272000"})},
        {"env", Json{{"HF_TOKEN", "must-not-be-copied"}}}
    };
    const auto discovered = NativeLocalModelProfileRecord(profilePath, profile,
                                                           "maya-ds4-abliterated.json", true);
    assert(discovered.is_object());
    assert(discovered.value("model", std::string()) == "deepseek-v4.1-flash");
    assert(discovered.value("file", std::string()) == "maya-ds4.json");
    assert(discovered.value("ok", false));
    assert(discovered.value("broker_external_profile", false));
    assert(discovered.value("folder", std::string()) == "C:/Maya/models/DeepSeek");
    assert(discovered.dump().find("must-not-be-copied") == std::string::npos);
    assert(!ModelSwitchEnabled(discovered, false, false));
    assert(!ModelDeleteEnabled(discovered, Json::array({discovered}), false));
    assert(!ModelSettingsButtonEnabled(discovered));

    Json response = {{"models", Json::array({Json{{"file", "maya-ds4-abliterated.json"}}})}};
    Json added = NativeMergeModelProfileRecords(response, {discovered});
    assert(added["models"].size() == 2);
    assert(NativeMergeModelProfileRecords(added, {discovered})["models"].size() == 2);

    char mayaRoot[32768]{};
    const DWORD mayaRootLength = GetEnvironmentVariableA(
        "MAYA_XS_ROOT", mayaRoot, static_cast<DWORD>(sizeof(mayaRoot)));
    if (mayaRootLength > 0 && mayaRootLength < sizeof(mayaRoot))
    {
        const auto local = NativeMergeLocalModelProfiles(
            Json{{"models", Json::array({Json{{"file", "maya-ds4-abliterated.json"},
                                            {"model", "deepseek-v4.1-flash-abliterated"},
                                            {"running", true}}})}},
            std::filesystem::path(mayaRoot), "maya-ds4-abliterated.json");
        bool standardFound = false, standardReady = false, abliteratedFound = false;
        for (const auto &model : local["models"])
        {
            const auto file = model.value("file", std::string());
            if (file == "maya-ds4.json")
            {
                standardFound = true;
                standardReady = model.value("ok", false) &&
                    model.value("model", std::string()) == "deepseek-v4.1-flash";
            }
            abliteratedFound = abliteratedFound || file == "maya-ds4-abliterated.json";
        }
        assert(standardFound && standardReady && abliteratedFound && local["models"].size() == 2);
    }

    std::cout << "ui-midcheck-smokes=passed\n";
}
