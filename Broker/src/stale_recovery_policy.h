#pragma once

struct BrokerStaleRecoveryEvidence {
    bool brokerFailed = false;
    bool mediaLease = false;
    bool mediaRecoveryAvailable = false;
    bool stopFailed = false;
    bool mediaServerConfirmedStopped = false;
    bool mayaQueueKnown = false;
    bool mayaIdle = false;
    bool mayaHealthKnown = false;
    bool privateProfileOwned = false;
    bool listenerOwnerVerified = false;
};

inline bool BrokerStaleLeaseRecoveryAllowed(const BrokerStaleRecoveryEvidence& evidence) noexcept {
    return evidence.brokerFailed && evidence.mediaLease && evidence.mediaRecoveryAvailable &&
        evidence.stopFailed && evidence.mediaServerConfirmedStopped && evidence.mayaQueueKnown &&
        evidence.mayaIdle && evidence.mayaHealthKnown && evidence.privateProfileOwned &&
        evidence.listenerOwnerVerified;
}
