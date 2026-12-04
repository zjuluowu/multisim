#ifndef SIM_HOST_G2A_QUERY_PROBE_H
#define SIM_HOST_G2A_QUERY_PROBE_H
namespace SimHost {
struct G2aQueryObservation {
    int simEmptyManagerCount_;
    int simDirectManagerCount_;
    int simOriginalCoreCount_;
    int simAttachedCoreCount_;
    int simBindingCount_;
    int simResetCount_;
    int simVendorInput_;
    int simVendorCalls_;
    int simAttachedQueryVendorCalls_;
    bool simManagerConstructorRetainedRil_;
    bool simNullBindingRejected_;
    bool simAttached_;
    bool simFailedAttach_;
    bool simManagerIdentityPreserved_;
    bool simRilIdentityPreserved_;
    bool simSameAddressDifferentControlBlockRejected_;
    bool simResetReleasedOriginalManager_;
    bool simZeroConfigurationWasReRead_;
    bool simFailedReattachClearedBinding_;
    bool simRepeatedAttachStable_;
    bool simNonNullReplacementReleasedOldManager_;
    bool simReplacementRilReleased_;
};
// Real CoreServiceSim, SimManager constructor/query and EXT execute. This does not call Manager::OnInit.
G2aQueryObservation ObserveReadOnlyAttachment(bool vendorBoundaryEnabled);
}
#endif
