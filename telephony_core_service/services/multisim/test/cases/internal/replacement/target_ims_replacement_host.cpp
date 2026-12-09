// SPDX-License-Identifier: Apache-2.0
/** @file Binds the real CMI consumer to a single Target SO instance for the IMS read scenario. */

#include <dlfcn.h>

#include "core_manager_inner.h"
#include "account/account_store_adapter.h"
#include "ims_replacement_test_host.h"
#include "replacement/unmigrated_sim_manager.h"
#include "../../target/account/discovery/topology_test_ports.h"
#include "../../target/blackbox_learning/two_card_discovery_test_ports.h"
#include "sim_manager_ims_query.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
/** @brief Implements the migrated operation on the fail-fast Host Manager base. */
class TargetImsManager final : public UnmigratedSimManager {
public:
    /**
     * @brief Retains the library instance behind the Manager interface.
     * @param[in] module Non-null result of the original SO factory.
     */
    explicit TargetImsManager(const SimServiceModuleHandle &module) : simQuery_(module) {}

    /** @brief Forwards the original slot and output reference. @see SimManagerImsQuery::QueryImsSwitch */
    int32_t QueryImsSwitch(int32_t slotId, int32_t &preference) override
    {
        return simQuery_.QueryImsSwitch(slotId, preference);
    }
private:
    const SimManagerImsQuery simQuery_;
};

/** @brief Supplies platform error values and records any unexpected notifications. */
class RecordingImsHostPort final : public SimLegacyPrimaryHostPort {
public:
    /** @brief The read-only scenario does not authorize system writes. */
    bool IsSystemCaller(SimLegacyCallerRef) override { return false; }
    /** @brief The read-only scenario does not authorize telephony mutation. */
    bool CanSetTelephonyState(SimLegacyCallerRef) override { return false; }
    /** @brief No Primary mutation is admitted. */
    bool SupportsPrimarySlot(SimSlotId) override { return false; }
    /** @brief Resolves the query's two admission errors. @see SimLegacyPrimaryHostPort::PrimaryError */
    int32_t PrimaryError(SimLegacyPrimaryError error) const override
    {
        switch (error) {
            case SimLegacyPrimaryError::Unavailable:
                return TELEPHONY_ERR_LOCAL_PTR_NULL;
            case SimLegacyPrimaryError::InvalidArgument:
                return TELEPHONY_ERR_ARGUMENT_INVALID;
            default:
                ADD_FAILURE() << "Unexpected compatibility error: " << static_cast<int>(error);
                return TELEPHONY_ERROR;
        }
    }
    /** @brief Records an unexpected request to announce an account change. */
    void NotifyOriginalAccountChanged() override { ++simNotifications_; }

    unsigned simNotifications_ {0};
};

/** @brief Records the production Account adapter's Provider inputs. */
class RecordingImsProviderPort final : public SimAccountMetadataProviderPort {
public:
    /** @brief The external model exposes independent metadata columns. */
    bool HasIndependentMetadataFields() const override { return true; }

    /** @brief Rejects writes in the read-only scenario. @see SimAccountMetadataProviderPort::UpdateAccountField */
    SimAccountMetadataOutcome UpdateAccountField(const SimAccountMetadataOperation &, std::string_view,
        std::string_view, const std::string &, std::string_view, const SimAccountMetadataValue &) override
    {
        ADD_FAILURE() << "IMS query attempted a Provider write";
        return {-1, true, SimEffectKnowledge::NotSent};
    }

    /** @brief Supplies no mutation evidence because the scenario admits only reads. */
    std::optional<SimAccountMetadataEvidence> ReadMetadataEvidence(const SimAccountMetadataOperation &) override
    {
        return std::nullopt;
    }

    /**
     * @brief Records the metadata Provider read and supplies the host-controlled response.
     * @param[in] uri SIM database URI from the adapter.
     * @param[in] predicateColumn ICCID selector from the adapter.
     * @param[in] iccid Predicate value provided by the Account owner.
     * @param[in] field IMS preference column from the adapter.
     * @return Configured external response.
     */
    SimImsPreferenceRead QueryAccountField(std::string_view uri, std::string_view predicateColumn,
        const std::string &iccid, std::string_view field) override
    {
        EXPECT_EQ(uri, "datashare:///com.ohos.simability/sim/sim_info");
        EXPECT_EQ(predicateColumn, "icc_id");
        EXPECT_EQ(field, "ims_switch");
        return simRespond_(iccid);
    }

    // Called by the serial CMI caller while the test Host owns the response model.
    std::function<SimImsPreferenceRead(const std::string &)> simRespond_;
};

/** @brief Owns the real SO instance and the platform ports consumed by the replacement scenario. */
class TargetImsReplacementTestHost final : public ImsReplacementTestHost {
public:
    /** @brief Drains and detaches the published instance before destroying the external ports. */
    ~TargetImsReplacementTestHost() override
    {
        if (simModule_) {
            EXPECT_TRUE(simModule_->StopAcceptingAndDrain());
            CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
            const std::weak_ptr<ISimManager> manager = simManager_;
            simManager_.reset();
            EXPECT_TRUE(manager.expired());
            const std::weak_ptr<SimServiceModule> module = simModule_;
            simModule_.reset();
            EXPECT_TRUE(module.expired());
        }
    }

    /** @brief Creates one real SO graph and publishes its concrete Manager as an interface owner. */
    void Start() override
    {
        ASSERT_NO_FATAL_FAILURE(OpenModule());
        auto concrete = std::make_shared<TargetImsManager>(simModule_);
        simManager_ = concrete;
        EXPECT_EQ(simManager_.get(), static_cast<ISimManager *>(concrete.get()));
        EXPECT_FALSE(simManager_.owner_before(concrete));
        EXPECT_FALSE(concrete.owner_before(simManager_));
        SimManagerPublicationSequence publication(false);
        ASSERT_TRUE(publication.RecordSimInitialization({simManager_, true}));
        CoreManagerInner::GetInstance().OnInit(nullptr, simManager_, nullptr);
        EXPECT_TRUE(publication.ConfirmSimPublished(simManager_));
        // Drop the fixture's SO owner to check that the published Manager itself retains the module.
        const std::weak_ptr<SimServiceModule> module = simModule_;
        simModule_.reset();
        simModule_ = module.lock();
        ASSERT_NE(simModule_, nullptr);
        EXPECT_DEATH(CoreManagerInner::GetInstance().GetSimId(1), "Unmigrated ISimManager method: GetSimId");
    }

    /** @brief Runs the SO drain and retains the Manager for the subsequent closed-entry probe. */
    void Stop() override
    {
        ASSERT_TRUE(simModule_->StopAcceptingAndDrain());
    }

    /** @brief Verifies absence of external mutations and notifications. */
    void ExpectReadOnly() override
    {
        EXPECT_TRUE(simParameters_->simWrites_.empty());
        EXPECT_TRUE(simRadio_->simRequests_.empty());
        EXPECT_TRUE(simOutput_->simEvents_.empty());
        EXPECT_TRUE(simCompletion_->simResults_.empty());
        EXPECT_TRUE(simAccounts_->simWrites_.empty());
        EXPECT_EQ(simHost_->simNotifications_, 0u);
    }

    /** @brief Selects the approved Target no-current-Binding result. */
    bool UsesTargetBindingPolicy() const override { return true; }

private:
    /** @brief Supplies the same confirmed bound account as the Legacy fixture to the public factory. */
    void OpenModule()
    {
        Dl_info loaded {};
        ASSERT_NE(dladdr(reinterpret_cast<const void *>(&CreateSimServiceModule), &loaded), 0);
        ASSERT_NE(loaded.dli_fname, nullptr);
        EXPECT_NE(std::string_view(loaded.dli_fname).find("libtel_sim_service_host.so"), std::string_view::npos);
        SimCoreModulePorts ports;
        ports.simAccountStore_ = simAccounts_;
        ports.simOutput_ = simOutput_;
        ports.simCompletion_ = simCompletion_;
        ports.simRadio_ = simRadio_;
        ports.simScheduler_ = simScheduler_;
        ports.simOwnerDispatch_ = simScheduler_;
        ports.simInitialEvidence_ = MakeTwoCardTestInitialEvidence;
        ports.simPrimaryHost_ = simHost_;
        // The synchronous Provider closure borrows this Host only while the graph is alive.
        simProvider_->simRespond_ = [this](const std::string &iccid) {
            simProviderReads_.push_back(iccid);
            using Mode = SimGuard::ImsReadMode;
            switch (simReadMode_) {
                case Mode::Row:
                    return SimImsPreferenceRead {SimImsPreferenceReadStatus::Value, simProviderValue_};
                case Mode::NoRow:
                    return SimImsPreferenceRead {SimImsPreferenceReadStatus::NoRow, -1};
                case Mode::Failure:
                    return SimImsPreferenceRead {SimImsPreferenceReadStatus::Failed, -1};
            }
            return SimImsPreferenceRead {};
        };
        const std::vector<SimConfirmedSlotAccount> accounts {
            {{{1}, "USIM"}, 1, Account({41}, CARD_B.simDecimal_), Stored({41})}};
        auto slots = MakeTwoCardTestSlots();
        slots.push_back({{2}, SimEndpointKind::Virtual, std::nullopt, std::nullopt,
            SimVisibilityClass::CallerCapabilityRequired, true});
        auto created = CreateSimServiceModule(std::move(ports), {simParameters_, nullptr},
            {std::move(slots), {3, 2, 2, 2, 2}, accounts, simProvider_});
        ASSERT_TRUE(std::holds_alternative<SimServiceModuleHandle>(created));
        simModule_ = std::get<SimServiceModuleHandle>(std::move(created));
        ASSERT_NE(simModule_, nullptr);
        ASSERT_TRUE(simModule_->FindBinding({1}));
        EXPECT_FALSE(simModule_->FindBinding({0}));
    }

    const std::shared_ptr<FakeBlackBoxAccountStore> simAccounts_ = std::make_shared<FakeBlackBoxAccountStore>();
    const std::shared_ptr<FakeBlackBoxParameterPort> simParameters_ = std::make_shared<FakeBlackBoxParameterPort>();
    const std::shared_ptr<FakeBlackBoxRadioPlatformPort> simRadio_ = std::make_shared<FakeBlackBoxRadioPlatformPort>();
    const std::shared_ptr<FakeBlackBoxScheduler> simScheduler_ = std::make_shared<FakeBlackBoxScheduler>();
    const std::shared_ptr<RecordingBlackBoxOutputPort> simOutput_ = std::make_shared<RecordingBlackBoxOutputPort>();
    const std::shared_ptr<RecordingBlackBoxCompletionPort> simCompletion_ =
        std::make_shared<RecordingBlackBoxCompletionPort>();
    const std::shared_ptr<RecordingImsHostPort> simHost_ = std::make_shared<RecordingImsHostPort>();
    const std::shared_ptr<RecordingImsProviderPort> simProvider_ = std::make_shared<RecordingImsProviderPort>();
    SimServiceModuleHandle simModule_;
    std::shared_ptr<ISimManager> simManager_;
};
}

/** @brief Constructs the Target SO Host binding selected by this executable. */
std::unique_ptr<ImsReplacementTestHost> MakeImsReplacementTestHost()
{
    return std::make_unique<TargetImsReplacementTestHost>();
}
}
