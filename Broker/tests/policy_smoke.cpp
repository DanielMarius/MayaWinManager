#include "../src/broker_policy.h"
#include "../src/broker_stop_policy.h"
#include "../src/stale_recovery_policy.h"
#include "../src/media_tool.h"
#include <iostream>
#include <stdexcept>

namespace {

void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

}

int main() {
    using maya_broker::CanTransition;
    using maya_broker::BrokerMayaStateRecovered;
    using maya_broker::BrokerShouldRestoreLoadedMaya;
    using maya_broker::BrokerAllowsRequest;
    using maya_broker::IsBrokerMcpPath;
    using maya_broker::SafeDuringMediaLease;
    using maya_broker::State;
    using maya_broker::MediaRequest;
    using maya_broker::MediaShouldOffloadWeightsToCpu;
    using maya_broker::DeepSeekSlotRetentionEnabled;
    using maya_broker::BrokerProfileWithSlotRetention;
    using ::BrokerStopRequestAllowed;
    using ::BrokerStopRequestCanProceed;
    using ::BrokerStopShouldContinueWaiting;

    Require(DeepSeekSlotRetentionEnabled("1"), "DeepSeek disk-slot retention was not recognized as enabled.");
    Require(!DeepSeekSlotRetentionEnabled("0"), "A disabled DeepSeek disk-slot setting was treated as enabled.");
    Require(!DeepSeekSlotRetentionEnabled("true"), "A non-canonical DeepSeek disk-slot value was treated as enabled.");
    const Json live1214{{"model", "deepseek-v4.1-flash-1214"}};
    Require(maya_broker::BrokerHealthMatchesProfile(live1214, "deepseek-v4.1-flash-1214"),
            "Broker rejected the selected model reported by Maya health.");
    Require(!maya_broker::BrokerHealthMatchesProfile(live1214, "deepseek-v4.1-flash-abliterated"),
            "Broker accepted a different loaded model than the selected profile.");
    Require(!maya_broker::BrokerHealthMatchesProfile(Json::object(), "deepseek-v4.1-flash-1214"),
            "Broker accepted a health response without a model identity.");
    Require(!maya_broker::BrokerHealthMatchesProfile(live1214, ""),
            "Broker accepted an empty selected model identity.");
    const auto continuityEnabled = maya_broker::BrokerSessionContinuityText(true);
    Require(continuityEnabled.find("running Maya API server retains the in-flight transcript in memory") != std::string::npos &&
            continuityEnabled.find("DeepSeek skips saving and restoring slots for ablated requests") != std::string::npos &&
            continuityEnabled.find("Without a matching eligible slot, Maya reads the prompt again") != std::string::npos &&
            continuityEnabled.find("No active KV snapshot is taken") != std::string::npos &&
            continuityEnabled.find("Restarting Maya's API server before the tool returns loses that pending turn") != std::string::npos,
            "Broker session continuity text does not distinguish transcript retention from KV restoration.");
    const auto continuityDisabled = maya_broker::BrokerSessionContinuityText(false);
    Require(continuityDisabled.find("disk-slot restoration is not enabled") != std::string::npos,
            "Broker session continuity text misstated the disabled slot-retention setting.");
    Require(BrokerStopRequestAllowed("ready", false), "A ready Broker refused an explicit stop request.");
    Require(BrokerStopRequestAllowed("failed", true), "A Broker retaining its private Maya runtime refused stop retry.");
    Require(!BrokerStopRequestAllowed("failed", false), "A failed Broker without private Maya accepted a stop retry.");
    Require(!BrokerStopRequestCanProceed("ready", true, true, true),
            "Broker allowed stop to interrupt an active media job even with recovery state present.");
    Require(!BrokerStopRequestCanProceed("failed", true, true, false),
            "Broker allowed shutdown during an unowned/unrecoverable media lease.");
    Require(BrokerStopRequestCanProceed("failed", true, true, true),
            "Broker refused a shutdown request that can recover its owned media process.");
    Require(!BrokerStopRequestCanProceed("failed", false, true, true),
            "Broker allowed media recovery without owning the private Maya runtime.");
    Require(CanTransition(State::failed, State::ready),
            "Broker could not return to ready after verified media recovery.");
    Require(BrokerStopShouldContinueWaiting(false, false, true), "A pending Broker handoff was treated as cancelled.");
    Require(!BrokerStopShouldContinueWaiting(false, false, false), "A cancelled Broker handoff kept the Manager waiting.");
    Require(BrokerStopShouldContinueWaiting(true, false, false), "The Manager stopped waiting before the Broker ownership lock was released.");
    Require(!BrokerStopShouldContinueWaiting(true, true, false), "A completed Broker stop kept the Manager waiting.");
    Require(!DeepSeekSlotRetentionEnabled(""), "An unset DeepSeek disk-slot value was treated as enabled.");

    BrokerStaleRecoveryEvidence recoveryEvidence{true, true, true, true, true, true, true, true, true, true};
    Require(BrokerStaleLeaseRecoveryAllowed(recoveryEvidence),
            "The exact, idle stale Broker recovery case was not admitted.");
    recoveryEvidence.mayaIdle = false;
    Require(!BrokerStaleLeaseRecoveryAllowed(recoveryEvidence),
            "Stale Broker recovery was allowed while Maya was busy.");
    recoveryEvidence.mayaIdle = true;
    recoveryEvidence.listenerOwnerVerified = false;
    Require(!BrokerStaleLeaseRecoveryAllowed(recoveryEvidence),
            "Stale Broker recovery was allowed without verifying the 8082 listener owner.");
    recoveryEvidence.listenerOwnerVerified = true;
    recoveryEvidence.privateProfileOwned = false;
    Require(!BrokerStaleLeaseRecoveryAllowed(recoveryEvidence),
            "Stale Broker recovery was allowed without verifying the private Maya profile.");

    Json selectedProfile{{"name", "selected"}, {"env", {{"MAYA_DS4_SLOT_KEEP", "0"}, {"MAYA_DS4_WARM_CAP_GB", "48"}, {"OTHER_SETTING", "preserve"}}}};
    const Json brokerProfile = BrokerProfileWithSlotRetention(selectedProfile);
    Require(selectedProfile["env"]["MAYA_DS4_SLOT_KEEP"] == "0",
            "Preparing the Broker profile modified the selected Maya profile.");
    Require(selectedProfile["env"]["MAYA_DS4_WARM_CAP_GB"] == "48",
            "The selected Maya warm cap fixture changed unexpectedly.");
    Require(brokerProfile["env"]["MAYA_DS4_SLOT_KEEP"] == "1",
            "The Broker profile did not enable DeepSeek disk-slot retention.");
    Require(brokerProfile["env"]["MAYA_DS4_WARM_CAP_GB"] == "48",
            "Preparing the Broker profile changed the selected CUDA warm cap.");
    Require(brokerProfile["env"]["OTHER_SETTING"] == "preserve",
            "Preparing the Broker profile discarded an unrelated environment setting.");
    const Json profileWithoutEnvironment = BrokerProfileWithSlotRetention(Json{{"name", "selected"}});
    Require(profileWithoutEnvironment["env"]["MAYA_DS4_SLOT_KEEP"] == "1",
            "The Broker profile did not create its own env section when absent.");
    const Json nullEnvironment = BrokerProfileWithSlotRetention(Json{{"env", nullptr}});
    Require(nullEnvironment["env"]["MAYA_DS4_SLOT_KEEP"] == "1",
            "The Broker did not accept a null environment from a Maya profile.");
    bool malformedEnvironmentRejected = false;
    try { (void)BrokerProfileWithSlotRetention(Json{{"env", "invalid"}}); }
    catch (const std::runtime_error&) { malformedEnvironmentRejected = true; }
    Require(malformedEnvironmentRejected, "A malformed Maya profile env section was accepted.");

    MediaRequest imageRequest;
    imageRequest.mode = "image";
    MediaRequest videoRequest;
    videoRequest.mode = "video";
    Require(!MediaShouldOffloadWeightsToCpu(imageRequest), "Image media unexpectedly enabled CPU offload.");
    Require(MediaShouldOffloadWeightsToCpu(videoRequest), "Video media did not enable CPU offload.");

    const Json mediaModel{{"recipe", "test-recipe"}, {"models", {{"checkpoint", "test-file"}}}};
    const auto mediaArgs = [&mediaModel](const std::string& image) {
        return Json{{"prompt", "test"}, {"model", mediaModel}, {"init_image_data_url", image}};
    };
    const auto videoArgs = Json{{"prompt", "test"}, {"model", mediaModel}, {"mode", "video"}};
    const auto videoMediaRequest = maya_broker::ParseMediaRequest(videoArgs);
    Require(videoMediaRequest.payload["output_format"] == "avi",
            "Video generation did not choose the native-player-compatible AVI default.");
    const auto mediaToolDescription = maya_broker::MediaGenerationToolDefinition()["description"].get<std::string>();
    Require(mediaToolDescription.find("DeepSeek skips saving and restoring slots for ablated requests") != std::string::npos &&
            mediaToolDescription.find("Restarting Maya's API server before the tool returns loses that pending turn") != std::string::npos,
            "The MCP media tool description omits the limits of Maya transcript/KV continuity.");
    Require(mediaToolDescription.find("first, middle, and final JPEG frames") != std::string::npos &&
            mediaToolDescription.find("separate local Maya vision review") != std::string::npos,
            "The MCP media tool description omits supported AVI/MJPEG frame review.");
    Require(mediaToolDescription.find("Video-frame inspection is not available") == std::string::npos,
            "The MCP media tool description still claims video review is unavailable.");
    const auto paddedImage = maya_broker::ParseMediaRequest(mediaArgs("data:image/png;base64,YQ=="));
    Require(paddedImage.payload["init_image"] == "data:image/png;base64,YQ==",
            "A correctly padded image data URL changed during validation.");
    const auto unpaddedImage = maya_broker::ParseMediaRequest(mediaArgs("data:image/png;base64,YQ"));
    Require(unpaddedImage.payload["init_image"] == "data:image/png;base64,YQ==",
            "An unpadded valid image data URL was not normalized for the media backend.");
    const auto threeCharacterImage = maya_broker::ParseMediaRequest(mediaArgs("data:image/png;base64,YWE"));
    Require(threeCharacterImage.payload["init_image"] == "data:image/png;base64,YWE=",
            "An unpadded three-character Base64 group was not normalized.");
    const auto invalidMediaImage = [&mediaArgs](const std::string& image) {
        try { (void)maya_broker::ParseMediaRequest(mediaArgs(image)); }
        catch (const std::runtime_error&) { return true; }
        return false;
    };
    Require(invalidMediaImage("data:image/png;base64,Y=Q="), "Internal Base64 padding was accepted.");
    Require(invalidMediaImage("data:image/png;base64,YQ==="), "Excess Base64 padding was accepted.");
    Require(invalidMediaImage("data:image/png;base64,YQ="), "Misplaced Base64 padding was accepted.");
    Require(invalidMediaImage("data:image/png;base64,Y"), "An impossible Base64 group length was accepted.");
    Require(invalidMediaImage("data:image/png;base64,@@=="), "Non-Base64 image payload characters were accepted.");

    Require(CanTransition(State::disabled, State::preflight), "Disabled Broker cannot enter preflight.");
    Require(!CanTransition(State::disabled, State::media_running), "Broker skipped preflight and Maya unload.");
    Require(!BrokerShouldRestoreLoadedMaya(true, false, true),
            "Broker tried to reload Maya when cancellation happened before unload.");
    Require(!BrokerShouldRestoreLoadedMaya(true, true, false),
            "Broker tried to reload Maya while the media server was still running.");
    Require(!BrokerShouldRestoreLoadedMaya(false, true, true),
            "Broker loaded Maya even though it was originally unloaded.");
    Require(BrokerShouldRestoreLoadedMaya(true, true, true),
            "Broker failed to restore Maya after a completed unload and media stop.");
    Require(BrokerMayaStateRecovered(false, false, true, false),
            "Broker marked a healthy, currently unloaded Maya as failed before reading its state.");
    Require(BrokerMayaStateRecovered(false, false, true, true),
            "Broker refused a healthy current model state when no Broker handoff began.");
    Require(!BrokerMayaStateRecovered(false, false, false, false),
            "Broker returned to ready without a healthy, known current model state.");
    Require(BrokerMayaStateRecovered(true, false, true, false),
            "Broker failed to preserve an originally unloaded model state.");
    Require(!BrokerMayaStateRecovered(true, false, true, true),
            "Broker returned to ready after an originally unloaded model changed during handoff.");
    Require(CanTransition(State::ready, State::draining_requests), "Ready Broker cannot drain for a media lease.");
    Require(!CanTransition(State::ready, State::starting_media), "Broker can start media without draining and unloading Maya.");
    Require(CanTransition(State::draining_requests, State::unloading_maya), "Broker cannot unload Maya after draining.");
    Require(!maya_broker::BrokerAllowsRequest(State::failed, false, L"POST", L"/v1/chat/completions"),
            "A failed Broker forwarded API traffic after a media recovery failure.");
    Require(!maya_broker::BrokerAllowsRequest(State::failed, true, L"POST", L"/v1/chat/completions"),
            "A failed Broker forwarded API traffic while retaining a media lease.");
    Require(CanTransition(State::unloading_maya, State::starting_media), "Broker cannot start media after Maya unload.");
    Require(CanTransition(State::media_running, State::stopping_media), "Running media cannot enter shutdown.");
    Require(CanTransition(State::stopping_media, State::restoring_maya), "Broker cannot restore Maya after media shutdown.");
    Require(CanTransition(State::restoring_maya, State::ready), "Broker cannot return to ready after Maya restoration.");
    Require(!CanTransition(State::media_running, State::ready), "Broker bypassed media shutdown and Maya restoration.");
    const State successfulMediaLifecycle[] = {State::ready, State::draining_requests, State::unloading_maya,
        State::starting_media, State::media_running, State::stopping_media, State::restoring_maya, State::ready};
    for (size_t i = 1; i < std::size(successfulMediaLifecycle); ++i)
        Require(CanTransition(successfulMediaLifecycle[i - 1], successfulMediaLifecycle[i]),
                "A successful media job contains an invalid state transition.");
    Require(CanTransition(State::unloading_maya, State::restoring_maya),
            "Broker cannot restore Maya when media startup fails after unload.");
    Require(CanTransition(State::starting_media, State::stopping_media),
            "Broker cannot stop a partially started media server after startup failure.");
    Require(CanTransition(State::stopping_media, State::restoring_maya),
            "Broker cannot restore Maya after media cancellation or shutdown.");

    Require(SafeDuringMediaLease(L"GET", L"/health"), "Read-only health check was blocked during a media lease.");
    Require(SafeDuringMediaLease(L"GET", L"/status"), "Read-only status check was blocked during a media lease.");
    Require(SafeDuringMediaLease(L"GET", L"/v1/models"), "Model listing was blocked during a media lease.");
    Require(SafeDuringMediaLease(L"GET", L"/v1/strata/stream"), "Resumable chat stream was blocked during a media lease.");
    Require(SafeDuringMediaLease(L"POST", L"/v1/strata/cancel"), "Chat cancellation was blocked during a media lease.");
    Require(!SafeDuringMediaLease(L"GET", L"/v1/strata/cancel"), "GET cancellation path was allowed during a media lease.");
    Require(!SafeDuringMediaLease(L"POST", L"/v1/strata/cancel/other"), "A non-exact cancellation path was allowed.");
    Require(!SafeDuringMediaLease(L"GET", L"/v1/chat/completions"), "Chat generation was allowed during a media lease.");
    Require(!SafeDuringMediaLease(L"POST", L"/v1/chat/completions"), "Chat generation was allowed during a media lease.");
    Require(!SafeDuringMediaLease(L"POST", L"/broker/mcp"), "MCP request was allowed during a media lease.");
    Require(BrokerAllowsRequest(State::media_running, true, L"POST", L"/v1/strata/cancel"),
            "A matching chat-cancel route was blocked during a media lease.");
    Require(BrokerAllowsRequest(State::media_running, true, L"GET", L"/v1/strata/stream"),
            "A resumable chat stream was blocked during a media lease.");
    Require(!BrokerAllowsRequest(State::media_running, true, L"POST", L"/v1/chat/completions"),
            "The Broker allowed a new chat while media owns the GPU.");
    Require(!BrokerAllowsRequest(State::starting_maya, false, L"POST", L"/v1/strata/cancel"),
            "The Broker allowed a cancel write outside an active media lease.");
    Require(BrokerAllowsRequest(State::ready, false, L"POST", L"/v1/chat/completions"),
            "A ready Maya Broker blocked ordinary chat.");

    Require(IsBrokerMcpPath(L"/broker/mcp"), "Broker MCP path was not recognized.");
    Require(!IsBrokerMcpPath(L"/broker/mcp/other"), "A non-MCP path was recognized as Broker MCP.");

    std::cout << "Broker policy smoke passed: lifecycle ordering, media input validation, media-lease read allowlist, and MCP path match.\n";
    return 0;
}
