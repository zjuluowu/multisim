// SPDX-License-Identifier: Apache-2.0
/** @file Connects the common CMI scenario to the original Legacy card and Provider fixture. */

#include "ims_replacement_test_host.h"
#include "primary_environment.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
/** @brief Publishes an initialized Legacy Manager and exposes its real Provider boundary. */
class LegacyImsReplacementTestHost final : public ImsReplacementTestHost {
public:
    /** @brief Waits for the real Legacy account before installing query-specific Provider expectations. */
    void Start() override
    {
        using testing::_;
        ASSERT_TRUE(simEnvironment_.StartLockedCard(
            Sim028Host::PrimaryEnvironment::PublicationOrder::AfterSimInitialization));
        ASSERT_FALSE(simEnvironment_.simCompanionRow_);
        EXPECT_CALL(*simEnvironment_.simProvider_, Update(_, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_.simRil_, SetPrimarySlot(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_.simRil_, SetRadioProtocol(_, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_.simRil_, GetRadioProtocol(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_.simRil_, SetActiveSim(_, _, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_.simRil_, GetSimIO(_, _, _)).Times(0);
        EXPECT_CALL(*simEnvironment_.simRil_, GetSimStatus(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_.simRil_, SimStkIsReady(_, _)).Times(0);
        EXPECT_CALL(simEnvironment_.simIdentity_, WriteParameter(_, _)).Times(0);
        EXPECT_CALL(simEnvironment_.simServices_, Publish(_, _)).Times(0);
        EXPECT_CALL(*simEnvironment_.simProvider_, Query(_, _, _, _)).WillRepeatedly(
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
                simProviderReads_.push_back(Sim028Host::ProviderRow::Text(predicate.value.value));
                using Mode = SimGuard::ImsReadMode;
                if (simReadMode_ == Mode::Failure) {
                    return nullptr;
                }
                if (simReadMode_ == Mode::NoRow) {
                    return std::make_shared<OHOS::DataShare::DataShareResultSet>(
                        std::vector<std::string> {}, std::vector<OHOS::DataShare::DataShareResultSet::Row> {});
                }
                simEnvironment_.simRow_.simCells_[SimData::IMS_SWITCH] = int64_t(simProviderValue_);
                return simEnvironment_.simRow_.Query(where);
            });
    }

    /** @brief Closes the published Legacy Manager before the common closed-entry query. */
    void Stop() override
    {
        ASSERT_TRUE(simEnvironment_.simManager_->Stop());
    }

    /** @brief The Legacy mock expectations reject side effects while the queries run. */
    void ExpectReadOnly() override {}

    /** @brief Selects the original empty-ICCID Provider behavior. */
    bool UsesTargetBindingPolicy() const override { return false; }

private:
    Sim028Host::PrimaryEnvironment simEnvironment_ {false};
};
}

/** @brief Constructs the original Legacy graph binding for this process. */
std::unique_ptr<ImsReplacementTestHost> MakeImsReplacementTestHost()
{
    return std::make_unique<LegacyImsReplacementTestHost>();
}
}
