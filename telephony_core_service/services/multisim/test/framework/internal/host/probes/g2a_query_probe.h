#ifndef SIM_HOST_G2A_QUERY_PROBE_H
#define SIM_HOST_G2A_QUERY_PROBE_H
namespace SimHost {
/**
 * @brief Read-only attachment/query observations for Legacy Core/Manager linkage.
 */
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
/**
 * @brief Probes real Core, manager query, and EXT behavior without OnInit.
 *
 * @param[in] vendorBoundaryEnabled Whether the controlled EXT boundary is enabled.
 * @return Read-only attachment, query, and ownership observations.
 */
G2aQueryObservation ObserveReadOnlyAttachment(bool vendorBoundaryEnabled);
}
#endif
