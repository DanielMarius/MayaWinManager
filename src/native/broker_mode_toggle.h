#pragma once

#include <cstdint>
#include <string_view>

inline bool NativeBrokerModeSwitchTarget(bool brokerActive) noexcept
{
    return !brokerActive;
}

inline bool NativeBrokerModeSwitchTarget(bool brokerActive, bool mayaOnline,
                                         bool savedBrokerMode) noexcept
{
    // A live session switches to the opposite active runtime. When both are stopped,
    // the same button toggles the saved startup choice without starting anything.
    return brokerActive || mayaOnline ? !brokerActive : !savedBrokerMode;
}

inline const char* NativeBrokerModeSwitchOperation(bool targetBroker) noexcept
{
    // A live Maya-only switch must start Maya even when Broker took over from
    // a stopped state. "disable" remains the explicit restore-prior-state action.
    return targetBroker ? "enable" : "switch-to-maya";
}

inline const char* NativeBrokerModeSwitchOperation(bool targetBroker,
                                                   bool supportsLiveMayaOnlySwitch,
                                                   bool mayaWasRunningBeforeBroker,
                                                   bool modelWasLoadedBeforeBroker) noexcept
{
    if (targetBroker) return "enable";
    if (supportsLiveMayaOnlySwitch) return "switch-to-maya";
    // Older Brokers can still restore Maya when they took over an already
    // running, loaded session. Do not use this fallback if it would leave Maya
    // stopped or unloaded.
    if (mayaWasRunningBeforeBroker && modelWasLoadedBeforeBroker) return "disable";
    return nullptr;
}

inline bool NativeBrokerModeSwitchWaitsForMetrics(bool refreshActive,
                                                  bool metricsInFlight) noexcept
{
    return refreshActive || metricsInFlight;
}

inline bool NativeBrokerStatusPollResponseIsUsable(bool requestSucceeded, bool statusObject,
                                                   bool hasState) noexcept
{
    return requestSucceeded && statusObject && hasState;
}

inline bool NativeBrokerModeSwitchCanWaitForBrokerOperation(std::string_view operation) noexcept
{
    return operation == "snapshot" || operation == "status" || operation == "accounts" ||
           operation == "tree" || operation == "gallery" || operation == "preflight";
}

inline bool NativeBrokerModeSwitchMayProceedAfterStatus(std::string_view state,
                                                        bool mediaLease,
                                                        bool supportsMayaOnlySwitch) noexcept
{
    return state == "ready" && !mediaLease && supportsMayaOnlySwitch;
}

inline bool NativeBrokerSwitchControlEnabled(bool metricsPending, bool waitingForReadOnlyJob,
                                             bool switching, bool updating) noexcept
{
    return !metricsPending && !waitingForReadOnlyJob && !switching && !updating;
}

inline bool NativeBrokerModeSwitchBlocksBackgroundStatusPoll(bool pendingAfterMetrics,
                                                              bool deferred,
                                                              bool pendingAfterStatus,
                                                              bool switching) noexcept
{
    return pendingAfterMetrics || deferred || pendingAfterStatus || switching;
}

inline constexpr uint32_t NativeBrokerWorkerTimeoutMs(std::string_view operation) noexcept
{
    if (operation == "enable") return 4U * 60U * 60U * 1000U;
    // Broker stop may spend 15 minutes releasing ownership and 15 restoring Maya.
    // Leave one additional minute beyond the Worker child timeout.
    if (operation == "disable" || operation == "switch-to-maya") return 32U * 60U * 1000U;
    if (operation == "download") return 3U * 60U * 60U * 1000U;
    return 180U * 1000U;
}
