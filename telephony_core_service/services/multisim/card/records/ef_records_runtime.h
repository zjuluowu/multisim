/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef OHOS_TELEPHONY_MULTISIM_EF_RECORDS_RUNTIME_H
#define OHOS_TELEPHONY_MULTISIM_EF_RECORDS_RUNTIME_H

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <variant>
#include <vector>
#include "card/records/iccid_records_runtime.h"
#include "card/records/load_session.h"
#include "card/runtime/card_command_transport.h"

namespace OHOS::Telephony::MultiSim {
enum class SimEfField : uint16_t { Iccid = 0x2fe2, Gid1 = 0x6f3e, Imsi = 0x6f07 };

struct SimEfIoRoute {
    std::vector<SimResourceKey> simResources_;
    std::string simPath_;
    uint64_t simRevision_;
};
struct SimEfIoCommand {
    enum class Code { GetResponse, ReadBinary };
    Code simCode_;
    uint16_t simFileId_;
    std::string simPath_;
    uint16_t simRequestedBytes_;
};
class SimEfIoPort {
public:
    virtual ~SimEfIoPort() = default;
    virtual std::vector<SimResourceKey> InitialResources() const = 0;
    virtual std::optional<SimEfIoRoute> ResolveEfRoute(const SimSessionRef &session, SimEfField field) = 0;
    // Compare the original application and route at irreversible transport admission.
    // False proves the original command did not enter transport.
    virtual bool SubmitEfIo(const SimCardCommandTicket &ticket, const SimEfIoRoute &route, const SimEfIoCommand &command) = 0;
};

class SimEfRecordsRuntime final {
public:
    SimEfRecordsRuntime(SimCardObservationRuntime &card, SimCardCommandTransport &transport, SimEfIoPort &io);
    std::optional<SimRequestId> Load(const SimSessionRef &session, SimEfField field);
    bool Refresh(const SimSessionRef &session, SimEfField field);
    std::optional<SimIccidRecords> ReadIccid(const SimSessionRef &session);
    std::optional<std::string> ReadGid1(const SimSessionRef &session);
    std::optional<std::string> ReadImsi(const SimSessionRef &session);
    std::optional<std::string> ReadImsiMcc(const SimSessionRef &session);
    std::optional<std::string> ReadImsiMnc(const SimSessionRef &session);
private:
    using Record = std::variant<SimIccidRecords, std::string>;
    struct Scope {
        SimSessionRef simSession_;
        uint64_t simGeneration_ {0};
        std::optional<SimLoadSession> simLoading_ {};
        std::optional<SimLoadToken> simInFlight_ {};
        std::optional<Record> simAccepted_ {};
        std::optional<uint64_t> simIdentityObservation_ {};
    };
    using Key = std::tuple<SimSlotId, std::string, SimEfField>;
    static Key ApplicationKey(const SimSessionRef &session, SimEfField field);
    bool IsCurrentLoad(const Scope &scope, const SimLoadToken &token) const;
    void Submit(const SimStepRef &step, const SimLoadToken &token, SimEfField field, SimCardCommandKind kind,
        const SimEfIoRoute &route, SimEfIoCommand::Code code, uint16_t requestedBytes);
    void AcceptRead(const SimLoadToken &token, SimEfField field, const std::optional<std::string> &raw);
    std::optional<Record> Read(const SimSessionRef &session, SimEfField field);

    SimCardObservationRuntime &simCardObservationRuntime_;
    SimCardCommandTransport &simCommandTransport_;
    SimEfIoPort &simCardIoPort_;
    // Scope generation and the accepted field are guarded by the application's commit domain.
    std::map<Key, Scope> simScopes_;
};
} // namespace OHOS::Telephony::MultiSim
#endif
