#pragma once

#include <stdexcept>
#include <string>
#include <string_view>

namespace maya_broker {

constexpr bool DeepSeekSlotRetentionEnabled(std::string_view value) noexcept {
    return value == "1";
}

template <typename Health>
bool BrokerHealthMatchesProfile(const Health& health, std::string_view expectedModel) {
    if (expectedModel.empty() || !health.is_object()) return false;
    const auto model = health.find("model");
    return model != health.end() && model->is_string() &&
        model->template get<std::string>() == expectedModel;
}

inline std::string BrokerSessionContinuityText(bool slotRetentionEnabled) {
    std::string text = slotRetentionEnabled
        ? "MAYA_DS4_SLOT_KEEP=1 is enabled in the Broker-only profile. DeepSeek skips saving and restoring slots for ablated requests. Eligible matching non-ablated slots may restore from disk. "
        : "MAYA_DS4_SLOT_KEEP=1 is disabled for this profile, so disk-slot restoration is not enabled. ";
    text += "For Maya's own MCP call, the running Maya API server retains the in-flight transcript in memory and prepares a fresh prompt after the tool returns. Without a matching eligible slot, Maya reads the prompt again. No active KV snapshot is taken. Restarting Maya's API server before the tool returns loses that pending turn. External API clients must retain and replay their own history.";
    return text;
}

constexpr bool BrokerShouldRestoreLoadedMaya(bool mayaWasLoaded, bool unloadAttempted,
                                             bool mediaStopped) noexcept {
    return mayaWasLoaded && unloadAttempted && mediaStopped;
}

constexpr bool BrokerMayaStateRecovered(bool originalStateKnown, bool mayaWasLoaded,
                                         bool currentStateKnown, bool mayaIsLoaded) noexcept {
    return currentStateKnown && (!originalStateKnown || mayaWasLoaded == mayaIsLoaded);
}

template <typename Profile>
Profile BrokerProfileWithSlotRetention(Profile profile) {
    if (!profile.is_object())
        throw std::runtime_error("The selected Maya profile must be an object for Broker mode.");
    if (profile.contains("env") && !profile["env"].is_null() && !profile["env"].is_object())
        throw std::runtime_error("The selected Maya profile env must be an object for Broker mode.");
    profile["env"]["MAYA_DS4_SLOT_KEEP"] = "1";
    return profile;
}

// States are deliberately explicit: a Broker must never start a media runtime
// before Maya has confirmed its model is unloaded.
enum class State {
    disabled,
    preflight,
    starting_maya,
    ready,
    draining_requests,
    unloading_maya,
    starting_media,
    media_running,
    stopping_media,
    restoring_maya,
    stopping,
    failed
};

constexpr bool CanTransition(State from, State to) noexcept {
    switch (from) {
    case State::disabled:
        return to == State::preflight;
    case State::preflight:
        return to == State::starting_maya || to == State::ready || to == State::failed || to == State::disabled;
    case State::starting_maya:
        return to == State::ready || to == State::failed || to == State::stopping;
    case State::ready:
        return to == State::draining_requests || to == State::stopping || to == State::failed;
    case State::draining_requests:
        return to == State::unloading_maya || to == State::ready || to == State::failed;
    case State::unloading_maya:
        return to == State::starting_media || to == State::restoring_maya || to == State::failed;
    case State::starting_media:
        return to == State::media_running || to == State::stopping_media || to == State::restoring_maya || to == State::failed;
    case State::media_running:
        return to == State::stopping_media || to == State::failed;
    case State::stopping_media:
        return to == State::restoring_maya || to == State::failed;
    case State::restoring_maya:
        return to == State::ready || to == State::failed;
    case State::stopping:
        return to == State::disabled || to == State::failed;
    case State::failed:
        return to == State::preflight || to == State::ready || to == State::stopping || to == State::disabled;
    }
    return false;
}

// While a media process owns the GPU, permit read-only status/stream paths and
// Maya's exact cancel endpoint so an in-flight resumable chat can stop its MCP
// tool call. All other writes remain gated, including model load/unload calls.
constexpr bool SafeDuringMediaLease(std::wstring_view method, std::wstring_view path) noexcept {
    if (method == L"POST" && path == L"/v1/strata/cancel") return true;
    if (method != L"GET") return false;
    return path == L"/health" || path == L"/metrics" || path == L"/status" ||
           path == L"/api/ps" || path == L"/api/tags" || path == L"/models/sse" ||
           path == L"/v1/models" || path == L"/v1/strata/stream";
}

constexpr bool BrokerAllowsRequest(State state, bool mediaLease, std::wstring_view method,
                                   std::wstring_view path) noexcept {
    if (mediaLease && !SafeDuringMediaLease(method, path)) return false;
    if (state != State::ready &&
        !(method == L"GET" && SafeDuringMediaLease(L"GET", path)) &&
        !(mediaLease && method == L"POST" && path == L"/v1/strata/cancel"))
        return false;
    return true;
}

constexpr bool IsBrokerMcpPath(std::wstring_view path) noexcept {
    return path == L"/broker/mcp";
}

} // namespace maya_broker
