// SPDX-License-Identifier: Apache-2.0
/** @file Connects the common CMI scenario to the original Legacy card and Provider fixture. */

#include "ims_replacement_test_host.h"
#include "hisysevent.h"
#include "primary_environment.h"
#include "sim_replacement_host_lifecycle.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
/** @brief Publishes an initialized Legacy Manager and exposes its real Provider boundary. */
class LegacyImsReplacementTestHost final : public ImsReplacementTestHost {
public:
    /** @brief Releases only after the coordinated Manager publication and Legacy graph have drained. */
    ~LegacyImsReplacementTestHost() override
    {
        if (simEnvironment_) {
            EXPECT_TRUE(Stop());
            EXPECT_TRUE(Release());
        }
    }

    /** @brief Waits for the real Legacy account before installing query-specific Provider expectations. */
    void Start() override
    {
        using testing::_;
        ASSERT_FALSE(simEnvironment_);
        const bool emptyStart = simRolePlatform_ && simRolePlatform_->simStartWithoutAccounts_;
        const bool dualCard = simRolePlatform_ && !emptyStart;
        simEnvironment_ = std::make_unique<Sim028Host::PrimaryEnvironment>(false, simRil_, dualCard);
        if (simRolePlatform_) {
            simEnvironment_->simRow_.simCells_[SimData::SIM_ID] = int64_t(DefaultRoleTestPlatform::SECOND_SIM);
            if (dualCard) {
                SeedPersistedRoleColumns(simEnvironment_->simRow_, DefaultRoleTestPlatform::SECOND_SIM);
                SeedPersistedRoleColumns(*simEnvironment_->simCompanionRow_, DefaultRoleTestPlatform::FIRST_SIM);
            }
            simEnvironment_->simParametersDb_[DefaultRoleTestPlatform::DATA_PARAMETER] = RolePlatform().simStoredData_;
            simEnvironment_->simBeforeParameterRead_ = [this](const char *key) {
                if (std::string_view(key) == DefaultRoleTestPlatform::DATA_PARAMETER) {
                    RolePlatform().Record("parameter_read:" + std::string(key));
                }
            };
            if (RolePlatform().simParameterReadResult_ != 0) {
                EXPECT_CALL(simEnvironment_->simParameters_,
                    Read(testing::StrEq(DefaultRoleTestPlatform::DATA_PARAMETER), _, _, _)).WillOnce(
                    [this](auto key, auto, auto, auto) {
                        RolePlatform().Record("parameter_read:" + std::string(key));
                        return RolePlatform().simParameterReadResult_;
                    });
            }
        }
        if (emptyStart) {
            ASSERT_NO_FATAL_FAILURE(StartWithoutAccounts());
        } else {
            ASSERT_TRUE(simEnvironment_->StartLockedCard(
                Sim028Host::PrimaryEnvironment::PublicationOrder::HostLifecycle));
        }
        ASSERT_EQ(simEnvironment_->simCompanionRow_.has_value(), dualCard);
        EXPECT_CALL(*simEnvironment_->simRil_, SetPrimarySlot(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, SetRadioProtocol(_, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, GetRadioProtocol(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, SetActiveSim(_, _, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, GetSimIO(_, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, GetSimStatus(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, SimStkIsReady(_, _)).Times(0);
        if (simRolePlatform_) {
            ConfigureRoleBoundaries();
        } else {
            EXPECT_CALL(*simEnvironment_->simProvider_, Update(_, _, _)).Times(0);
            EXPECT_CALL(simEnvironment_->simIdentity_, WriteParameter(_, _)).Times(0);
            EXPECT_CALL(simEnvironment_->simServices_, Publish(_, _)).Times(0);
        }
        EXPECT_CALL(*simEnvironment_->simProvider_, Query(_, _, _, _)).WillRepeatedly(
            [this](auto &uri, const auto &where, const auto &columns, auto *)
                -> std::shared_ptr<OHOS::DataShare::DataShareResultSet> {
                EXPECT_EQ(uri.ToString(), "datashare:///com.ohos.simability/sim/sim_info");
                EXPECT_TRUE(columns.empty());
                EXPECT_EQ(where.Requests().size(), 1u);
                if (where.Requests().size() != 1u) {
                    return nullptr;
                }
                const auto &predicate = where.Requests().front();
                EXPECT_EQ(predicate.kind, "EqualTo");
                EXPECT_EQ(predicate.field, SimData::ICC_ID);
                const auto [mode, value] =
                    AcceptProviderRead(Sim028Host::ProviderRow::Text(predicate.value.value));
                using Mode = SimGuard::ImsReadMode;
                if (mode == Mode::Failure) {
                    return nullptr;
                }
                if (mode == Mode::NoRow) {
                    return std::make_shared<OHOS::DataShare::DataShareResultSet>(
                        std::vector<std::string> {}, std::vector<OHOS::DataShare::DataShareResultSet::Row> {});
                }
                simEnvironment_->simRow_.simCells_[SimData::IMS_SWITCH] = int64_t(value);
                return simEnvironment_->simRow_.Query(where);
            });
        ++simGeneration_;
        simDrained_ = false;
        ASSERT_TRUE(simLifecycle_.Publish(simEnvironment_->simManager_, simRil_, &simEnvironment_->simCore_));
    }

    /** @see ImsReplacementTestHost::InvokeDefaultRole */
    int32_t InvokeDefaultRole(const std::function<int32_t(CoreManagerInner &)> &invoke) override
    {
        Sim028Host::ObserveCallingThreadDiagnostics([this](const auto &name) {
            RolePlatform().Record(name);
        });
        const auto result = ImsReplacementTestHost::InvokeDefaultRole(invoke);
        Sim028Host::ObserveCallingThreadDiagnostics({});
        return result;
    }

    /** @brief Closes the published Legacy Manager before the common closed-entry query. */
    bool Stop() override
    {
        std::lock_guard<std::mutex> lock(simStopMutex_);
        if (!simEnvironment_ || !simLifecycle_.Published()) {
            return false;
        }
        if (!simLifecycle_.CloseAndWait(std::chrono::seconds(15))) {
            return false;
        }
        if (!simDrained_) {
            simDrained_ = simEnvironment_->simManager_->Stop();
        }
        return simDrained_;
    }

    /** @brief Revokes the CMI/Core publication before the Legacy environment releases the graph. */
    bool Release() override
    {
        if (!simEnvironment_) {
            return true;
        }
        if (!simDrained_) {
            return false;
        }
        if (!simLifecycle_.Revoke()) {
            return false;
        }
        simPreviousManager_ = simEnvironment_->simManager_;
        simEnvironment_.reset();
        return simPreviousManager_.expired();
    }

    /** @brief The Legacy mock expectations reject side effects while the queries run. */
    void ExpectReadOnly() override {}

    /** @brief Selects the original empty-ICCID Provider behavior. */
    bool UsesTargetBindingPolicy() const override { return false; }
    /** @brief Reports the active Legacy Manager without owning it. */
    std::weak_ptr<ISimManager> ManagerLifetime() const override
    {
        return simEnvironment_ ? std::weak_ptr<ISimManager>(simEnvironment_->simManager_) :
            std::weak_ptr<ISimManager> {};
    }
    /** @brief Returns this Host's monotonic backend generation. */
    uint64_t InstanceGeneration() const override { return simGeneration_; }
    /** @brief Confirms that the prior Legacy manager and its graph were released. */
    bool PreviousInstanceExpired() const override { return simPreviousManager_.expired(); }
    /** @brief Confirms that the Host still owns the shared RIL after SIM graph release. */
    bool SharedExternalResourceAlive() const override { return simRil_ != nullptr; }
    /** @brief Returns the stable Host-owned Legacy RIL object identity. */
    uintptr_t SharedExternalResourceIdentity() const override
    {
        return reinterpret_cast<uintptr_t>(simRil_.get());
    }
    /** @brief Rejects stale release using the previous CMI publication generation. */
    bool PreviousGenerationCannotRevoke() const override
    {
        return simLifecycle_.PreviousPublicationCannotRevoke(simLifecycle_.Manager());
    }
    /** @brief Exposes the CMI close milestone without releasing the Legacy graph. */
    bool WaitForAdmissionClosed(std::chrono::milliseconds timeout) override
    {
        return simLifecycle_.WaitForClose(timeout);
    }
    /** @brief Reports the common Host-only consumer readiness state. */
    bool ConsumerReady() const override { return simLifecycle_.Ready(); }

private:
    /**
     * @brief Supplies this account's persisted Provider columns when the Legacy Controller reloads.
     * @param[in,out] row Real account row returned by the controlled Provider.
     * @param[in] simId Persisted account identity the role flags can refer to.
     */
    void SeedPersistedRoleColumns(Sim028Host::ProviderRow &row, int32_t simId)
    {
        row.simCells_[SimData::IS_VOICE_CARD] = int64_t(RolePlatform().simStoredVoice_ == simId);
        row.simCells_[SimData::IS_MESSAGE_CARD] = int64_t(RolePlatform().simStoredSms_ == simId);
    }

    /** @brief Runs original Manager initialization with absent-card replies and an empty Provider. */
    void StartWithoutAccounts()
    {
        using testing::_;
        EXPECT_CALL(*simRil_, GetSimStatus(_, _)).WillRepeatedly([](int slot, const auto &event) {
            auto response = Sim028Host::PrimaryEnvironment::CardStatus(slot, false);
            response->simState = ICC_CARD_ABSENT;
            response->iccid.clear();
            Sim028Host::PrimaryEnvironment::Reply(
                {slot, event->GetOwner(), event->GetInnerEventId(), 0, event->GetParam()}, response);
            return TELEPHONY_ERR_SUCCESS;
        });
        EXPECT_CALL(*simEnvironment_->simProvider_, Query(_, _, _, _)).WillRepeatedly(
            [](auto &, auto &, auto &, auto *) {
                return std::make_shared<OHOS::DataShare::DataShareResultSet>(
                    std::vector<std::string> {}, std::vector<OHOS::DataShare::DataShareResultSet::Row> {});
            });
        simEnvironment_->simCmiPublicationManagedByHost_ = true;
        simEnvironment_->simManager_ = std::make_shared<SimManager>(simRil_);
        ASSERT_TRUE(simEnvironment_->simManager_->OnInit(SIM_SLOT_COUNT_MD + 1));
        ffrt::wait();
        ASSERT_TRUE(SimHost::AwaitSchedulerReadyIdle(std::chrono::seconds(5)));
        for (int slot : {0, 1, 2}) {
            // Legacy leaves the out parameter untouched when the card is absent.
            bool present = false;
            EXPECT_EQ(simEnvironment_->simManager_->HasSimCard(slot, present), TELEPHONY_ERR_SUCCESS);
            EXPECT_FALSE(present);
        }
    }

    /** @brief Routes only the real Legacy platform calls to the shared role Scenario's recorders. */
    void ConfigureRoleBoundaries()
    {
        using testing::_;
        if (!RolePlatform().simStartWithoutAccounts_) {
            EXPECT_EQ(simEnvironment_->simManager_->GetSimId(0), DefaultRoleTestPlatform::FIRST_SIM);
            EXPECT_EQ(simEnvironment_->simManager_->GetSimId(1), DefaultRoleTestPlatform::SECOND_SIM);
            EXPECT_TRUE(simEnvironment_->simManager_->IsSimActive(0));
            EXPECT_TRUE(simEnvironment_->simManager_->IsSimActive(1));
        }
        EXPECT_CALL(simEnvironment_->simIdentity_, WriteParameter(_, _)).WillRepeatedly([this](auto key, auto value) {
            EXPECT_EQ(key, DefaultRoleTestPlatform::DATA_PARAMETER);
            return RolePlatform().WriteData(value);
        });
        EXPECT_CALL(*simEnvironment_->simProvider_, Update(_, _, _)).WillRepeatedly(
            [this](auto &uri, const auto &where, const auto &values) {
                EXPECT_EQ(uri.ToString(), DefaultRoleTestPlatform::ROLE_URI);
                EXPECT_TRUE(where.Requests().empty());
                EXPECT_EQ(values.valuesMap.size(), 2u);
                const auto card = values.valuesMap.find(SimData::CARD_TYPE);
                const auto sim = values.valuesMap.find(SimData::SIM_ID);
                if (card == values.valuesMap.end() || sim == values.valuesMap.end()) {
                    ADD_FAILURE() << "Incomplete role Provider values";
                    return -1;
                }
                return RolePlatform().WriteRole(std::stoi(Sim028Host::ProviderRow::Text(card->second)),
                    std::stoi(Sim028Host::ProviderRow::Text(sim->second)));
            });
        EXPECT_CALL(simEnvironment_->simServices_, Publish(_, _)).WillRepeatedly(
            [this](const auto &event, const auto &info) {
                const auto &want = event.GetWant();
                EXPECT_EQ(event.GetCode(), 1);
                EXPECT_FALSE(info.IsOrdered());
                EXPECT_EQ(want.GetIntParam("slotId", -99), -99);
                const auto &dataAction =
                    OHOS::EventFwk::CommonEventSupport::COMMON_EVENT_SIM_CARD_DEFAULT_DATA_SUBSCRIPTION_CHANGED;
                const bool observeEnvelope =
                    RolePlatform().simObservePlaceholderPublication_ && want.GetAction() == dataAction;
                const std::string identity = observeEnvelope ? "unasserted" :
                    std::to_string(want.GetIntParam("simId", -99));
                RolePlatform().Record("broadcast:" + want.GetAction() + ":" + event.GetData() + ":" + identity);
                return RolePlatform().simPublish_;
            });
    }

    const std::shared_ptr<testing::StrictMock<OHOS::Telephony::MockTelRilManager>> simRil_ =
        std::make_shared<testing::StrictMock<OHOS::Telephony::MockTelRilManager>>();
    std::unique_ptr<Sim028Host::PrimaryEnvironment> simEnvironment_;
    SimReplacementHostLifecycle simLifecycle_;
    std::weak_ptr<ISimManager> simPreviousManager_;
    uint64_t simGeneration_ {0};
    std::mutex simStopMutex_;
    bool simDrained_ {false};
};
}

/** @brief Constructs the original Legacy graph binding for this process. */
std::unique_ptr<ImsReplacementTestHost> MakeImsReplacementTestHost()
{
    return std::make_unique<LegacyImsReplacementTestHost>();
}
}
