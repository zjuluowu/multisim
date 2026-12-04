// SPDX-License-Identifier: Apache-2.0
#include "internal/common/capability.h"
#include "primary_environment.h"
#include "sim_protocol_test.h"
#include <future>
#include <optional>
namespace SimGuard
{
using namespace OHOS::Telephony;
using namespace std::chrono_literals;
using Rig = Sim028Host::PrimaryEnvironment;
struct SimTest::Environment
{
    std::unique_ptr<Rig> simRig_;
    std::optional<PrimaryPath> simPath_;
    unsigned simExpected_ = 6;
    struct Captured
    {
        Rig::Pending simTransport_;
        RadioProtocol simProtocol_{};
    };
    std::vector<Captured> simRequests_;
    std::future<int> simCaller_;
    int simResult_ = 0;
    std::optional<Card> simDeclared_;
    std::function<PrimaryReply(const PrimaryRequest &)> simPolicy_;
    size_t simHandled_ = 0;
    void Respond(const PrimaryRequest &request, PrimaryReply kind, int delta = 0)
    {
        if (kind == PrimaryReply::Hold)
            return;
        Captured r;
        {
            std::lock_guard<std::mutex> lock(simRig_->simMutex_);
            r = simRequests_.at(request.simToken_);
        }
        if (kind == PrimaryReply::GenericError || simPath_ == PrimaryPath::Direct)
        {
            auto reply = std::make_shared<RadioResponseInfo>();
            reply->error = kind == PrimaryReply::GenericError ? ErrType::ERR_GENERIC_FAILURE : ErrType::NONE;
            SimGuard::Primary::Fields fields{{"slot", std::to_string(r.simTransport_.simSlot_)},
                                             {"error", std::to_string(static_cast<int>(reply->error))}};
            if (simPath_ == PrimaryPath::ThreePhase)
            {
                fields["session"] = std::to_string(r.simProtocol_.sessionId);
                fields["phase"] = std::to_string(static_cast<int>(r.simProtocol_.phase));
            }
            simRig_->simObservation_.Add("ril_response", fields);
            Rig::Reply(r.simTransport_, reply);
            return;
        }
        auto reply = std::make_shared<RadioProtocol>(r.simProtocol_);
        reply->sessionId += delta;
        auto pending = r.simTransport_;
        if (kind == PrimaryReply::Notify)
        {
            reply->phase = RadioProtocolPhase::RADIO_PROTOCOL_PHASE_NOTIFY;
            reply->status = RadioProtocolStatus::RADIO_PROTOCOL_STATUS_SUCCESS;
            std::lock_guard<std::mutex> lock(simRig_->simMutex_);
            pending = {r.simTransport_.simSlot_, simRig_->simNotifications_.at({r.simTransport_.simSlot_, RADIO_SIM_RADIO_PROTOCOL_NOTIFY}),
                       RADIO_SIM_RADIO_PROTOCOL_NOTIFY};
        }
        simRig_->simObservation_.Add("ril_response", {{"slot", std::to_string(r.simTransport_.simSlot_)},
                                              {"session", std::to_string(reply->sessionId)},
                                              {"phase", std::to_string(static_cast<int>(reply->phase))}});
        Rig::Reply(pending, reply);
    }
    void Capture(Captured request)
    {
        PrimaryRequest view;
        {
            std::lock_guard<std::mutex> lock(simRig_->simMutex_);
            const auto i = simRequests_.size();
            simRequests_.push_back(request);
            view = {i,
                    request.simTransport_.simSlot_,
                    request.simProtocol_.sessionId,
                    static_cast<int>(request.simProtocol_.phase),
                    request.simProtocol_.modemId,
                    request.simProtocol_.technology};
            simRig_->simChanged_.notify_all();
        }
        // Inline response policy preserves the actual legacy callback timing;
        // no generic event dispatcher, business state or synthetic result.
        if (simPolicy_)
        {
            Respond(view, simPolicy_(view));
            std::lock_guard<std::mutex> lock(simRig_->simMutex_);
            ++simHandled_;
            simRig_->simChanged_.notify_all();
        }
    }
    void Mapping(bool flipped)
    {
        auto &s = *simRig_;
        EXPECT_CALL(*s.simRil_, GetRadioProtocol(testing::_, testing::_))
            .Times(2)
            .WillRepeatedly(
                [flipped](int slot, const auto &event)
                {
                    auto reply = std::make_shared<RadioProtocol>();
                    reply->slotId = slot;
                    reply->modemId = flipped ? 1 - slot : slot;
                    reply->technology = flipped ? (slot == 1 ? 0x11 : 0x22) : (slot == 0 ? 0x11 : 0x22);
                    Rig::Reply({slot, event->GetOwner(), event->GetInnerEventId()}, reply);
                    return 0;
                });
        s.simManager_->GetRadioProtocol(0);
        s.simManager_->GetRadioProtocol(1);
        const auto deadline = std::chrono::steady_clock::now() + 3s;
        while (
            (s.simManager_->GetRadioProtocolSlotIdByModemId(flipped ? 0 : 1) != 1 ||
             (flipped && (s.simManager_->GetRadioProtocolTech(1) != 0x11 || s.simManager_->GetRadioProtocolTech(0) != 0x22))) &&
            std::chrono::steady_clock::now() < deadline)
            std::this_thread::yield();
        ASSERT_EQ(s.simManager_->GetRadioProtocolSlotIdByModemId(flipped ? 0 : 1), 1);
        if (flipped)
        {
            EXPECT_EQ(s.simManager_->GetRadioProtocolTech(1), 0x11);
            EXPECT_EQ(s.simManager_->GetRadioProtocolTech(0), 0x22);
        }
    }
};
SimTest::SimTest() = default;
SimTest::~SimTest() = default;
void SimTest::SetUp() { simEnvironment_ = std::make_unique<Environment>(); }
void SimTest::TearDown()
{
    RecordProperty("business_assertions_before_cleanup", HasFailure() ? "FAIL" : "PASS");
    simEnvironment_.reset();
}
Card SimTest::AddCard(std::string name, CardKind kind, State state, Lock lock)
{
    if (kind != CardKind::Usim || state != State::Locked || lock != Lock::Pin)
        SkipCapability("UNSUPPORTED: controlled Primary material is a PIN-locked USIM");
    if (simEnvironment_->simDeclared_)
        SkipCapability("UNSUPPORTED: Primary fixture has one controlled target card; additional resources are not "
                       "declared by this material");
    Card card{std::move(name), 1, kind, "8900000000000000001"};
    simEnvironment_->simDeclared_ = card;
    return card;
}
void SimTest::StartPrimary(const Card &card)
{
    auto &e = *simEnvironment_;
    // Legacy closure has two modem routes and one controlled PIN-locked USIM.
    if (card.simPhysicalSlot_ != 1 || card.simKind_ != CardKind::Usim || card.simIccid_ != "8900000000000000001")
        SkipCapability("UNSUPPORTED: requested Primary resource is unavailable in this controlled material");
    e.simRig_ = std::make_unique<Rig>(e.simPath_ == PrimaryPath::Direct);
    auto &s = *e.simRig_;
    ASSERT_TRUE(s.StartLockedCard());
    bool present = false;
    EXPECT_EQ(s.simManager_->HasSimCard(card.simPhysicalSlot_, present), TELEPHONY_ERR_SUCCESS);
    ASSERT_TRUE(present);
    ASSERT_TRUE(s.simManager_->IsSimActive(card.simPhysicalSlot_));
    if (e.simPath_ != PrimaryPath::Direct)
        e.Mapping(!e.simPath_.has_value());
    s.ClearObservations();
    s.Permit();
    EXPECT_CALL(*s.simRil_, SetPrimarySlot(testing::_, testing::_))
        .Times(e.simPath_ == PrimaryPath::Direct ? 1 : 0)
        .WillRepeatedly(
            [&e](int slot, const auto &event)
            {
                EXPECT_EQ(slot, 1);
                EXPECT_TRUE(std::dynamic_pointer_cast<MultiSimController>(event->GetOwner()));
                auto &s = *e.simRig_;
                s.simObservation_.Add("ril_primary", {{"slot", std::to_string(slot)}});
                e.Capture({{slot, event->GetOwner(), event->GetInnerEventId()}, {}});
                return 0;
            });
    EXPECT_CALL(*s.simRil_, SetRadioProtocol(testing::_, testing::_, testing::_))
        .Times(e.simPath_ == PrimaryPath::ThreePhase ? e.simExpected_ : 0)
        .WillRepeatedly(
            [&e](int slot, RadioProtocol protocol, const auto &event)
            {
                EXPECT_EQ(protocol.slotId, slot);
                EXPECT_TRUE(std::dynamic_pointer_cast<RadioProtocolController>(event->GetOwner()));
                if (e.simExpected_ == 24 && static_cast<int>(protocol.phase) == 4)
                    EXPECT_EQ(protocol.status, RadioProtocolStatus::RADIO_PROTOCOL_STATUS_FAIL);
                auto &s = *e.simRig_;
                s.simObservation_.Add("ril_protocol", {{"slot", std::to_string(slot)},
                                                   {"session", std::to_string(protocol.sessionId)},
                                                   {"phase", std::to_string(static_cast<int>(protocol.phase))},
                                                   {"modem", std::to_string(protocol.modemId)},
                                                   {"technology", std::to_string(protocol.technology)}});
                e.Capture({{slot, event->GetOwner(), event->GetInnerEventId()}, protocol});
                return 0;
            });
}
int SimTest::SelectPrimary(const Card &card)
{
    auto &e = *simEnvironment_;
    return e.simResult_ = e.simRig_->SetPrimarySlotId(card.simPhysicalSlot_);
}
void SimTest::ExpectPrimaryResult(bool success)
{
    EXPECT_EQ(simEnvironment_->simResult_, success ? TELEPHONY_ERR_SUCCESS : TELEPHONY_ERR_LOCAL_PTR_NULL);
}
void SimTest::ExpectPrimaryIdle()
{
    auto &s = *simEnvironment_->simRig_;
    const auto deadline = std::chrono::steady_clock::now() + 3s;
    while (s.simManager_->IsSetPrimarySlotIdInProgress() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    EXPECT_FALSE(s.simManager_->IsSetPrimarySlotIdInProgress());
}
void SimTest::ExpectPrimary(const Card &card, const std::string &identity)
{
    auto &s = *simEnvironment_->simRig_;
    int actual = -1;
    EXPECT_EQ(s.simManager_->GetPrimarySlotId(actual), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(actual, card.simPhysicalSlot_);
    EXPECT_EQ(s.simManager_->GetDefaultCellularDataSlotId(), card.simPhysicalSlot_);
    std::lock_guard<std::mutex> lock(s.simMutex_);
    EXPECT_EQ(s.simParametersDb_["persist.telephony.MainSlotId"], std::to_string(card.simPhysicalSlot_))
        << "PRIMARY_COMMIT_TARGET";
    EXPECT_EQ(s.simParametersDb_["persist.telephony.MainCellularDataSlotId"], std::to_string(card.simPhysicalSlot_));
    if (!identity.empty())
        EXPECT_EQ(s.simParametersDb_["persist.telephony.MainCard.Iccid"], identity);
}
void PrimaryProtocol::ExpectPreviousPrimary(int previous, const std::string &identity)
{
    auto &s = *simTest_.simEnvironment_->simRig_;
    std::lock_guard<std::mutex> lock(s.simMutex_);
    EXPECT_EQ(s.simParametersDb_["persist.telephony.MainSlotId"], std::to_string(previous));
    EXPECT_NE(s.simParametersDb_["persist.telephony.MainCellularDataSlotId"], "1");
    if (!identity.empty())
        EXPECT_EQ(s.simParametersDb_["persist.telephony.MainCard.Iccid"], identity) << "ROLLBACK_ICCID";
}
void PrimaryProtocol::ExpectNotifications(bool committed, unsigned requests, bool direct)
{
    auto &s = *simTest_.simEnvironment_->simRig_;
    std::lock_guard<std::mutex> lock(s.simMutex_);
    s.ExpectNotifications(committed, requests, direct);
}
void SimTest::ExpectPrimaryChanged(const Card &card)
{
    auto &e = *simEnvironment_;
    auto &s = *e.simRig_;
    EXPECT_EQ(card.simPhysicalSlot_, 1); // Capability of this controlled Legacy route.
    std::lock_guard<std::mutex> lock(s.simMutex_);
    s.ExpectNotifications(true, e.simPath_.has_value() ? 1 : 0, e.simPath_ == PrimaryPath::Direct);
}
void PrimaryProtocol::AutoReply(std::function<PrimaryReply(const PrimaryRequest &)> policy)
{
    auto &e = *simTest_.simEnvironment_;
    if (!e.simRequests_.empty())
        throw std::logic_error("Configure response policy before starting the request");
    e.simPolicy_ = std::move(policy);
}
void PrimaryProtocol::Configure(PrimaryPath path, unsigned expected)
{
    auto &e = *simTest_.simEnvironment_;
    if (e.simRig_)
        throw std::logic_error("Configure before initialization");
    e.simPath_ = path;
    e.simExpected_ = expected;
}
void PrimaryProtocol::SetPreviousPrimary(int slot, const std::string &identity)
{
    auto &s = *simTest_.simEnvironment_->simRig_;
    std::lock_guard<std::mutex> lock(s.simMutex_);
    s.simParametersDb_["persist.telephony.MainSlotId"] = std::to_string(slot);
    if (!identity.empty())
        s.simParametersDb_["persist.telephony.MainCard.Iccid"] = identity;
}
void PrimaryProtocol::ExpectUncommitted(const Card &card)
{
    auto &s = *simTest_.simEnvironment_->simRig_;
    std::lock_guard<std::mutex> lock(s.simMutex_);
    EXPECT_NE(s.simParametersDb_["persist.telephony.MainSlotId"], std::to_string(card.simPhysicalSlot_)) << "NO_EARLY_COMMIT";
}
void PrimaryProtocol::Begin(const Card &card)
{
    auto &e = *simTest_.simEnvironment_;
    e.simCaller_ = std::async(std::launch::async, [&e, card] { return e.simRig_->SetPrimarySlotId(card.simPhysicalSlot_); });
}
std::vector<PrimaryRequest> PrimaryProtocol::WaitRequests(size_t count, std::chrono::milliseconds timeout)
{
    auto &e = *simTest_.simEnvironment_;
    auto &s = *e.simRig_;
    std::unique_lock<std::mutex> lock(s.simMutex_);
    if (!s.simChanged_.wait_for(lock, timeout,
                            [&] { return e.simRequests_.size() >= count && (!e.simPolicy_ || e.simHandled_ >= count); }))
        throw std::runtime_error("Primary protocol request deadline exceeded");
    std::vector<PrimaryRequest> out;
    for (size_t i = 0; i < e.simRequests_.size(); ++i)
    {
        const auto &r = e.simRequests_[i];
        out.push_back({i, r.simTransport_.simSlot_, r.simProtocol_.sessionId, static_cast<int>(r.simProtocol_.phase),
                       r.simProtocol_.modemId, r.simProtocol_.technology});
    }
    return out;
}
void PrimaryProtocol::ExpectPending(std::chrono::milliseconds duration)
{
    auto &e = *simTest_.simEnvironment_;
    EXPECT_EQ(e.simCaller_.wait_for(duration), std::future_status::timeout);
    EXPECT_TRUE(e.simRig_->simManager_->IsSetPrimarySlotIdInProgress());
}
void PrimaryProtocol::Reply(const PrimaryRequest &request, int delta)
{
    simTest_.simEnvironment_->Respond(request, PrimaryReply::Success, delta);
}
void PrimaryProtocol::Notify(const PrimaryRequest &request)
{
    simTest_.simEnvironment_->Respond(request, PrimaryReply::Notify);
}
void PrimaryProtocol::Reject(const PrimaryRequest &request)
{
    simTest_.simEnvironment_->Respond(request, PrimaryReply::GenericError);
}
void PrimaryProtocol::Finish(std::chrono::milliseconds timeout)
{
    auto &e = *simTest_.simEnvironment_;
    if (e.simCaller_.valid())
    {
        ASSERT_EQ(e.simCaller_.wait_for(timeout), std::future_status::ready);
        e.simResult_ = e.simCaller_.get();
    }
}
void PrimaryProtocol::ExpectRoute(const Card &card)
{
    EXPECT_EQ(simTest_.simEnvironment_->simRig_->simManager_->GetRadioProtocolSlotIdByModemId(0), card.simPhysicalSlot_);
}
void SimTest::Start()
{
    if (!simEnvironment_->simDeclared_)
        throw std::logic_error("Prepare a card before Start");
    StartPrimary(*simEnvironment_->simDeclared_);
}
int SimTest::CardCapacity()
{
    if (!simEnvironment_->simRig_)
        throw std::logic_error("Start Primary before querying its initialized resources");
    return simEnvironment_->simRig_->simManager_->GetMaxSimCount();
}
int SimTest::ReadCapacity()
{
    if (!simEnvironment_->simRig_)
        throw std::logic_error("Start Primary before querying its initialized resources");
    return simEnvironment_->simRig_->simManager_->GetRealSimCount();
}
bool SimTest::ParameterBoundaryObserved()
{
    SkipCapability("UNSUPPORTED: use the initialization-free count material for parameter diagnostics");
}
State SimTest::ReadCardState(const Card &card)
{
    if (!simEnvironment_->simRig_)
        throw std::logic_error("Start before observing the card");
    SimState state{};
    EXPECT_EQ(simEnvironment_->simRig_->simManager_->GetSimState(card.simPhysicalSlot_, state), TELEPHONY_ERR_SUCCESS);
    switch (state)
    {
    case SimState::SIM_STATE_NOT_PRESENT:
        return State::Absent;
    case SimState::SIM_STATE_LOCKED:
        return State::Locked;
    case SimState::SIM_STATE_READY:
        return State::Ready;
    case SimState::SIM_STATE_NOT_READY:
        return State::NotReady;
    default:
        return State::Unknown;
    }
}
Card SimTest::ExistingCard(int slot)
{
    if (!simEnvironment_->simRig_)
        throw std::logic_error("Start before observing the card");
    auto &manager = *simEnvironment_->simRig_->simManager_;
    if (slot < 0 || slot >= manager.GetMaxSimCount())
        SkipCapability("UNSUPPORTED: card endpoint is outside this material");
    CardType kind{};
    EXPECT_EQ(manager.GetCardType(slot, kind), TELEPHONY_ERR_SUCCESS);
    std::u16string identity;
    EXPECT_EQ(manager.GetSimIccId(slot, identity), TELEPHONY_ERR_SUCCESS);
    return {"existing-" + std::to_string(slot), slot,
            kind == CardType::SINGLE_MODE_USIM_CARD  ? CardKind::Usim
            : kind == CardType::SINGLE_MODE_SIM_CARD ? CardKind::Sim
                                                     : CardKind::Unknown,
            std::string(identity.begin(), identity.end())};
}
void SimTest::ExpectReadableCard(const Card &card)
{
    auto state = ReadCardState(card);
    bool present = false;
    EXPECT_EQ(simEnvironment_->simRig_->simManager_->HasSimCard(card.simPhysicalSlot_, present), TELEPHONY_ERR_SUCCESS);
    if (state == State::Absent)
        EXPECT_FALSE(present);
    if (state == State::Ready || state == State::Locked)
        EXPECT_TRUE(present);
}
void SimTest::ExpectCardState(const Card &card, State state)
{
    EXPECT_EQ(ReadCardState(card), state);
    ExpectReadableCard(card);
    CardType kind{};
    EXPECT_EQ(simEnvironment_->simRig_->simManager_->GetCardType(card.simPhysicalSlot_, kind), TELEPHONY_ERR_SUCCESS);
    const auto observed = kind == CardType::SINGLE_MODE_USIM_CARD  ? CardKind::Usim
                          : kind == CardType::SINGLE_MODE_SIM_CARD ? CardKind::Sim
                                                                   : CardKind::Unknown;
    EXPECT_EQ(observed, state == State::Absent ? CardKind::Unknown : card.simKind_);
}
void SimTest::ExpectStateNotification(const Card &, State, Lock)
{
    SkipCapability("UNSUPPORTED: this Primary material observes role notifications, not card-state subscriptions");
}
void SimTest::ChangeCard(const Card &, State, Lock)
{
    SkipCapability("UNSUPPORTED: this Primary bootstrap material does not declare mutable card states");
}
UnlockResult SimTest::UnlockPin(const Card &, const std::string &)
{
    SkipCapability("UNSUPPORTED: this Primary bootstrap material does not declare PIN mutation");
}
UnlockResult SimTest::UnlockPuk(const Card &, const std::string &, const std::string &)
{
    SkipCapability("UNSUPPORTED: this Primary bootstrap material does not declare PUK mutation");
}

} // namespace SimGuard
