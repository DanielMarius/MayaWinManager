#pragma once

#include <string_view>

inline bool BrokerStopServiceExited(bool brokerEndpointGone, bool brokerMutexGone) noexcept
{
    return brokerEndpointGone && brokerMutexGone;
}

inline bool BrokerStopRequestAllowed(std::string_view state, bool privateMaya) noexcept
{
    return state == "ready" || (state == "failed" && privateMaya);
}

inline bool BrokerStopRequestCanProceed(std::string_view state, bool privateMaya,
                                        bool mediaLease, bool mediaRecoveryAvailable) noexcept
{
    if (mediaLease) return state == "failed" && privateMaya && mediaRecoveryAvailable;
    return BrokerStopRequestAllowed(state, privateMaya);
}

inline bool BrokerStopShouldContinueWaiting(bool brokerEndpointGone, bool brokerMutexGone,
                                            bool stopPending) noexcept
{
    if (BrokerStopServiceExited(brokerEndpointGone, brokerMutexGone)) return false;
    return brokerEndpointGone || stopPending;
}

inline bool BrokerStopShouldStartMaya(bool mayaWasRunning, bool ensureMayaRunning) noexcept
{
    return mayaWasRunning || ensureMayaRunning;
}

inline bool BrokerStopMayaStateRestored(bool mayaWasRunning, bool ensureMayaRunning,
                                        bool mayaReady, bool modelStateKnown,
                                        bool mayaWasLoaded, bool mayaIsLoaded,
                                        bool mayaProcessGone) noexcept
{
    if (!BrokerStopShouldStartMaya(mayaWasRunning, ensureMayaRunning))
        return mayaProcessGone;
    if (!mayaReady) return false;
    if (mayaWasRunning)
        return modelStateKnown && mayaWasLoaded == mayaIsLoaded;
    // A direct Maya-only switch starts the selected Maya profile normally.
    return ensureMayaRunning && modelStateKnown && mayaIsLoaded;
}
