#pragma once
#include "sim_manager.h"
#include "watcher_boundary.h"
#include "lifecycle/lifecycle_diagnostics.h"
#include "lifecycle/external_runner.h"
#include "core_service_sim.h"
#include "core_manager_inner.h"
#include "mock_tel_ril_manager.h"
#include "external_services_mock.h"
#include "parameter_mock.h"
#include "security_boundary.h"
#include "ffrt_runtime.h"
#include "radio_event.h"
#include "tel_ril_sim_parcel.h"
#include "sim_data.h"
#include "sim_data_type.h"
#include "sim_constant.h"
#include "multi_sim_controller.h"
#include "radio_protocol_controller.h"
#include "telephony_permission.h"
#include "initialization_trace.h"
#include "internal/common/primary_observation.h"
#include <cstdlib>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <map>
#include <regex>
#include <optional>
#include <set>
namespace Sim028Host {
namespace AAFwk = OHOS::AAFwk;
namespace AppExecFwk = OHOS::AppExecFwk;
namespace DataShare = OHOS::DataShare;
namespace EventFwk = OHOS::EventFwk;
namespace Permission = OHOS::Telephony::Permission;
using OHOS::Telephony::CoreManagerInner;
using OHOS::Telephony::CoreServiceSim;
using OHOS::Telephony::ELEMENTARY_FILE_ICCID;
using OHOS::Telephony::ELEMENTARY_FILE_LI;
using OHOS::Telephony::ELEMENTARY_FILE_PBR;
using OHOS::Telephony::ErrType;
using OHOS::Telephony::GetMaxSlotCountMd;
using OHOS::Telephony::ICC_CARD_ABSENT;
using OHOS::Telephony::ICC_CONTENT_PIN;
using OHOS::Telephony::ICC_USIM_TYPE;
using OHOS::Telephony::IccFromRilMsg;
using OHOS::Telephony::IccToRilMsg;
using OHOS::Telephony::IccFile;
using OHOS::Telephony::IccFileController;
using OHOS::Telephony::MockTelRilManager;
using OHOS::Telephony::MultiSimController;
using OHOS::Telephony::RadioProtocol;
using OHOS::Telephony::RadioProtocolPhase;
using OHOS::Telephony::RadioProtocolStatus;
using OHOS::Telephony::RadioResponseInfo;
using OHOS::Telephony::SimCardStatusInfo;
using OHOS::Telephony::SimData;
using OHOS::Telephony::SimFileManager;
using OHOS::Telephony::SimManager;
using OHOS::Telephony::SimState;
using OHOS::Telephony::SimStateManager;
using OHOS::Telephony::TELEPHONY_ERR_LOCAL_PTR_NULL;
using OHOS::Telephony::TELEPHONY_ERR_NO_SIM_CARD;
using OHOS::Telephony::TELEPHONY_ERR_SUCCESS;
using OHOS::Telephony::TelEventHandler;
using ::RADIO_SIM_RADIO_PROTOCOL_NOTIFY;
using ::RadioEvent;
using testing::_;
using Value = DataShare::DataShareValueObject::Type;
/**
 * @brief Minimal relational Provider row used by the Legacy Host fixture.
 *
 * It supports the tested predicates only and owns no SIM state transition,
 * role selection, or production business decision.
 */
class ProviderRow {
public:
    std::map<std::string, Value> simCells_;
    ProviderRow()
    {
        for (const auto &column : {SimData::SIM_ID, SimData::SLOT_INDEX, SimData::IMS_SWITCH,
            SimData::CARD_TYPE, SimData::IS_MAIN_CARD, SimData::IS_VOICE_CARD, SimData::IS_MESSAGE_CARD,
            SimData::IS_CELLULAR_DATA_CARD, SimData::IS_ACTIVE, SimData::IS_ESIM, SimData::SIM_LABEL_INDEX,
            SimData::PHY_CARD, SimData::LSI, SimData::MNC_LEN}) simCells_[column] = int64_t(0);
        for (const auto &column : {SimData::ICC_ID, SimData::CARD_ID, SimData::SHOW_NAME,
            SimData::PHONE_NUMBER, SimData::COUNTRY_CODE, SimData::LANGUAGE, SimData::IMSI,
            SimData::OPERATOR_NAME, SimData::GID1, SimData::GID2, SimData::SPN, SimData::EHPLMN})
            simCells_[column] = std::string();
        simCells_[SimData::SIM_ID] = int64_t(1);
        simCells_[SimData::SLOT_INDEX] = int64_t(-1); // known account, not yet bound after restart
        simCells_[SimData::IS_ACTIVE] = int64_t(1); // persisted user activation
        simCells_[SimData::ICC_ID] = std::string("8900000000000000001");
    }
    static std::string Text(const Value &value)
    {
        if (const auto *p = std::get_if<std::string>(&value)) return *p;
        if (const auto *p = std::get_if<int64_t>(&value)) return std::to_string(*p);
        throw std::logic_error("Provider fixture supports string/integer cells only");
    }
    bool Matches(const DataShare::DataSharePredicates &predicate) const
    {
        for (const auto &op : predicate.Requests()) {
            auto it = simCells_.find(op.field);
            if (it == simCells_.end()) throw std::logic_error("Unsupported Provider column: " + op.field);
            auto left = Text(it->second), right = Text(op.value.value);
            if (op.kind == "EqualTo") { if (left != right) return false; }
            else if (op.kind == "NotEqualTo") { if (left == right) return false; }
            else if (op.kind == "GreaterThan") { if (std::stoll(left) <= std::stoll(right)) return false; }
            else if (op.kind == "Unlike") {
                std::string pattern;
                for (char c : right) {
                    if (c == '%') pattern += ".*";
                    else if (c == '_') pattern += ".";
                    else if (std::isalnum(static_cast<unsigned char>(c))) pattern += c;
                    else throw std::logic_error("Unsupported SQL LIKE fixture character");
                }
                if (std::regex_match(left, std::regex(pattern))) return false;
            } else throw std::logic_error("Unsupported Provider predicate: " + op.kind);
        }
        return true;
    }
    auto Query(const DataShare::DataSharePredicates &predicate, const ProviderRow *companion = nullptr)
    {
        std::vector<std::string> columns;
        DataShare::DataShareResultSet::Row row;
        for (const auto &[key, value] : simCells_) { columns.push_back(key); row.push_back(value); }
        std::vector<DataShare::DataShareResultSet::Row> rows;
        if (Matches(predicate)) rows.push_back(row);
        if (companion && companion->Matches(predicate)) {
            DataShare::DataShareResultSet::Row other;
            for (const auto &column : columns) other.push_back(companion->simCells_.at(column));
            rows.push_back(std::move(other));
        }
        return std::make_shared<DataShare::DataShareResultSet>(columns, rows);
    }
};
/** @brief Captures account-loaded events for deterministic environment startup. */
class AccountObserver final : public TelEventHandler {
public:
    explicit AccountObserver(std::function<void()> loaded) : AccountObserver(
        std::function<void(int)>([loaded = std::move(loaded)](int) { loaded(); })) {}
    explicit AccountObserver(std::function<void(int)> loaded)
        : TelEventHandler("sim028-account-observer"), simLoaded_(std::move(loaded)) {}
    void ProcessEvent(const AppExecFwk::InnerEvent::Pointer &event) override
    {
        if (event && event->GetInnerEventId() == RadioEvent::RADIO_SIM_ACCOUNT_LOADED) {
            InitTrace("account_loaded_event", event->GetParam(), this, event->GetInnerEventId());
            simLoaded_(event->GetParam());
        }
    }
private:
    std::function<void(int)> simLoaded_;
};
/**
 * @brief Host fixture owning controlled external ports around real Legacy objects.
 *
 * It installs scoped Parameter, identity, Provider, RIL, watcher, and scheduler
 * controls before starting real SimManager/Core behavior. Destruction releases
 * scopes and must follow explicit stop/unregistration of in-flight Legacy work.
 */
class PrimaryEnvironment {
public:
    testing::StrictMock<SimHost::MockParameterService> simParameters_;
    SimHost::ScopedParameterService simParameterScope_{simParameters_};
    testing::StrictMock<PrimarySlotHost::ExternalIdentity> simIdentity_;
    PrimarySlotHost::IdentityScope simSecurity_{simIdentity_};
    testing::StrictMock<SimHost::MockExternalServices> simServices_;
    SimHost::ScopedExternalServices simExternal_{simServices_};
    std::shared_ptr<testing::StrictMock<SimHost::MockDataShareHelper>> simProvider_ =
        std::make_shared<testing::StrictMock<SimHost::MockDataShareHelper>>();
    std::shared_ptr<testing::StrictMock<MockTelRilManager>> simRil_ =
        std::make_shared<testing::StrictMock<MockTelRilManager>>();
    bool simRilOwnedByHost_ {false};
    std::shared_ptr<SimManager> simManager_;
    SimGuard::Primary::Observation simObservation_;
    CoreServiceSim simCore_;
    static std::string ErrorSymbol(int result)
    {
        if (result == TELEPHONY_ERR_SUCCESS) return "TELEPHONY_ERR_SUCCESS";
        if (result == TELEPHONY_ERR_LOCAL_PTR_NULL) return "TELEPHONY_ERR_LOCAL_PTR_NULL";
        if (result == TELEPHONY_ERR_NO_SIM_CARD) return "TELEPHONY_ERR_NO_SIM_CARD";
        return "UNMAPPED:" + std::to_string(result);
    }

    int SetPrimarySlotId(int slot)
    {
        simObservation_.Add("api_input", {{"slot", std::to_string(slot)}});
        if (std::getenv("SIM028_HOLD_OWNED_THREADS")) {
            SimHost::ReleaseOwnedThreads();
            if (!SimHost::AwaitDetachedThreadsIdle(std::chrono::seconds{5})) {
                ADD_FAILURE() << "OWNED_THREAD_INTERLEAVE_GATE_TIMEOUT";
            }
        }
        const int result = simCore_.SetPrimarySlotId(slot);
        std::string symbol = ErrorSymbol(result);
        simObservation_.Add("api_return", {{"result", std::to_string(result)}, {"symbol", symbol}});
        return result;
    }
    std::shared_ptr<AccountObserver> simAccountObserver_;
    bool simAccountLoaded_ = false;
    bool simCoreRilAttached_ = false;
    bool simCmiPublicationManagedByHost_ {false};
    std::function<void(const char *)> simBeforeParameterRead_;
    std::vector<TelLifetimeSample> simLifetimeSamples_;
    std::mutex simMutex_;
    std::condition_variable simChanged_;
    ProviderRow simRow_;
    std::optional<ProviderRow> simCompanionRow_;
    std::set<int> simLoadedSlots_;
    const bool simDual_;
    /** @return Whether the existing SIM028 command selected dual-card bootstrap. */
    static bool IsDualBootstrapRequested()
    {
        const char *model = std::getenv("SIM028_INIT_MODEL");
        return model && std::string_view(model) == "dual-active-primary0";
    }
    struct BootstrapCompletion {
        std::mutex simMutex_;
        std::condition_variable simChanged_;
        std::set<std::thread::id> simPending_;
        unsigned simStarted_ = 0, simCompleted_ = 0;
    };
    std::shared_ptr<BootstrapCompletion> simBootstrap_ = std::make_shared<BootstrapCompletion>();
    void TrackBootstrapRequest()
    {
        std::lock_guard<std::mutex> lock(simBootstrap_->simMutex_);
        if (simBootstrap_->simPending_.insert(std::this_thread::get_id()).second) ++simBootstrap_->simStarted_;
    }
    bool AwaitBootstrap()
    {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{5};
        auto remaining = [&] { return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::max(deadline - std::chrono::steady_clock::now(), std::chrono::steady_clock::duration::zero())); };
        for (;;) {
            const auto revision = SimHost::GetDetachedThreadEvidence().revision;
            if (!SimHost::AwaitSchedulerReadyIdle(remaining()) ||
                !SimHost::AwaitDetachedThreadsIdle(remaining()) ||
                !SimHost::AwaitSchedulerReadyIdle(remaining())) return false;
            std::unique_lock<std::mutex> lock(simBootstrap_->simMutex_);
            const bool done = simBootstrap_->simChanged_.wait_for(lock, remaining(), [&] { return simBootstrap_->simPending_.empty(); });
            testing::Test::RecordProperty("initialization_bootstrap_requests", simBootstrap_->simStarted_);
            testing::Test::RecordProperty("initialization_bootstrap_completions", simBootstrap_->simCompleted_);
            lock.unlock();
            const auto detached = SimHost::GetDetachedThreadEvidence();
            if (done && detached.active == 0 && detached.revision == revision) {
                testing::Test::RecordProperty("initialization_detached_callables", 0);
                return true;
            }
            if (std::chrono::steady_clock::now() >= deadline) return false;
        }
    }
    std::map<std::string, std::string> simParametersDb_{{"const.telephony.slotCount", "2"}};
    std::vector<std::pair<std::string, std::string>> simWrites_;
    std::vector<std::string> simEvents_;
    std::vector<AAFwk::Want> simBroadcasts_;
    struct Pending {
        int simSlot_; std::weak_ptr<AppExecFwk::EventHandler> simOwner_; uint32_t simId_;
        uint64_t simRequest_ = InitRequestId(); // Host trace correlation, never an RIL serial
        int64_t simCorrelation_ = 0; // Original InnerEvent parameter returned by RIL
    };
    std::vector<Pending> simStatusRequests_;
    unsigned simUpdates_ = 0;
    bool simAutoStatus_ = false;
    std::map<std::pair<int, int>, std::weak_ptr<AppExecFwk::EventHandler>> simNotifications_;
    struct Registration {
        int simSlot_, simEvent_;
        std::weak_ptr<AppExecFwk::EventHandler> simOwner_;
        bool simActive_;
        std::shared_ptr<AppExecFwk::EventHandler> simStrong_;
    };
    std::vector<Registration> simRegistrationLedger_; // weak only; full multi-owner pairing ledger
    template<class T> static void Reply(const Pending &request, std::shared_ptr<T> response)
    {
        auto owner = std::dynamic_pointer_cast<TelEventHandler>(request.simOwner_.lock());
        InitTrace("ril_response_enqueue", request.simSlot_, owner.get(), request.simId_, request.simRequest_);
        if (!owner || !owner->SendEvent(AppExecFwk::InnerEvent::Get(request.simId_, response, request.simCorrelation_)))
            throw std::runtime_error("Real RIL response owner unavailable");
    }
    /**
     * @brief Builds the existing external RIL card-status reply for the selected fixture model.
     * @param[in] slot Original RIL slot.
     * @param[in] dualCard Whether both physical slots are present.
     * @return The reply to the original RIL account bootstrap request.
     */
    static auto CardStatus(int slot, bool dualCard = IsDualBootstrapRequested())
    {
        auto response = std::make_shared<SimCardStatusInfo>();
        response->index = slot; response->simType = ICC_USIM_TYPE;
        response->simState = slot == 1 || (dualCard && slot == 0) ? ICC_CONTENT_PIN : ICC_CARD_ABSENT;
        response->iccid = slot == 1 ? "8900000000000000001" : dualCard && slot == 0 ? "8900000000000000000" : "";
        return response;
    }
    /**
     * @brief Establishes the legacy external services before the real Manager is constructed.
     * @param[in] directRil Whether the platform parameter selects the direct Primary protocol.
     * @param[in] ril Shared RIL owned by the caller, or null to use the fixture's RIL.
     * @param[in] dualCard Whether both physical slots receive a present-card observation.
     */
    PrimaryEnvironment(bool directRil = false, std::shared_ptr<testing::StrictMock<MockTelRilManager>> ril = nullptr,
        bool dualCard = IsDualBootstrapRequested()) : simDual_(dualCard)
    {
        simRilOwnedByHost_ = ril != nullptr;
        if (ril) {
            simRil_ = std::move(ril);
        }
        EXPECT_TRUE(StartExternalRunner());
        // This fixture's RIL responses carry no transport serial. The read-only
        // counter reports the initial serial until a test supplies a boundary.
        EXPECT_CALL(*simRil_, GetCurrentSerialId()).Times(testing::AnyNumber()).WillRepeatedly(testing::Return(1));
        const testing::Matcher<int> cardSlot = simDual_ ? testing::Matcher<int>(testing::AnyOf(0, 1)) :
            testing::Matcher<int>(testing::Eq(1));
        if (simDual_) {
            simCompanionRow_.emplace();
            simCompanionRow_->simCells_[SimData::SIM_ID] = int64_t(2);
            simCompanionRow_->simCells_[SimData::ICC_ID] = std::string("8900000000000000000");
            std::weak_ptr<BootstrapCompletion> weak = simBootstrap_;
            SetInitializationAccountProbe([weak] {
                if (auto state = weak.lock()) {
                    std::lock_guard<std::mutex> lock(state->simMutex_);
                    if (state->simPending_.erase(std::this_thread::get_id())) {
                        ++state->simCompleted_;
                        state->simChanged_.notify_all();
                    }
                }
            });
        }
        simParametersDb_["const.vendor.ril.set_primary_slot_support"] = directRil ? "true" : "false";
        EXPECT_CALL(simParameters_, Read(_, _, _, _)).WillRepeatedly([this](auto key, auto fallback, auto out, auto size) {
            if (simBeforeParameterRead_) simBeforeParameterRead_(key);
            std::lock_guard<std::mutex> lock(simMutex_);
            auto it = simParametersDb_.find(key);
            return SimHost::CopyParameterValue(it == simParametersDb_.end() ? fallback : it->second.c_str(), out, size);
        });
        EXPECT_CALL(simIdentity_, WriteParameter(_, _)).WillRepeatedly([this](auto key, auto value) {
            std::lock_guard<std::mutex> lock(simMutex_);
            simWrites_.emplace_back(key, value); simParametersDb_[key] = value;
            simObservation_.Add("parameter_write", {{"key", key}, {"value", value}});
            std::cout << "TRACE parameter " << key << "=" << value << "\n"; simChanged_.notify_all(); return 0;
        });
        EXPECT_CALL(simServices_, Publish(_, _)).WillRepeatedly([this](const auto &event, const auto &) {
            std::lock_guard<std::mutex> lock(simMutex_);
            simEvents_.push_back(event.GetWant().GetAction()); simBroadcasts_.push_back(event.GetWant());
            const auto &want = event.GetWant();
            simObservation_.Add("publication", {{"action", want.GetAction()},
                {"slot", std::to_string(want.GetIntParam("slotId", -1))},
                {"sim", std::to_string(want.GetIntParam("simId", -1))},
                {"done", want.GetBoolParam("setDone", false) ? "true" : "false"},
                {"user", want.GetBoolParam("isUserSet", false) ? "true" : "false"}});
            std::cout << "TRACE notify " << event.GetWant().GetAction()
                << " slot=" << event.GetWant().GetIntParam("slotId", -1)
                << " sim=" << event.GetWant().GetIntParam("simId", -1)
                << " done=" << event.GetWant().GetBoolParam("setDone", false)
                << " user=" << event.GetWant().GetBoolParam("isUserSet", false) << "\n";
            simChanged_.notify_all(); return true;
        });
        EXPECT_CALL(simServices_, CreateDataShare(_, _, _, _, _)).WillRepeatedly([this](const auto &token,
            const auto &uri, const auto &ext, int, bool) -> std::shared_ptr<DataShare::DataShareHelper> {
            EXPECT_NE(token, nullptr);
            if (uri != "datashare:///com.ohos.simability?user=100") return nullptr; // other providers explicitly absent
            EXPECT_TRUE(ext.empty()); return simProvider_;
        });
        EXPECT_CALL(*simProvider_, Release()).WillRepeatedly(testing::Return(true));
        EXPECT_CALL(*simProvider_, Query(_, _, _, _)).WillRepeatedly([this](auto &uri, const auto &predicate, auto &, auto *) {
            EXPECT_EQ(uri.ToString(), "datashare:///com.ohos.simability/sim/sim_info");
            std::lock_guard<std::mutex> lock(simMutex_);
            InitTrace("provider_query", -1, simProvider_.get(), 0, 0,
                "row_slot=" + ProviderRow::Text(simRow_.simCells_[SimData::SLOT_INDEX]) +
                " row_active=" + ProviderRow::Text(simRow_.simCells_[SimData::IS_ACTIVE]));
            return simRow_.Query(predicate, simCompanionRow_ ? &*simCompanionRow_ : nullptr);
        });
        EXPECT_CALL(*simProvider_, Update(_, _, _)).WillRepeatedly([this](auto &uri, const auto &predicate, const auto &bucket) {
            EXPECT_EQ(uri.ToString(), "datashare:///com.ohos.simability/sim/sim_info");
            std::lock_guard<std::mutex> lock(simMutex_);
            if (simRow_.Matches(predicate)) for (const auto &[key, value] : bucket.valuesMap) simRow_.simCells_[key] = value;
            if (simCompanionRow_ && simCompanionRow_->Matches(predicate))
                for (const auto &[key, value] : bucket.valuesMap) simCompanionRow_->simCells_[key] = value;
            InitTrace("provider_update", -1, simProvider_.get(), 0, 0,
                "row_slot=" + ProviderRow::Text(simRow_.simCells_[SimData::SLOT_INDEX]) +
                " row_active=" + ProviderRow::Text(simRow_.simCells_[SimData::IS_ACTIVE]));
            ++simUpdates_; simChanged_.notify_all(); return 0; // verified Provider RdbStore::Update status, not row count
        });
        EXPECT_CALL(*simRil_, RegisterCoreNotify(_, _, _, _)).WillRepeatedly([this](int slot, const auto &owner, int id, int *) {
            TelLifetimeEvidence::Remember(typeid(*owner).name(), owner);
            std::lock_guard<std::mutex> lock(simMutex_);
            bool existing = false;
            std::weak_ptr<AppExecFwk::EventHandler> weak = owner;
            for (const auto &r : simRegistrationLedger_)
                existing |= r.simActive_ && r.simSlot_ == slot && r.simEvent_ == id &&
                    !r.simOwner_.owner_before(weak) && !weak.owner_before(r.simOwner_);
            if (!existing) simRegistrationLedger_.push_back({slot, id, weak, true,
                std::getenv("SIM_HOST_STRONG_RIL_SUBSCRIPTIONS") ? owner : nullptr});
            simNotifications_[{slot, id}] = owner; return 0;
        });
        EXPECT_CALL(*simRil_, UnRegisterCoreNotify(_, _, _)).WillRepeatedly([this](int slot, const auto &owner, int id) {
            std::vector<std::shared_ptr<AppExecFwk::EventHandler>> retired;
            std::lock_guard<std::mutex> lock(simMutex_);
            std::weak_ptr<AppExecFwk::EventHandler> weak = owner;
            for (auto &r : simRegistrationLedger_)
                if (r.simActive_ && r.simSlot_ == slot && r.simEvent_ == id &&
                    !r.simOwner_.owner_before(weak) && !weak.owner_before(r.simOwner_)) {
                    r.simActive_ = false; retired.push_back(std::move(r.simStrong_));
                }
            auto it = simNotifications_.find({slot, id});
            if (it != simNotifications_.end() && it->second.lock() == owner) {
                simNotifications_.erase(it);
                for (const auto &r : simRegistrationLedger_)
                    if (r.simActive_ && r.simSlot_ == slot && r.simEvent_ == id) simNotifications_[{slot, id}] = r.simOwner_;
            }
            return 0;
        });
        EXPECT_CALL(*simRil_, SetActiveSim(cardSlot, _, 1, _)).WillRepeatedly([this](int slot, int, int, const auto &event) {
            EXPECT_TRUE(slot == 1 || (simDual_ && slot == 0));
            auto response = std::make_shared<RadioResponseInfo>(); response->error = ErrType::NONE;
            auto owner = std::dynamic_pointer_cast<TelEventHandler>(event->GetOwner());
            EXPECT_TRUE(owner && owner->SendEvent(AppExecFwk::InnerEvent::Get(event->GetInnerEventId(), response)));
            return 0;
        });
        // The locked-card EF read is explicitly unavailable. Match the actual
        // TelRilSim::ErrorIccIoResponse transport shape, retaining the original holder.
        EXPECT_CALL(*simRil_, GetSimIO(cardSlot, _, _)).WillRepeatedly([this](int slot, const auto &info, const auto &event) {
            EXPECT_TRUE(slot == 1 || (simDual_ && slot == 0));
            EXPECT_THAT(info.fileId, testing::AnyOf(ELEMENTARY_FILE_ICCID, ELEMENTARY_FILE_LI, ELEMENTARY_FILE_PBR));
            EXPECT_EQ(info.command, 0xc0);
            auto request = event->template GetUniqueObject<IccToRilMsg>();
            if (!request) throw std::logic_error("Missing real IccToRilMsg holder");
            auto response = std::make_shared<IccFromRilMsg>(request->controlHolder);
            auto error = std::make_shared<RadioResponseInfo>(); error->error = ErrType::ERR_GENERIC_FAILURE;
            response->fileData.exception = error;
            Reply(Pending{slot, event->GetOwner(), event->GetInnerEventId()}, response);
            return 0; // request accepted; actual device reply is failure, never a fake EF value
        });
        EXPECT_CALL(*simRil_, SimStkIsReady(cardSlot, _)).WillRepeatedly([this](int slot, const auto &event) {
            EXPECT_TRUE(slot == 1 || (simDual_ && slot == 0));
            auto response = std::make_shared<RadioResponseInfo>(); response->error = ErrType::ERR_GENERIC_FAILURE;
            Reply(Pending{slot, event->GetOwner(), event->GetInnerEventId()}, response); return 0;
        });
        EXPECT_CALL(*simRil_, GetSimStatus(_, _)).WillRepeatedly([this](int slot, const auto &event) {
            Pending request{slot, event->GetOwner(), event->GetInnerEventId(), InitRequestId(), event->GetParam()};
            InitTrace("ril_status_request", slot, event->GetOwner().get(), request.simId_, request.simRequest_);
            bool respond;
            {
                std::lock_guard<std::mutex> lock(simMutex_);
                respond = simAutoStatus_;
                if (!respond) simStatusRequests_.push_back(request);
                simChanged_.notify_all();
            }
            if (respond) Reply(request, CardStatus(slot, simDual_));
            return 0;
        });
    }
    void ArmDualBootstrapExpectations()
    {
        if (!simDual_) return;
        // Each graph receives fresh bootstrap permissions. StartLockedCard
        // shadows them with Times(0) once that generation is prepared.
        EXPECT_CALL(*simRil_, SetPrimarySlot(testing::AnyOf(0, 1), _)).WillRepeatedly([this](int slot, const auto &event) {
            TrackBootstrapRequest();
            InitTrace("bootstrap_primary_request", slot, event->GetOwner().get(), event->GetInnerEventId());
            EXPECT_THAT(slot, testing::AnyOf(0, 1));
            EXPECT_TRUE(std::dynamic_pointer_cast<MultiSimController>(event->GetOwner()));
            auto response = std::make_shared<RadioResponseInfo>(); response->error = ErrType::NONE;
            Reply({slot, event->GetOwner(), event->GetInnerEventId()}, response);
            return 0;
        });
        EXPECT_CALL(*simRil_, GetRadioProtocol(testing::AnyOf(0, 1), _)).WillRepeatedly([](int slot, const auto &event) {
            EXPECT_THAT(slot, testing::AnyOf(0, 1));
            auto response = std::make_shared<RadioProtocol>();
            response->slotId = slot; response->modemId = slot;
            response->technology = slot == 0 ? 0x11 : 0x22;
            Reply({slot, event->GetOwner(), event->GetInnerEventId()}, response);
            return 0;
        });
        EXPECT_CALL(*simRil_, SetRadioProtocol(testing::AnyOf(0, 1), _, _)).WillRepeatedly([this](int slot, RadioProtocol protocol, const auto &event) {
            if (protocol.phase == RadioProtocolPhase::RADIO_PROTOCOL_PHASE_CHECK) TrackBootstrapRequest();
            InitTrace("bootstrap_protocol_request", slot, event->GetOwner().get(), event->GetInnerEventId(), 0,
                "session=" + std::to_string(protocol.sessionId) + " phase=" + std::to_string(static_cast<int>(protocol.phase)));
            EXPECT_EQ(protocol.slotId, slot);
            EXPECT_THAT(protocol.phase, testing::AnyOf(RadioProtocolPhase::RADIO_PROTOCOL_PHASE_CHECK,
                RadioProtocolPhase::RADIO_PROTOCOL_PHASE_UPDATE, RadioProtocolPhase::RADIO_PROTOCOL_PHASE_COMPLETE));
            if (protocol.phase == RadioProtocolPhase::RADIO_PROTOCOL_PHASE_UPDATE) {
                protocol.phase = RadioProtocolPhase::RADIO_PROTOCOL_PHASE_NOTIFY;
                protocol.status = RadioProtocolStatus::RADIO_PROTOCOL_STATUS_SUCCESS;
                std::weak_ptr<AppExecFwk::EventHandler> owner;
                { std::lock_guard<std::mutex> lock(simMutex_); owner = simNotifications_.at({slot, RADIO_SIM_RADIO_PROTOCOL_NOTIFY}); }
                Reply({slot, owner, RADIO_SIM_RADIO_PROTOCOL_NOTIFY}, std::make_shared<RadioProtocol>(protocol));
            } else Reply({slot, event->GetOwner(), event->GetInnerEventId()}, std::make_shared<RadioProtocol>(protocol));
            return 0;
        });
    }
    /** @brief Selects whether to expose Managers before startup or at their production-relative points. */
    enum class PublicationOrder { ExistingBootstrap, AfterSimInitialization, HostLifecycle };

    /**
     * @brief Starts the actual Legacy SIM graph with controlled external card and Provider responses.
     * @param[in] publicationOrder Publication timing for the selected Host scenario.
     * @param[in] primaryFixtureCardActive Expected activation of the slot 1 Provider account.
     * @return True when the requested card reaches the fixture's account-ready point.
     */
    bool StartLockedCard(PublicationOrder publicationOrder = PublicationOrder::ExistingBootstrap,
        bool primaryFixtureCardActive = true)
    {
        simCmiPublicationManagedByHost_ = publicationOrder == PublicationOrder::HostLifecycle;
        {
            std::lock_guard<std::mutex> lock(simMutex_);
            simAccountLoaded_ = false;
            simAutoStatus_ = false;
            simLoadedSlots_.clear();
            simStatusRequests_.clear();
            simUpdates_ = 0;
        }
        ArmDualBootstrapExpectations();
        simManager_ = std::make_shared<SimManager>(simRil_);
        InitTrace("manager_constructed", -1, simManager_.get());
        auto &core = CoreManagerInner::GetInstance();
        if (publicationOrder == PublicationOrder::ExistingBootstrap) {
            core.OnInit(nullptr, simManager_, simRil_);
            simCoreRilAttached_ = true;
            simCore_.SetSimManager(simManager_);
        } else if (publicationOrder != PublicationOrder::HostLifecycle) {
            core.SetTelRilMangerObj(simRil_);
            simCoreRilAttached_ = true;
        }
        // Same logical slot-vector sizing as real CoreService::Init, including the extra slot.
        if (!simManager_->OnInit(SIM_SLOT_COUNT_MD + 1)) return false;
        if (publicationOrder == PublicationOrder::AfterSimInitialization) {
            simCore_.SetSimManager(simManager_);
            core.OnInit(nullptr, simManager_, simRil_);
        }
        InitTrace("manager_oninit_returned", -1, simManager_.get());
        simAccountObserver_ = std::make_shared<AccountObserver>(std::function<void(int)>([this](int slot) {
            std::lock_guard<std::mutex> lock(simMutex_);
            simLoadedSlots_.insert(slot); if (slot == 1) simAccountLoaded_ = true;
            simChanged_.notify_all();
        }));
        simManager_->RegisterCoreNotify(1, simAccountObserver_, RadioEvent::RADIO_SIM_ACCOUNT_LOADED);
        std::vector<Pending> pending;
        {
            std::unique_lock<std::mutex> lock(simMutex_);
            if (!simChanged_.wait_for(lock, std::chrono::seconds{3}, [&] { return simUpdates_ >= 2; })) return false;
            simAutoStatus_ = true;
            pending.swap(simStatusRequests_);
        }
        const std::string order = std::getenv("SIM028_INIT_ORDER") ? std::getenv("SIM028_INIT_ORDER") : "native-arrival";
        testing::Test::RecordProperty("initialization_order", order);
        if (order == "present-first") {
            for (const auto &request : pending) if (request.simSlot_ == 1) {
                Reply(request, CardStatus(request.simSlot_, simDual_));
            }
            std::unique_lock<std::mutex> lock(simMutex_);
            if (!simChanged_.wait_for(lock, std::chrono::seconds{5}, [&] { return simAccountLoaded_; })) return false;
            lock.unlock();
            InitTrace("account_event_before_absent_replies", 1, simManager_.get());
            for (const auto &request : pending) if (request.simSlot_ != 1) {
                Reply(request, CardStatus(request.simSlot_, simDual_));
            }
        } else {
            if (order == "reverse") std::reverse(pending.begin(), pending.end());
            for (const auto &request : pending) Reply(request, CardStatus(request.simSlot_, simDual_));
        }
        { std::lock_guard<std::mutex> lock(simMutex_); simAutoStatus_ = true; }
        ffrt::wait(); // real RefreshSimState callers have received their correlated replies
        std::unique_lock<std::mutex> lock(simMutex_);
        const bool loaded = simChanged_.wait_for(lock, std::chrono::seconds{5},
            [&] { return simAccountLoaded_ && (!simDual_ || simLoadedSlots_.count(0)); });
        lock.unlock();
        InitTrace("account_wait_returned", 1, simManager_.get());
        // The account event precedes later cross-slot refresh tasks. Admit the
        // business request only after all currently runnable Host work finishes.
        const bool legacyWait = std::getenv("SIM028_INIT_OLD_WAIT") != nullptr;
        const bool drained = legacyWait || SimHost::AwaitSchedulerReadyIdle(std::chrono::seconds{5});
        bool present = false;
        const auto presenceResult = simManager_->HasSimCard(1, present);
        SimState state = SimState::SIM_STATE_UNKNOWN;
        const auto stateResult = simManager_->GetSimState(1, state);
        const bool active = simManager_->IsSimActive(1);
        InitTrace("precondition_snapshot", 1, simManager_.get(), 0, 0,
            "loaded=" + std::to_string(loaded) + " drained=" + (legacyWait ? "NOT_RUN" : std::to_string(drained)) +
            " active=" + std::to_string(active) + " present=" + std::to_string(present) +
            " presence_result=" + std::to_string(presenceResult) +
            " sim_state=" + std::to_string(static_cast<int>(state)) +
            " state_result=" + std::to_string(stateResult));
        testing::Test::RecordProperty("initialization_account_event", loaded ? "PASS" : "FAIL");
        testing::Test::RecordProperty("initialization_ready_idle", legacyWait ? "NOT_RUN" : drained ? "PASS" : "FAIL");
        testing::Test::RecordProperty("initialization_active", active == primaryFixtureCardActive ? "PASS" : "FAIL");
        testing::Test::RecordProperty("initialization_present",
            present && presenceResult == TELEPHONY_ERR_SUCCESS ? "PASS" : "FAIL");
        if (simDual_) {
            testing::Test::RecordProperty("initialization_model", primaryFixtureCardActive ?
                "dual-active-primary0" : "dual-present-slot-one-inactive");
        } else {
            testing::Test::RecordProperty("initialization_model", "single-active");
        }
        bool baseline = true;
        if (simDual_ && loaded && drained && active == primaryFixtureCardActive) {
            baseline = AwaitBootstrap();
            simManager_->GetRadioProtocol(0); simManager_->GetRadioProtocol(1);
            baseline = baseline && AwaitBootstrap() && simManager_->IsSimActive(0) &&
                !simManager_->IsSetPrimarySlotIdInProgress();
            if (baseline) baseline = simManager_->SetPrimarySlotId(0, false) == TELEPHONY_ERR_SUCCESS;
            baseline = baseline && AwaitBootstrap();
            int primary = -1;
            const auto result = simManager_->GetPrimarySlotId(primary);
            const auto data = simManager_->GetDefaultCellularDataSlotId();
            baseline = baseline && result == TELEPHONY_ERR_SUCCESS && primary == 0 && data == 0 &&
                simManager_->IsSimActive(0) && simManager_->IsSimActive(1) == primaryFixtureCardActive &&
                !simManager_->IsSetPrimarySlotIdInProgress();
            testing::Test::RecordProperty("initialization_primary", primary);
            testing::Test::RecordProperty("initialization_data", data);
            testing::Test::RecordProperty("initialization_public_baseline", baseline ? "PASS" : "FAIL");
            InitTrace("public_primary0_prepared", 0, simManager_.get(), 0, 0,
                "primary=" + std::to_string(primary) + " data=" + std::to_string(data));
            EXPECT_CALL(*simRil_, SetPrimarySlot(_, _)).Times(0);
            EXPECT_CALL(*simRil_, SetRadioProtocol(_, _, _)).Times(0);
            EXPECT_CALL(*simRil_, GetRadioProtocol(_, _)).Times(0);
        }
        simLifetimeSamples_ = TelLifetimeEvidence::Live();
        DumpQueues("initialization_admission");
        return legacyWait ? loaded : loaded && drained && active == primaryFixtureCardActive && present &&
            presenceResult == TELEPHONY_ERR_SUCCESS && baseline && !testing::Test::HasFailure();
    }
    void ClearObservations()
    { std::lock_guard<std::mutex> lock(simMutex_); simWrites_.clear(); simEvents_.clear(); simBroadcasts_.clear(); }
    // Caller holds mutex. setDone denotes completion, including failure, not success.
    void ExpectNotifications(bool success, int attempts, bool userSet)
    {
        std::vector<std::string> mainAndData;
        std::vector<bool> done;
        for (const auto &want : simBroadcasts_) {
            const auto action = want.GetAction();
            if (action == EventFwk::CommonEventSupport::COMMON_EVENT_SIM_CARD_DEFAULT_MAIN_SUBSCRIPTION_CHANGED) {
                EXPECT_EQ(want.GetIntParam("slotId", -1), 1);
                EXPECT_EQ(want.GetIntParam("simId", -1), 1); mainAndData.push_back("primary");
            } else if (action == EventFwk::CommonEventSupport::COMMON_EVENT_SIM_CARD_DEFAULT_DATA_SUBSCRIPTION_CHANGED) {
                EXPECT_EQ(want.GetIntParam("simId", -1), 1); mainAndData.push_back("data");
            } else if (action == EventFwk::CommonEventSupport::COMMON_EVENT_SET_PRIMARY_SLOT_STATUS) {
                done.push_back(want.GetBoolParam("setDone", true));
                EXPECT_EQ(want.GetBoolParam("isUserSet", !userSet), userSet);
            }
        }
        if (success) EXPECT_THAT(mainAndData, testing::ElementsAre("primary", "data"));
        else EXPECT_TRUE(mainAndData.empty()) << "NO_SUCCESS_NOTIFICATION_ON_FAILURE";
        ASSERT_EQ(done.size(), static_cast<unsigned>(attempts * 2));
        for (int attempt = 0; attempt < attempts; ++attempt) {
            EXPECT_FALSE(done[attempt * 2]); EXPECT_TRUE(done[attempt * 2 + 1]);
        }
    }
    void Permit()
    {
        simObservation_.Begin();
        std::cout << "TRACE input request=" << testing::UnitTest::GetInstance()->current_test_info()->name()
            << " slot=1 userSet=true\n";
        EXPECT_CALL(simIdentity_, TokenType(101)).Times(2).WillRepeatedly(
            testing::Return(OHOS::Security::AccessToken::TOKEN_NATIVE));
        EXPECT_CALL(simIdentity_, Verify(101, Permission::SET_TELEPHONY_STATE))
            .WillOnce(testing::Return(OHOS::Security::AccessToken::PERMISSION_GRANTED));
    }
    void ExportPrimaryObservation()
    {
        SimGuard::Primary::Fields parameters;
        { std::lock_guard<std::mutex> lock(simMutex_); parameters = simParametersDb_; }
        SimGuard::Primary::Fields state;
        // Observe only after the original business assertions completed successfully.
        // Queries run without the fixture lock, because real parameter I/O reenters it.
        if (!testing::Test::HasFailure() && simManager_) {
            int primary = -1, data = -1;
            const int primaryResult = simManager_->GetPrimarySlotId(primary);
            data = simManager_->GetDefaultCellularDataSlotId();
            state = {{"primary", std::to_string(primary)}, {"data", std::to_string(data)},
                {"primary_result", std::to_string(primaryResult)},
                {"switching", simManager_->IsSetPrimarySlotIdInProgress() ? "true" : "false"}};
        }
        testing::Test::RecordProperty("primary_observation", simObservation_.Snapshot(parameters, state));
    }
    ~PrimaryEnvironment()
    {
        SimHost::ReleaseOwnedThreads();
        ExportPrimaryObservation();
        if (simManager_) EXPECT_TRUE(simManager_->Stop()) << "REAL_MANAGER_STOP_FAILED";
        if (simDual_) SetInitializationAccountProbe({});
        LifecycleCheckpoint("before_cleanup", simManager_.get(), simRil_.get());
        DumpQueues("before_cleanup");
        if (simManager_ && simAccountObserver_)
            simManager_->UnRegisterCoreNotify(1, simAccountObserver_, RadioEvent::RADIO_SIM_ACCOUNT_LOADED);
        std::weak_ptr<AccountObserver> retiringObserver = simAccountObserver_;
        simAccountObserver_.reset();
        // A completed Primary result can precede destruction of detached
        // production callables and their captured RIL references.
        EXPECT_TRUE(SimHost::AwaitDetachedThreadsIdle(std::chrono::seconds{3}))
            << "REAL_DETACHED_CALLABLES_NOT_DRAINED";
        simCore_.SetSimManager(nullptr);
        if (!simCmiPublicationManagedByHost_) {
            CoreManagerInner::GetInstance().OnInit(nullptr, nullptr, nullptr);
        }
        ffrt::wait();
        std::weak_ptr<SimManager> retiring = simManager_;
        simManager_.reset();
        SimHost::StopCallingThreadTasks();
        EXPECT_TRUE(StopExternalRunner());
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{3};
        while (!retiring.expired() && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        EXPECT_TRUE(retiring.expired()) << "REAL_MANAGER_LIFETIME_NOT_DRAINED";
        EXPECT_TRUE(SimHost::AwaitSchedulerStopped(std::chrono::seconds{3}))
            << "REAL_GRAPH_LIFETIME_NOT_DRAINED";
        testing::Test::RecordProperty("workers_after_cleanup", SimHost::GetSchedulerEvidence().workers);
        testing::Test::RecordProperty("ril_references_after_cleanup", static_cast<int>(simRil_.use_count()));
        EXPECT_EQ(simRil_.use_count(), simRilOwnedByHost_ ? 2 : 1)
            << "REAL_RIL_REFERENCES_NOT_DRAINED";
        EXPECT_TRUE(retiringObserver.expired()) << "REAL_ACCOUNT_OBSERVER_NOT_DRAINED";
        testing::Test::RecordProperty("account_observer_expired", retiringObserver.expired() ? "true" : "false");
        testing::Test::RecordProperty("object_lifetime", SimHost::GetSchedulerEvidence().workers == 0 &&
            simRil_.use_count() == (simRilOwnedByHost_ ? 2 : 1) &&
            retiring.expired() && retiringObserver.expired() ? "PASS" : "FAIL");
        DumpQueues("after_cleanup");
        LifecycleCheckpoint("after_cleanup", nullptr, simRil_.get());
        EXPECT_EQ(SimHost::GetSchedulerEvidence().taskFailures, 0u);
        const bool verified = testing::Mock::VerifyAndClearExpectations(simRil_.get());
        testing::Test::RecordProperty("strict_ril_expectations_verified", verified ? "PASS" : "FAIL");
        EXPECT_TRUE(verified) << "STRICT_RIL_EXPECTATIONS";
    }
};

inline void RecordPrimaryEvidenceProfile(const char *expectedTest, const char *profile)
{
    const auto *test = testing::UnitTest::GetInstance()->current_test_info();
    const std::string actual = test ? std::string(test->test_suite_name()) + "." + test->name() : "NO_CURRENT_TEST";
    EXPECT_EQ(actual, expectedTest) << "PRIMARY_EVIDENCE_TEST_IDENTITY";
    testing::Test::RecordProperty("primary_evidence_test_id", actual);
    testing::Test::RecordProperty("primary_evidence_profile", profile);
}

}
