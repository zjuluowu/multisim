#include "sim_protocol_test.h"
#include "shared/unlock_pin_scenario.h"
#include "shared/physical_card_state_scenario.h"
namespace SimGuard {
using SimAdvancedTest=SimTest; // Historical suite label, not a Framework Fixture.

TEST_F(SimAdvancedTest, PIN_001)
{
    StateProtocol protocol(*this);
    protocol.Start(1);
    protocol.Change(0, {State::Locked, CardKind::Usim, "fixture-A", Lock::Pin});
    ExerciseWrongThenSuccessfulPin(
        [&](const char *pin) { return protocol.UnlockPin(0, pin); },
        [&] { ExpectCard(protocol.Observe().cards.at(0), 0, State::Locked, CardKind::Usim); });
    // Card readiness is established by a separate RIL state observation.
    protocol.Notify(0); protocol.Complete(); protocol.Observe("pin-success-status");
    ExpectCard(protocol.Observe().cards.at(0), 0, State::Ready, CardKind::Usim);
}
TEST_F(SimAdvancedTest, PIN_002_CommandFailure)
{
    StateProtocol protocol(*this);
    protocol.Start(1);
    protocol.Change(0, {State::Locked, CardKind::Usim, "fixture-A", Lock::Pin});
    protocol.FailPin(true);
    auto failed = protocol.UnlockPin(0, "1234");
    EXPECT_NE(failed.error, 0);
    EXPECT_EQ(failed.result, Unlock::Failure);
    ExpectCard(protocol.Observe().cards.at(0), 0, State::Locked, CardKind::Usim);
    protocol.Observe("pin-command-failure");
}
TEST_F(SimAdvancedTest, DUAL_001)
{
    StateProtocol protocol(*this);
    protocol.Start(2);
    protocol.Change(0, {State::Ready, CardKind::Usim, "fixture-A"});
    protocol.Change(1, {State::Locked, CardKind::Sim, "fixture-B", Lock::Puk});
    protocol.Change(0, {});
    const auto snapshot = protocol.Observe();
    ASSERT_EQ(snapshot.cards.size(), 2u);
    ExpectCard(snapshot.cards.at(0), 0, State::Absent, CardKind::Unknown);
    ExpectCard(snapshot.cards.at(1), 1, State::Locked, CardKind::Sim);
    protocol.Change(0, {State::Ready, CardKind::Sim, "fixture-C"});
    ExpectCard(protocol.Observe().cards.at(1), 1, State::Locked, CardKind::Sim);
}
TEST_F(SimAdvancedTest, RIL_001_DuplicateAndError)
{
    StateProtocol protocol(*this);
    protocol.Start(1);
    protocol.Change(0, {});
    protocol.Notify(0); protocol.Settle(); ASSERT_GT(protocol.RespondAll(true), 0u);
    protocol.Complete(); protocol.Observe("ril-error");
    // Error-state preservation is a C observation, not an approved transition policy.
    // Preserve the query trace; only later valid device facts carry the strong state Oracle.
    protocol.Change(0, {State::Ready, CardKind::Usim, "fixture-A"});
    protocol.ReplayLast(); protocol.Complete(); protocol.Observe("duplicate-ready");
    ExpectCard(protocol.Observe().cards.at(0), 0, State::Ready, CardKind::Usim);
}
// Separate suite: preserves failing evidence, never silently skipped/xfail or counted as compatibility PASS.
TEST_F(SimAdvancedTest, DEFECT_001_StaleReadyAfterRemoval)
{
    StateProtocol protocol(*this);
    protocol.Start(1);
    protocol.Change(0, {State::Ready, CardKind::Usim, "fixture-A"});
    protocol.Notify(0); protocol.Settle(); ASSERT_GT(protocol.Pending(), 0u); // hold old READY responses
    protocol.DeviceChange(0, {}); protocol.Settle();
    size_t removals = 0;
    for (unsigned round = 0; round < 32; ++round) {
        auto delivered = protocol.RespondMatching([](int slot, const DeviceCard &card) {
            return slot == 0 && card.state == State::Absent;
        });
        removals += delivered;
        protocol.Settle();
        if (!delivered) break;
    }
    ASSERT_GT(removals, 0u) << "no actual removal response to inject";
    protocol.Observe("removed");
    ExpectCard(protocol.Observe().cards.at(0), 0, State::Absent, CardKind::Unknown);
    ASSERT_GT(protocol.RespondAll(), 0u) << "no held READY response to inject";
    protocol.Complete(); protocol.Observe("stale-ready");
    // Physical card remains absent; its old response must not resurrect a ready card.
    ExpectCard(protocol.Observe().cards.at(0), 0, State::Absent, CardKind::Unknown);
}

namespace {
void ExpectSameSlot(const StateCheckpoint &actual, const StateCheckpoint &expected)
{
    EXPECT_EQ(actual.card.present, expected.card.present);
    EXPECT_EQ(actual.card.state, expected.card.state);
    EXPECT_EQ(actual.card.kind, expected.card.kind);
    EXPECT_EQ(actual.card.iccid, expected.card.iccid);
    EXPECT_EQ(actual.acceptedIccStatus, expected.acceptedIccStatus);
    EXPECT_EQ(actual.modemReady, expected.modemReady);
    EXPECT_EQ(actual.registry.size(), expected.registry.size());
    EXPECT_EQ(actual.stateObserverCalls, expected.stateObserverCalls);
    EXPECT_EQ(actual.cardTypeObserverCalls, expected.cardTypeObserverCalls);
}

void ExpectLatestRegistry(const StateCheckpoint &checkpoint, State state, CardKind kind, Lock reason = Lock::None)
{
    ASSERT_FALSE(checkpoint.registry.empty());
    const auto &last = checkpoint.registry.back();
    EXPECT_EQ(last.slot, checkpoint.card.slot);
    EXPECT_EQ(last.state, state);
    EXPECT_EQ(last.kind, kind);
    EXPECT_EQ(last.reason, reason);
}

void RecordCheckpoint(const std::string &key, const StateCheckpoint &checkpoint)
{
    testing::Test::RecordProperty(key, Describe(StateSnapshot{{checkpoint.card}}) +
        " acceptedIccStatus=" + std::to_string(checkpoint.acceptedIccStatus) +
        " present=" + std::to_string(checkpoint.card.present) +
        " modemReady=" + std::to_string(checkpoint.modemReady) +
        " registry=" + std::to_string(checkpoint.registry.size()) +
        " observer=" + std::to_string(checkpoint.stateObserverCalls) +
        " typeObserver=" + std::to_string(checkpoint.cardTypeObserverCalls) +
        " common=" + std::to_string(checkpoint.commonEvents) +
        " request=" + std::to_string(checkpoint.lastStatusRequest));
}
}

TEST_F(SimAdvancedTest, MappingAbsentDoesNotAdvanceDeviceStatusWatermark)
{
    StateProtocol protocol(*this);
    for (const bool acceptNewerDeviceReply : {false, true}) {
        const std::string trace = acceptNewerDeviceReply ? "newer_" : "late_";
        SCOPED_TRACE(trace);
        protocol.Start(2);
        protocol.Change(0, {State::Locked, CardKind::Sim, "mapping-neighbor", Lock::Pin});
        protocol.Change(1, {State::Ready, CardKind::Usim, "mapping-original"});
        const auto neighbor = protocol.Checkpoint(0);
        const auto ready = protocol.Checkpoint(1);
        RecordCheckpoint(trace + "neighbor_before", neighbor);

        protocol.Notify(1);
        protocol.Settle();
        ASSERT_EQ(protocol.Pending(), 1u);
        const auto held = protocol.Checkpoint(1);
        ASSERT_GT(held.lastStatusRequest, ready.lastStatusRequest);
        ASSERT_EQ(protocol.NotifyMapping(1), 0);
        const auto software = protocol.Checkpoint(1);
        ASSERT_EQ(software.card.state, State::Absent);
        EXPECT_EQ(software.card.kind, CardKind::Unknown);
        EXPECT_TRUE(software.card.iccid.empty());
        EXPECT_EQ(software.acceptedIccStatus, static_cast<int>(ObservedIccState::Absent));
        EXPECT_EQ(software.lastStatusRequest, held.lastStatusRequest);
        EXPECT_EQ(software.registry.size(), ready.registry.size() + 1);
        EXPECT_EQ(software.stateObserverCalls, ready.stateObserverCalls + 1);
        ExpectLatestRegistry(software, State::Absent, CardKind::Unknown);

        if (acceptNewerDeviceReply) {
            protocol.DeviceChange(1, {});
            protocol.Settle();
            ASSERT_EQ(protocol.RespondMatching([](int slot, const DeviceCard &card) {
                return slot == 1 && card.state == State::Absent;
            }), 1u);
            const auto newer = protocol.Checkpoint(1);
            EXPECT_EQ(newer.lastStatusRequest, held.lastStatusRequest + 1);
            ExpectSameSlot(newer, software);
            RecordCheckpoint(trace + "k_plus_1", newer);
        }
        ASSERT_EQ(protocol.RespondMatching([](int slot, const DeviceCard &card) {
            return slot == 1 && card.state == State::Ready;
        }), 1u);
        const auto after = protocol.Checkpoint(1);
        if (acceptNewerDeviceReply) {
            ExpectSameSlot(after, software);
            EXPECT_EQ(after.commonEvents, software.commonEvents);
        } else {
            EXPECT_TRUE(after.card.present);
            EXPECT_EQ(after.card.state, State::Ready);
            EXPECT_EQ(after.card.kind, CardKind::Usim);
            EXPECT_EQ(after.card.iccid, ready.card.iccid);
            EXPECT_EQ(after.acceptedIccStatus, static_cast<int>(ObservedIccState::Ready));
            EXPECT_EQ(after.registry.size(), software.registry.size() + 1);
            EXPECT_EQ(after.stateObserverCalls, software.stateObserverCalls + 1);
            EXPECT_EQ(after.commonEvents, software.commonEvents + 1);
            ExpectLatestRegistry(after, State::Ready, CardKind::Usim);
        }
        const auto neighborAfter = protocol.Checkpoint(0);
        ExpectSameSlot(neighborAfter, neighbor);
        RecordCheckpoint(trace + "software_absent", software);
        RecordCheckpoint(trace + "after_k", after);
        RecordCheckpoint(trace + "neighbor_after", neighborAfter);
        protocol.Stop();
    }
}

TEST_F(SimAdvancedTest, UnknownFilteredAndRepeatedAbsentKeepSeparateEffects)
{
    StateProtocol protocol(*this);
    protocol.Start(2);
    protocol.Change(0, {State::Ready, CardKind::Sim, "filter-neighbor"});
    protocol.Change(1, {State::Ready, CardKind::Usim, "filter-current"});
    const auto neighbor = protocol.Checkpoint(0);
    const auto ready = protocol.Checkpoint(1);

    protocol.DeviceChange(1, {});
    protocol.Settle();
    ASSERT_EQ(protocol.Pending(), 1u);
    protocol.SetSenseSwitch(1, true);
    ASSERT_EQ(protocol.RespondAll(), 1u); // This fresh ABSENT would revoke READY outside the filter.
    protocol.Notify(1);
    protocol.Settle();
    EXPECT_EQ(protocol.Pending(), 0u);
    const auto switching = protocol.Checkpoint(1);
    ExpectSameSlot(switching, ready);
    EXPECT_EQ(switching.commonEvents, ready.commonEvents);
    protocol.SetSenseSwitch(1, false);

    protocol.SpecifyIccid(1, "filter-current");
    protocol.Change(1, {});
    const auto mismatch = protocol.Checkpoint(1);
    ExpectSameSlot(mismatch, ready);
    EXPECT_EQ(mismatch.commonEvents, ready.commonEvents);
    protocol.SpecifyIccid(1, "");
    protocol.Notify(1);
    protocol.Complete();
    const auto absent = protocol.Checkpoint(1);
    EXPECT_EQ(absent.acceptedIccStatus, static_cast<int>(ObservedIccState::Absent));
    EXPECT_FALSE(absent.card.present);
    EXPECT_EQ(absent.card.state, State::Absent);
    EXPECT_TRUE(absent.card.iccid.empty());
    EXPECT_EQ(absent.registry.size(), ready.registry.size() + 1);
    EXPECT_EQ(absent.stateObserverCalls, ready.stateObserverCalls + 1);
    ExpectLatestRegistry(absent, State::Absent, CardKind::Unknown);
    protocol.Notify(1);
    protocol.Complete();
    const auto duplicate = protocol.Checkpoint(1);
    ExpectSameSlot(duplicate, absent);
    EXPECT_EQ(duplicate.commonEvents, absent.commonEvents);

    protocol.Change(1, {State::Ready, CardKind::Usim, "filter-current"});
    const auto revived = protocol.Checkpoint(1);
    protocol.FailNextRegistryUpdate();
    protocol.Change(1, {});
    const auto failedRegistry = protocol.Checkpoint(1);
    EXPECT_EQ(failedRegistry.registry.size(), revived.registry.size() + 1);
    EXPECT_EQ(failedRegistry.stateObserverCalls, revived.stateObserverCalls + 1);
    protocol.Notify(1);
    protocol.Complete();
    const auto retriedRegistry = protocol.Checkpoint(1);
    EXPECT_EQ(retriedRegistry.registry.size(), failedRegistry.registry.size() + 1);
    EXPECT_EQ(retriedRegistry.stateObserverCalls, failedRegistry.stateObserverCalls);
    EXPECT_EQ(retriedRegistry.commonEvents, failedRegistry.commonEvents);
    ExpectLatestRegistry(retriedRegistry, State::Absent, CardKind::Unknown);
    protocol.Notify(1);
    protocol.Complete();
    ExpectSameSlot(protocol.Checkpoint(1), retriedRegistry);

    protocol.Change(1, {State::Ready, CardKind::Usim, "filter-current"});
    protocol.Change(1, {State::Unknown, CardKind::Usim, "filter-current"});
    const auto unknown = protocol.Checkpoint(1);
    EXPECT_TRUE(unknown.card.present);
    EXPECT_EQ(unknown.acceptedIccStatus, static_cast<int>(ObservedIccState::Unknown));
    EXPECT_FALSE(unknown.modemReady);
    ExpectLatestRegistry(unknown, State::Unknown, CardKind::Usim);

    protocol.Change(1, {State::Ready, CardKind::Usim, "filter-current"});
    const auto beforeUnavailable = protocol.Checkpoint(1);
    protocol.RadioUnavailable(1);
    const auto unavailable = protocol.Checkpoint(1);
    EXPECT_EQ(unavailable.acceptedIccStatus, static_cast<int>(ObservedIccState::Unknown));
    EXPECT_TRUE(unavailable.card.iccid.empty());
    EXPECT_FALSE(unavailable.modemReady);
    EXPECT_EQ(unavailable.lastStatusRequest, beforeUnavailable.lastStatusRequest);
    ExpectLatestRegistry(unavailable, State::Unknown, CardKind::Unknown);
    ExpectSameSlot(protocol.Checkpoint(0), neighbor);
    RecordCheckpoint("sense_filtered", switching);
    RecordCheckpoint("iccid_filtered", mismatch);
    RecordCheckpoint("accepted_absent", absent);
    RecordCheckpoint("registry_failed", failedRegistry);
    RecordCheckpoint("registry_retried", retriedRegistry);
    RecordCheckpoint("raw_unknown", unknown);
    RecordCheckpoint("unavailable", unavailable);

    protocol.DeviceChange(1, {State::Ready, CardKind::Usim, "filter-current"});
    protocol.DeviceChange(0, {State::Locked, CardKind::Sim, "filter-neighbor", Lock::Puk});
    protocol.Settle();
    ASSERT_EQ(protocol.Pending(), 2u);
    ASSERT_EQ(protocol.RespondMatching([](int slot, const DeviceCard &) { return slot == 0; }), 1u);
    const auto concurrentNeighbor = protocol.Checkpoint(0);
    ExpectLatestRegistry(concurrentNeighbor, State::Locked, CardKind::Sim, Lock::Puk);
    ExpectSameSlot(protocol.Checkpoint(1), unavailable);
    ASSERT_EQ(protocol.RespondMatching([](int slot, const DeviceCard &) { return slot == 1; }), 1u);
    ExpectLatestRegistry(protocol.Checkpoint(1), State::Ready, CardKind::Usim);
    ExpectSameSlot(protocol.Checkpoint(0), concurrentNeighbor);
}

TEST_F(SimAdvancedTest, RawLockChangesAndRepeatedObservations)
{
    StateProtocol protocol(*this);
    protocol.Start(2);
    protocol.Change(0, {State::Ready, CardKind::Sim, "lock-neighbor"});
    protocol.Change(1, {State::Locked, CardKind::Usim, "lock-current", Lock::Pin});
    const auto pin = protocol.Checkpoint(1);
    const auto neighbor = protocol.Checkpoint(0);
    EXPECT_EQ(pin.acceptedIccStatus, static_cast<int>(ObservedIccState::Pin));
    ExpectLatestRegistry(pin, State::Locked, CardKind::Usim, Lock::Pin);
    protocol.Change(1, {State::Locked, CardKind::Usim, "lock-current", Lock::Puk});
    const auto puk = protocol.Checkpoint(1);
    EXPECT_EQ(puk.card.state, State::Locked);
    EXPECT_EQ(puk.acceptedIccStatus, static_cast<int>(ObservedIccState::Puk));
    EXPECT_EQ(puk.registry.size(), pin.registry.size() + 1);
    EXPECT_EQ(puk.stateObserverCalls, pin.stateObserverCalls + 1);
    ExpectLatestRegistry(puk, State::Locked, CardKind::Usim, Lock::Puk);
    protocol.Notify(1);
    protocol.Complete();
    ExpectSameSlot(protocol.Checkpoint(1), puk);
    protocol.Change(1, {State::Ready, CardKind::Usim, "lock-current"});
    const auto ready = protocol.Checkpoint(1);
    EXPECT_EQ(ready.acceptedIccStatus, static_cast<int>(ObservedIccState::Ready));
    ExpectLatestRegistry(ready, State::Ready, CardKind::Usim);
    ExpectSameSlot(protocol.Checkpoint(0), neighbor);
    RecordCheckpoint("pin", pin);
    RecordCheckpoint("puk", puk);
    RecordCheckpoint("ready", ready);
}

TEST_F(SimAdvancedTest, RawCardTypeSwitchKeepsIndependentStateSnapshot)
{
    StateProtocol protocol(*this);
    protocol.Start(2);
    protocol.Change(0, {State::Ready, CardKind::Sim, "type-neighbor"});
    protocol.Change(1, {State::Ready, CardKind::Usim, "type-original"});
    const auto ready = protocol.Checkpoint(1);
    const auto neighbor = protocol.Checkpoint(0);
    protocol.Change(1, {State::Ready, CardKind::Sim, "type-original"});
    const auto changed = protocol.Checkpoint(1);
    EXPECT_EQ(changed.card.state, State::Ready);
    EXPECT_EQ(changed.card.kind, CardKind::Sim);
    EXPECT_EQ(changed.acceptedIccStatus, ready.acceptedIccStatus);
    EXPECT_EQ(changed.registry.size(), ready.registry.size());
    EXPECT_EQ(changed.stateObserverCalls, ready.stateObserverCalls);
    EXPECT_EQ(changed.commonEvents, ready.commonEvents);
    EXPECT_EQ(changed.cardTypeObserverCalls, ready.cardTypeObserverCalls + 1);
    ExpectLatestRegistry(changed, State::Ready, CardKind::Usim);
    protocol.Change(1, {State::Ready, CardKind::Sim, "type-replacement"});
    const auto replaced = protocol.Checkpoint(1);
    ExpectSameSlot(replaced, changed);
    protocol.Change(1, {});
    protocol.Change(1, {State::Ready, CardKind::Sim, "type-replacement"});
    const auto enumerated = protocol.Checkpoint(1);
    EXPECT_EQ(enumerated.card.iccid, "type-replacement");
    ExpectLatestRegistry(enumerated, State::Ready, CardKind::Sim);
    ExpectSameSlot(protocol.Checkpoint(0), neighbor);
    RecordCheckpoint("old", ready);
    RecordCheckpoint("same_raw_type", changed);
    RecordCheckpoint("same_raw_iccid", replaced);
    RecordCheckpoint("new_device_observation", enumerated);
}
}

namespace SimGuard {
TEST_F(SimAdvancedTest, PhysicalCardStateProjection)
{
    StateProtocol protocol(*this);
    protocol.Start(2);
    for (int slot : {0, 1}) {
        const auto initial = protocol.Checkpoint(slot);
        EXPECT_FALSE(initial.card.present);
        EXPECT_EQ(initial.card.state, State::Unknown);
        EXPECT_EQ(initial.acceptedIccStatus, static_cast<int>(ObservedIccState::Unknown));
        EXPECT_EQ(initial.card.kind, CardKind::Unknown);
        EXPECT_TRUE(initial.registry.empty());
    }
    bool replaced = false;
    const auto trace = ExercisePhysicalCardState([&](const CardStatusInput &input) {
        SCOPED_TRACE(input.name);
        const int slot = input.slot;
        using A = CardStatusAction;
        switch (input.action) {
            case A::UnlockPin:
                EXPECT_EQ(protocol.UnlockPin(slot, "1234").result, Unlock::Ok);
                return;
            case A::UnlockPuk:
                EXPECT_EQ(protocol.UnlockPuk(slot, "1234", "12345678").result, Unlock::Ok);
                return;
            case A::HoldReady:
                protocol.Notify(slot);
                protocol.Settle();
                ASSERT_GT(protocol.Pending(), 0u);
                return;
            case A::ReleaseReady:
                ASSERT_GT(protocol.RespondAll(), 0u);
                protocol.Complete();
                return;
            case A::Observe:
            case A::Replace:
                break;
        }
        constexpr State states[] {State::Unknown, State::Absent, State::Ready, State::Locked, State::Locked};
        constexpr Lock reasons[] {Lock::None, Lock::None, Lock::None, Lock::Pin, Lock::Puk};
        constexpr CardKind types[] {CardKind::Unknown, CardKind::Sim, CardKind::Usim};
        const auto raw = static_cast<int>(input.raw);
        replaced |= input.action == A::Replace;
        const char *identity = input.raw == PhysicalInput::Absent ? "" :
            (slot == 1 ? "card-peer" : (replaced ? "card-new" : "card-original"));
        const DeviceCard card {states[raw], types[static_cast<int>(input.type)], identity, reasons[raw]};
        if (input.action == A::Replace) {
            protocol.DeviceChange(slot, card);
            protocol.Settle();
            ASSERT_GT(protocol.RespondMatching([slot](int replySlot, const DeviceCard &reply) {
                return replySlot == slot && reply.iccid == "card-new";
            }), 0u);
            protocol.Settle();
        } else {
            protocol.Change(slot, card);
        }
    }, [&](int slot, bool) {
        const auto point = protocol.Checkpoint(slot);
        const auto reread = protocol.Checkpoint(slot);
        ExpectSameSlot(reread, point);
        EXPECT_EQ(reread.commonEvents, point.commonEvents);
        EXPECT_EQ(point.stateObserverCalls, point.registry.size());
        const auto last = point.registry.empty() ? nullptr : &point.registry.back();
        return CardStatusRow {
            point.card.present, static_cast<int>(point.card.state), point.acceptedIccStatus,
            static_cast<int>(point.card.kind), static_cast<int>(point.registry.size()),
            last ? static_cast<int>(last->state) : -1, last ? static_cast<int>(last->kind) : -1,
            last ? static_cast<int>(last->reason) : -1, static_cast<int>(point.cardTypeObserverCalls),
        };
    });
    RecordProperty("physical_card_state_observation", trace);
}

TEST_F(SimAdvancedTest, SameRawReplacementKeepsSlotOutputsDeduplicated)
{
    StateProtocol protocol(*this);
    for (const auto reason : {Lock::Pin, Lock::Puk}) {
        const bool pin = reason == Lock::Pin;
        const auto newType = pin ? CardKind::Sim : CardKind::Usim;
        SCOPED_TRACE(pin ? "PIN" : "PUK");
        protocol.Start(2);
        protocol.Change(0, {State::Locked, CardKind::Usim, "same-raw-original", reason});
        const auto result = pin ? protocol.UnlockPin(0, "1234") : protocol.UnlockPuk(0, "1234", "12345678");
        ASSERT_EQ(result.result, Unlock::Ok);
        const auto unlocked = protocol.Checkpoint(0);
        ASSERT_EQ(unlocked.card.state, State::NotReady);
        protocol.Change(0, {State::Locked, newType, "same-raw-replacement", reason});
        const auto replacement = protocol.Checkpoint(0);
        EXPECT_EQ(replacement.acceptedIccStatus,
            static_cast<int>(pin ? ObservedIccState::Pin : ObservedIccState::Puk));
        EXPECT_TRUE(replacement.card.present);
        EXPECT_EQ(replacement.card.state, State::NotReady);
        EXPECT_EQ(replacement.card.kind, newType);
        EXPECT_EQ(replacement.registry.size(), unlocked.registry.size());
        EXPECT_EQ(replacement.stateObserverCalls, unlocked.stateObserverCalls);
        EXPECT_EQ(replacement.commonEvents, unlocked.commonEvents);
        EXPECT_EQ(replacement.cardTypeObserverCalls, unlocked.cardTypeObserverCalls + (pin ? 1 : 0));
        RecordCheckpoint(pin ? "replacement_pin" : "replacement_puk", replacement);
        protocol.Stop();
    }
}
} // namespace SimGuard
