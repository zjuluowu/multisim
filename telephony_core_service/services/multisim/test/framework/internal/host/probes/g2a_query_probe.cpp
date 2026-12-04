#include "g2a_query_probe.h"
#include <dlfcn.h>
#include <stdexcept>
#include <gmock/gmock.h>
#include "core_service_sim.h"
#include "legacy_sim_query_binding.h"
#include "mock_tel_ril_manager.h"
#include "sim_manager.h"
#include "telephony_ext_wrapper.h"

extern "C" unsigned int SimHostParameterReads();
namespace SimHost {
G2aQueryObservation ObserveReadOnlyAttachment(bool vendorBoundaryEnabled)
{
    using namespace OHOS::Telephony;
    G2aQueryObservation seen {};
    void *vendor = nullptr;
    using ObserveVendor = int (*)();
    ObserveVendor vendorInput = nullptr;
    ObserveVendor vendorCalls = nullptr;
    if (vendorBoundaryEnabled) {
        // An explicit external ABI boundary, loaded by the unmodified production wrapper.
        TELEPHONY_EXT_WRAPPER.InitTelephonyExtWrapper();
        vendor = dlopen("libtelephony_ext_service.z.so", RTLD_NOW | RTLD_NOLOAD);
        if (!vendor) { throw std::runtime_error("Controlled vendor boundary was not loaded"); }
        vendorInput = reinterpret_cast<ObserveVendor>(dlsym(vendor, "SimG2aVendorInput"));
        vendorCalls = reinterpret_cast<ObserveVendor>(dlsym(vendor, "SimG2aVendorCalls"));
        if (!vendorInput || !vendorCalls) { throw std::runtime_error("Controlled vendor evidence exports missing"); }
    }
    auto platformRil = std::make_shared<testing::StrictMock<MockTelRilManager>>();
    std::shared_ptr<ITelRilManager> sharedRil = platformRil;
    const auto referencesBeforeManager = sharedRil.use_count();
    auto producer = std::make_shared<SimManager>(sharedRil); // real production constructor; one Manager.
    seen.simManagerConstructorRetainedRil_ = sharedRil.use_count() == referencesBeforeManager + 1;
    std::shared_ptr<ISimManager> manager = producer;
    std::weak_ptr<ISimManager> originalLifetime = manager;
    CoreServiceSim core;
    seen.simEmptyManagerCount_ = core.GetRealSimCount(); // original macro fallback before Manager publication.
    seen.simFailedAttach_ = !core.AttachReadOnlyQueries(sharedRil);
    core.SetSimManager(manager); // the original publication API, prior to private attachment.
    seen.simOriginalCoreCount_ = core.GetRealSimCount();
    seen.simDirectManagerCount_ = manager->GetRealSimCount();
    seen.simManagerIdentityPreserved_ = core.GetSimManager().get() == manager.get() &&
        !core.GetSimManager().owner_before(manager) && !manager.owner_before(core.GetSimManager());
    seen.simNullBindingRejected_ = !LegacySimQueryBinding::Create(nullptr, sharedRil) &&
        !LegacySimQueryBinding::Create(manager, nullptr);
    auto binding = LegacySimQueryBinding::Create(manager, sharedRil);
    seen.simRilIdentityPreserved_ = binding && binding->MatchesSharedRil(sharedRil) &&
        binding->SharedRil().get() == sharedRil.get();
    seen.simManagerIdentityPreserved_ = seen.simManagerIdentityPreserved_ && binding->MatchesManager(manager) &&
        binding->Manager().get() == manager.get();
    // Same address without the original ownership block must not match. No second object is constructed.
    auto wrongManagerOwner = std::shared_ptr<ISimManager>(manager.get(), [](ISimManager *) {});
    auto wrongRilOwner = std::shared_ptr<ITelRilManager>(sharedRil.get(), [](ITelRilManager *) {});
    seen.simSameAddressDifferentControlBlockRejected_ = !binding->MatchesManager(wrongManagerOwner) &&
        !binding->MatchesSharedRil(wrongRilOwner);
    seen.simBindingCount_ = binding->Read();
    seen.simAttached_ = core.AttachReadOnlyQueries(sharedRil);
    const auto attachedReferences = sharedRil.use_count();
    seen.simFailedReattachClearedBinding_ = !core.AttachReadOnlyQueries(nullptr) &&
        sharedRil.use_count() == attachedReferences - 1 && core.GetRealSimCount() == seen.simDirectManagerCount_;
    core.AttachReadOnlyQueries(sharedRil);
    seen.simRepeatedAttachStable_ = core.AttachReadOnlyQueries(sharedRil) &&
        sharedRil.use_count() == attachedReferences;
    const auto readsBefore = SimHostParameterReads();
    const auto vendorCallsBeforeQuery = vendor ? vendorCalls() : 0;
    seen.simAttachedCoreCount_ = core.GetRealSimCount();
    seen.simAttachedQueryVendorCalls_ = vendor ? vendorCalls() - vendorCallsBeforeQuery : 0;
    core.GetRealSimCount();
    seen.simZeroConfigurationWasReRead_ = SimHostParameterReads() > readsBefore;
    binding.reset();
    wrongManagerOwner.reset();
    producer.reset();
    manager.reset();
    // Replacement is a test fixture only, never a second production assembly path.
    // The old Manager is released before querying the replacement; no OnInit is run.
    auto nextRil = std::make_shared<testing::StrictMock<MockTelRilManager>>();
    std::weak_ptr<ITelRilManager> nextRilLifetime = nextRil;
    auto replacement = std::make_shared<SimManager>(nextRil);
    core.SetSimManager(replacement);
    seen.simNonNullReplacementReleasedOldManager_ = originalLifetime.expired() &&
        core.GetRealSimCount() == seen.simDirectManagerCount_ && core.AttachReadOnlyQueries(nextRil) &&
        core.GetRealSimCount() == seen.simDirectManagerCount_;
    replacement.reset();
    nextRil.reset();
    core.SetSimManager(nullptr); // release replacement publication and attached controls together.
    seen.simReplacementRilReleased_ = nextRilLifetime.expired();
    seen.simResetReleasedOriginalManager_ = originalLifetime.expired();
    seen.simResetCount_ = core.GetRealSimCount();
    seen.simFailedAttach_ = seen.simFailedAttach_ && !core.AttachReadOnlyQueries(sharedRil);
    if (vendor) {
        seen.simVendorInput_ = vendorInput();
        seen.simVendorCalls_ = vendorCalls();
        dlclose(vendor); // the original production wrapper still owns its own handle until process exit.
    }
    return seen;
}
}
