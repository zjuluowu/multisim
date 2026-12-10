// SPDX-License-Identifier: Apache-2.0
/** @file Connects the common CMI scenario to the original Legacy card and Provider fixture. */

#include "ims_replacement_test_host.h"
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
        simEnvironment_ = std::make_unique<Sim028Host::PrimaryEnvironment>(false, simRil_);
        ASSERT_TRUE(simEnvironment_->StartLockedCard(
            Sim028Host::PrimaryEnvironment::PublicationOrder::HostLifecycle));
        ASSERT_FALSE(simEnvironment_->simCompanionRow_);
        EXPECT_CALL(*simEnvironment_->simProvider_, Update(_, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, SetPrimarySlot(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, SetRadioProtocol(_, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, GetRadioProtocol(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, SetActiveSim(_, _, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, GetSimIO(_, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, GetSimStatus(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_->simRil_, SimStkIsReady(_, _)).Times(0);
        EXPECT_CALL(simEnvironment_->simIdentity_, WriteParameter(_, _)).Times(0);
        EXPECT_CALL(simEnvironment_->simServices_, Publish(_, _)).Times(0);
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
