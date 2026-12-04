/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#include "card/records/ef_records_runtime.h"
#include "card/runtime/card_observation_runtime.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace OHOS::Telephony::MultiSim {
namespace {
constexpr uint16_t GET_RESPONSE_BYTES = 15;
constexpr uint16_t IMSI_FILE_BYTES = 9;

struct SimFieldRegistration {
    SimEfField simField_;
    const char *simScope_;
    SimCardCommandKind simCommand_;
};

constexpr SimFieldRegistration EF_FIELDS[] {
    {SimEfField::Iccid, "ICCID", SimCardCommandKind::ReadIccid},
    {SimEfField::Gid1, "GID1", SimCardCommandKind::ReadGid1},
    {SimEfField::Imsi, "IMSI", SimCardCommandKind::ReadImsi},
};

const SimFieldRegistration *FindField(SimEfField field)
{
    for (const auto &registered : EF_FIELDS) {
        if (registered.simField_ == field) { return &registered; }
    }
    return nullptr;
}

int DecodeNibble(char value)
{
    if (value >= '0' && value <= '9') { return value - '0'; }
    if (value >= 'A' && value <= 'F') { return value - 'A' + 10; }
    if (value >= 'a' && value <= 'f') { return value - 'a' + 10; }
    return -1;
}

std::optional<std::string> DecodeImsi(const std::string &hex)
{
    // TS 31.102 §4.2.2 and TS 24.008 §10.5.1.4: length, then Mobile Identity.
    if (hex.size() != IMSI_FILE_BYTES * 2) { return std::nullopt; }
    const auto at = [&](size_t nibble) { return DecodeNibble(hex[nibble]); };
    const int significant = (at(0) << 4) | at(1);
    constexpr int identityTypeMask = 0x07;
    constexpr int imsiIdentityType = 0x01;
    constexpr int oddDigitCountBit = 0x08;
    const int header = at(3);
    if (significant < 1 || significant >= IMSI_FILE_BYTES || (header & identityTypeMask) != imsiIdentityType) {
        return std::nullopt;
    }
    const bool oddDigits = (header & oddDigitCountBit) != 0;
    // Each available digit after the first is stored low nibble first.
    const size_t digitCount = significant * 2 - (oddDigits ? 1 : 2);
    if (digitCount == 0 || at(2) > 9) { return std::nullopt; }
    std::string digits(1, hex[2]);
    for (size_t i = 0; i < (IMSI_FILE_BYTES - 2) * 2; ++i) {
        const size_t byte = i / 2 + 2;
        const int digit = at(byte * 2 + (i % 2 == 0 ? 1 : 0));
        if (i + 1 < digitCount) {
            if (digit > 9) { return std::nullopt; }
            digits += static_cast<char>('0' + digit);
        } else if (digit != 0x0f) {
            return std::nullopt;
        }
    }
    return digits;
}

std::optional<uint16_t> FileSize(const std::string &hex)
{
    // Same transparent EF metadata offsets as IccFileController::ProcessBinarySize.
    constexpr size_t sizeHigh = 2;
    constexpr size_t sizeLow = 3;
    constexpr size_t fileType = 6;
    constexpr size_t fileStructure = 13;
    if (hex.size() % 2 != 0 || hex.size() / 2 <= fileStructure ||
        std::any_of(hex.begin(), hex.end(), [](char digit) { return DecodeNibble(digit) < 0; })) {
        return std::nullopt;
    }
    const auto at = [&](size_t index) {
        return (DecodeNibble(hex[index * 2]) << 4) | DecodeNibble(hex[index * 2 + 1]);
    };
    if (at(fileType) != 4 || at(fileStructure) != 0) { return std::nullopt; }
    const int size = (at(sizeHigh) << 8) | at(sizeLow);
    return size > 0 && size <= 255 ? std::make_optional(static_cast<uint16_t>(size)) : std::nullopt;
}

} // namespace

SimEfRecordsRuntime::SimEfRecordsRuntime(SimCardObservationRuntime &card, SimCardCommandTransport &transport, SimEfIoPort &io)
    : simCardObservationRuntime_(card), simCommandTransport_(transport), simCardIoPort_(io) {}

SimEfRecordsRuntime::Key SimEfRecordsRuntime::ApplicationKey(const SimSessionRef &session, SimEfField field)
{
    return {session.simApplication_.simSlot_, session.simApplication_.simApplicationKey_, field};
}

bool SimEfRecordsRuntime::IsCurrentLoad(const Scope &scope, const SimLoadToken &token) const
{
    return scope.simSession_ == token.simSession_ && scope.simInFlight_ && scope.simInFlight_->simMember_ == token.simMember_ &&
        scope.simGeneration_ == token.simRecordsGeneration_;
}

std::optional<SimRequestId> SimEfRecordsRuntime::Load(const SimSessionRef &session, SimEfField field)
{
    const auto *registration = FindField(field);
    if (!registration) { return std::nullopt; }
    const auto route = simCardIoPort_.ResolveEfRoute(session, field);
    if (!route || route->simResources_.empty() || route->simPath_.empty() || route->simRevision_ == 0) { return std::nullopt; }

    std::optional<SimLoadToken> token;
    std::optional<SimStepRef> step;
    if (!simCardObservationRuntime_.WithCurrentApplication(session, [&] {
        auto &scope = simScopes_.try_emplace(ApplicationKey(session, field), Scope {session}).first->second;
        if (!(scope.simSession_ == session)) { scope = Scope {session}; }
        if (scope.simInFlight_ || scope.simGeneration_ == std::numeric_limits<uint64_t>::max()) { return false; }
        step = simCommandTransport_.BeginLocalRequest(session);
        if (!step) { return false; }
        token.emplace(SimLoadToken {
            session, registration->simScope_, ++scope.simGeneration_, step->simRequest_.simValue_});
        scope.simLoading_.emplace(session, registration->simScope_, scope.simGeneration_);
        scope.simLoading_->AddMember({token->simMember_, std::nullopt, true, SimLoadAccess::Read, SimLoadMemberState::Pending});
        scope.simInFlight_ = token;
        return true;
    })) { return std::nullopt; }

    Submit(*step, *token, field, registration->simCommand_, *route, SimEfIoCommand::Code::GetResponse, GET_RESPONSE_BYTES);
    return step->simRequest_;
}

void SimEfRecordsRuntime::Submit(const SimStepRef &step, const SimLoadToken &token, SimEfField field, SimCardCommandKind kind,
    const SimEfIoRoute &route, SimEfIoCommand::Code code, uint16_t requestedBytes)
{
    const SimEfIoCommand command {code, static_cast<uint16_t>(field), route.simPath_, requestedBytes};
    simCommandTransport_.Submit({step, token.simSession_, route.simResources_, SimEffectRequirement::NoBusinessWrite, [this, &token, field] {
        const auto found = simScopes_.find(ApplicationKey(token.simSession_, field));
        return found != simScopes_.end() && IsCurrentLoad(found->second, token);
    }, kind},
    [&](const SimCardCommandTicket &ticket) { return simCardIoPort_.SubmitEfIo(ticket, route, command); },
    {{}, [this, step, token, field, kind, route, code, requestedBytes](const SimCardCommandEvidence &evidence,
        const SimCardCommandDelivery &delivery) {
        if (!delivery.simIsInitialResultDelivery_) {
            simCommandTransport_.CloseLocalRequest(step, delivery.simEffect_, delivery.simIsTransportSettled_);
            return true;
        }
        const auto *raw = std::get_if<std::string>(&evidence.simResponse_);
        const bool validResponse =
            delivery.simEffect_ == SimEffectKnowledge::ConfirmedApplied && evidence.simLegacyWaitSucceeded_ && raw;
        if (validResponse && code == SimEfIoCommand::Code::GetResponse) {
            const auto length = FileSize(*raw);
            const bool validLength = length && (field != SimEfField::Imsi || *length == IMSI_FILE_BYTES);
            const auto next = validLength ? simCommandTransport_.AdvanceLocalRequest(step) : std::nullopt;
            if (next) {
                Submit(*next, token, field, kind, route, SimEfIoCommand::Code::ReadBinary, *length);
                return true;
            }
        }

        std::optional<std::string> data;
        if (validResponse && code == SimEfIoCommand::Code::ReadBinary &&
            raw->size() == static_cast<size_t>(requestedBytes) * 2 &&
            std::all_of(raw->begin(), raw->end(),
                [](char value) { return DecodeNibble(value) >= 0; })) {
            data = *raw;
        }
        AcceptRead(token, field, data);
        simCommandTransport_.CloseLocalRequest(step, delivery.simEffect_, delivery.simIsTransportSettled_);
        return true;
    }});
}

void SimEfRecordsRuntime::AcceptRead(const SimLoadToken &token, SimEfField field, const std::optional<std::string> &raw)
{
    const auto commit = [&](const std::optional<Record> &record, std::optional<uint64_t> sequence) {
        const auto found = simScopes_.find(ApplicationKey(token.simSession_, field));
        if (found == simScopes_.end() || !IsCurrentLoad(found->second, token)) { return false; }
        auto &scope = found->second;
        if (!scope.simLoading_->TryConsumeRead(token, record.has_value())) { return false; }
        scope.simInFlight_.reset();
        if (record || field != SimEfField::Iccid) { scope.simAccepted_ = record; }
        if (sequence) { scope.simIdentityObservation_ = sequence; }
        return true;
    };
    if (field == SimEfField::Iccid && raw) {
        const auto records = DecodeIccid(*raw);
        if (TrustedIdentity(records)) {
            simCardObservationRuntime_.PublishRecordIdentity(token.simSession_, records.simFull_, records.simDecimal_, [&](bool accepted, auto sequence) {
                return commit(accepted ? std::make_optional(Record {records}) : std::nullopt, sequence);
            });
            return;
        }
    }
    std::optional<Record> record;
    if (raw && field == SimEfField::Gid1) {
        record = *raw;
    } else if (raw && field == SimEfField::Imsi) {
        if (auto digits = DecodeImsi(*raw)) { record = std::move(*digits); }
    }
    simCardObservationRuntime_.WithCurrentApplication(token.simSession_, [&] { return commit(record, std::nullopt); });
}

bool SimEfRecordsRuntime::Refresh(const SimSessionRef &session, SimEfField field)
{
    const auto invalidate = [&](std::optional<uint64_t> &sequence) {
        const auto found = simScopes_.find(ApplicationKey(session, field));
        if (found == simScopes_.end() || !(found->second.simSession_ == session)) { return false; }
        auto &scope = found->second;
        if (scope.simLoading_) { scope.simLoading_->InvalidateAffectedReadMembers(); }
        scope.simInFlight_.reset();
        scope.simAccepted_.reset();
        sequence = std::exchange(scope.simIdentityObservation_, std::nullopt);
        return true;
    };
    if (field == SimEfField::Iccid) { return simCardObservationRuntime_.RefreshRecordIdentity(session, invalidate); }
    return simCardObservationRuntime_.WithCurrentApplication(session, [&] {
        std::optional<uint64_t> unused;
        return invalidate(unused);
    });
}

std::optional<SimEfRecordsRuntime::Record> SimEfRecordsRuntime::Read(const SimSessionRef &session, SimEfField field)
{
    std::optional<Record> data;
    simCardObservationRuntime_.WithCurrentApplication(session, [&] {
        const auto found = simScopes_.find(ApplicationKey(session, field));
        if (found == simScopes_.end() || !(found->second.simSession_ == session)) { return false; }
        data = found->second.simAccepted_;
        return true;
    });
    return data;
}

std::optional<SimIccidRecords> SimEfRecordsRuntime::ReadIccid(const SimSessionRef &session)
{
    auto data = Read(session, SimEfField::Iccid);
    const auto *records = data ? std::get_if<SimIccidRecords>(&*data) : nullptr;
    return records ? std::make_optional(*records) : std::nullopt;
}

std::optional<std::string> SimEfRecordsRuntime::ReadGid1(const SimSessionRef &session)
{
    auto data = Read(session, SimEfField::Gid1);
    const auto *value = data ? std::get_if<std::string>(&*data) : nullptr;
    return value ? std::make_optional(*value) : std::nullopt;
}

std::optional<std::string> SimEfRecordsRuntime::ReadImsi(const SimSessionRef &session)
{
    auto data = Read(session, SimEfField::Imsi);
    const auto *value = data ? std::get_if<std::string>(&*data) : nullptr;
    return value ? std::make_optional(*value) : std::nullopt;
}

std::optional<std::string> SimEfRecordsRuntime::ReadImsiMcc(const SimSessionRef &session)
{
    const auto imsi = ReadImsi(session);
    if (!imsi || imsi->size() < 3) { return std::nullopt; }
    return imsi->substr(0, 3);
}

std::optional<std::string> SimEfRecordsRuntime::ReadImsiMnc(const SimSessionRef &session)
{
    const auto imsi = ReadImsi(session);
    // Two-digit MNC is the safe default; three-digit MNC length remains a
    // separate MCC/MNC table compatibility input.
    if (!imsi || imsi->size() < 5) { return std::nullopt; }
    return imsi->substr(3, 2);
}
} // namespace OHOS::Telephony::MultiSim
