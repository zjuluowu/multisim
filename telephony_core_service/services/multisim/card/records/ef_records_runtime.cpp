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

struct FieldRegistration {
    EfField field;
    const char *scope;
    CardCommandKind command;
};

constexpr FieldRegistration EF_FIELDS[] {
    {EfField::Iccid, "ICCID", CardCommandKind::ReadIccid},
    {EfField::Gid1, "GID1", CardCommandKind::ReadGid1},
    {EfField::Imsi, "IMSI", CardCommandKind::ReadImsi},
};

const FieldRegistration *FindField(EfField field)
{
    for (const auto &registered : EF_FIELDS) {
        if (registered.field == field) { return &registered; }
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

EfRecordsRuntime::EfRecordsRuntime(CardObservationRuntime &card, CardCommandTransport &transport, EfIoPort &io)
    : card_(card), transport_(transport), io_(io) {}

EfRecordsRuntime::Key EfRecordsRuntime::ApplicationKey(const SessionRef &session, EfField field)
{
    return {session.application.slot, session.application.applicationKey, field};
}

bool EfRecordsRuntime::IsCurrentLoad(const Scope &scope, const LoadToken &token) const
{
    return scope.session == token.session && scope.inFlight && scope.inFlight->member == token.member &&
        scope.generation == token.recordsGeneration;
}

std::optional<RequestId> EfRecordsRuntime::Load(const SessionRef &session, EfField field)
{
    const auto *registration = FindField(field);
    if (!registration) { return std::nullopt; }
    const auto route = io_.ResolveEfRoute(session, field);
    if (!route || route->resources.empty() || route->path.empty() || route->revision == 0) { return std::nullopt; }

    std::optional<LoadToken> token;
    std::optional<StepRef> step;
    if (!card_.WithCurrentApplication(session, [&] {
        auto &scope = scopes_.try_emplace(ApplicationKey(session, field), Scope {session}).first->second;
        if (!(scope.session == session)) { scope = Scope {session}; }
        if (scope.inFlight || scope.generation == std::numeric_limits<uint64_t>::max()) { return false; }
        step = transport_.BeginLocalRequest(session);
        if (!step) { return false; }
        token.emplace(LoadToken {session, registration->scope, ++scope.generation, step->request.value});
        scope.loading.emplace(session, registration->scope, scope.generation);
        scope.loading->AddMember({token->member, std::nullopt, true, LoadAccess::Read, LoadMemberState::Pending});
        scope.inFlight = token;
        return true;
    })) { return std::nullopt; }

    Submit(*step, *token, field, registration->command, *route, EfIoCommand::Code::GetResponse, GET_RESPONSE_BYTES);
    return step->request;
}

void EfRecordsRuntime::Submit(const StepRef &step, const LoadToken &token, EfField field, CardCommandKind kind,
    const EfIoRoute &route, EfIoCommand::Code code, uint16_t requestedBytes)
{
    const EfIoCommand command {code, static_cast<uint16_t>(field), route.path, requestedBytes};
    transport_.Submit({step, token.session, route.resources, EffectRequirement::NoBusinessWrite, [this, &token, field] {
        const auto found = scopes_.find(ApplicationKey(token.session, field));
        return found != scopes_.end() && IsCurrentLoad(found->second, token);
    }, kind},
    [&](const CardCommandTicket &ticket) { return io_.SubmitEfIo(ticket, route, command); },
    {{}, [this, step, token, field, kind, route, code, requestedBytes](const CardCommandEvidence &evidence,
        const CardCommandDelivery &delivery) {
        if (!delivery.isInitialResultDelivery) {
            transport_.CloseLocalRequest(step, delivery.effect, delivery.isTransportSettled);
            return true;
        }
        const auto *raw = std::get_if<std::string>(&evidence.response);
        const bool validResponse =
            delivery.effect == EffectKnowledge::ConfirmedApplied && evidence.legacyWaitSucceeded && raw;
        if (validResponse && code == EfIoCommand::Code::GetResponse) {
            const auto length = FileSize(*raw);
            const bool validLength = length && (field != EfField::Imsi || *length == IMSI_FILE_BYTES);
            const auto next = validLength ? transport_.AdvanceLocalRequest(step) : std::nullopt;
            if (next) {
                Submit(*next, token, field, kind, route, EfIoCommand::Code::ReadBinary, *length);
                return true;
            }
        }

        std::optional<std::string> data;
        if (validResponse && code == EfIoCommand::Code::ReadBinary &&
            raw->size() == static_cast<size_t>(requestedBytes) * 2 &&
            std::all_of(raw->begin(), raw->end(),
                [](char value) { return DecodeNibble(value) >= 0; })) {
            data = *raw;
        }
        AcceptRead(token, field, data);
        transport_.CloseLocalRequest(step, delivery.effect, delivery.isTransportSettled);
        return true;
    }});
}

void EfRecordsRuntime::AcceptRead(const LoadToken &token, EfField field, const std::optional<std::string> &raw)
{
    const auto commit = [&](const std::optional<Record> &record, std::optional<uint64_t> sequence) {
        const auto found = scopes_.find(ApplicationKey(token.session, field));
        if (found == scopes_.end() || !IsCurrentLoad(found->second, token)) { return false; }
        auto &scope = found->second;
        if (!scope.loading->TryConsumeRead(token, record.has_value())) { return false; }
        scope.inFlight.reset();
        if (record || field != EfField::Iccid) { scope.accepted = record; }
        if (sequence) { scope.identityObservation = sequence; }
        return true;
    };
    if (field == EfField::Iccid && raw) {
        const auto records = DecodeIccid(*raw);
        if (TrustedIdentity(records)) {
            card_.PublishRecordIdentity(token.session, records.full, records.decimal, [&](bool accepted, auto sequence) {
                return commit(accepted ? std::make_optional(Record {records}) : std::nullopt, sequence);
            });
            return;
        }
    }
    std::optional<Record> record;
    if (raw && field == EfField::Gid1) {
        record = *raw;
    } else if (raw && field == EfField::Imsi) {
        if (auto digits = DecodeImsi(*raw)) { record = std::move(*digits); }
    }
    card_.WithCurrentApplication(token.session, [&] { return commit(record, std::nullopt); });
}

bool EfRecordsRuntime::Refresh(const SessionRef &session, EfField field)
{
    const auto invalidate = [&](std::optional<uint64_t> &sequence) {
        const auto found = scopes_.find(ApplicationKey(session, field));
        if (found == scopes_.end() || !(found->second.session == session)) { return false; }
        auto &scope = found->second;
        if (scope.loading) { scope.loading->InvalidateAffectedReadMembers(); }
        scope.inFlight.reset();
        scope.accepted.reset();
        sequence = std::exchange(scope.identityObservation, std::nullopt);
        return true;
    };
    if (field == EfField::Iccid) { return card_.RefreshRecordIdentity(session, invalidate); }
    return card_.WithCurrentApplication(session, [&] {
        std::optional<uint64_t> unused;
        return invalidate(unused);
    });
}

std::optional<EfRecordsRuntime::Record> EfRecordsRuntime::Read(const SessionRef &session, EfField field)
{
    std::optional<Record> data;
    card_.WithCurrentApplication(session, [&] {
        const auto found = scopes_.find(ApplicationKey(session, field));
        if (found == scopes_.end() || !(found->second.session == session)) { return false; }
        data = found->second.accepted;
        return true;
    });
    return data;
}

std::optional<IccidRecords> EfRecordsRuntime::ReadIccid(const SessionRef &session)
{
    auto data = Read(session, EfField::Iccid);
    const auto *records = data ? std::get_if<IccidRecords>(&*data) : nullptr;
    return records ? std::make_optional(*records) : std::nullopt;
}

std::optional<std::string> EfRecordsRuntime::ReadGid1(const SessionRef &session)
{
    auto data = Read(session, EfField::Gid1);
    const auto *value = data ? std::get_if<std::string>(&*data) : nullptr;
    return value ? std::make_optional(*value) : std::nullopt;
}

std::optional<std::string> EfRecordsRuntime::ReadImsi(const SessionRef &session)
{
    auto data = Read(session, EfField::Imsi);
    const auto *value = data ? std::get_if<std::string>(&*data) : nullptr;
    return value ? std::make_optional(*value) : std::nullopt;
}

std::optional<std::string> EfRecordsRuntime::ReadImsiMcc(const SessionRef &session)
{
    const auto imsi = ReadImsi(session);
    if (!imsi || imsi->size() < 3) { return std::nullopt; }
    return imsi->substr(0, 3);
}

std::optional<std::string> EfRecordsRuntime::ReadImsiMnc(const SessionRef &session)
{
    const auto imsi = ReadImsi(session);
    // Two-digit MNC is the safe default; three-digit MNC length remains a
    // separate MCC/MNC table compatibility input.
    if (!imsi || imsi->size() < 5) { return std::nullopt; }
    return imsi->substr(3, 2);
}
} // namespace OHOS::Telephony::MultiSim
