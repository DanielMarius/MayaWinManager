#pragma once

inline bool BrokerStopServiceExited(bool brokerEndpointGone, bool brokerMutexGone) noexcept
{
    return brokerEndpointGone && brokerMutexGone;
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
