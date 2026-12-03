/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef OHOS_TELEPHONY_MULTISIM_TEST_EF_MODULE_FIXTURE_H
#define OHOS_TELEPHONY_MULTISIM_TEST_EF_MODULE_FIXTURE_H

#include <algorithm>
#include <functional>
#include "infrastructure/assembly/sim_module.h"

namespace OHOS::Telephony::MultiSim::Test {

constexpr auto kIccidMetadata = "0000000A0000040000000000000000";
constexpr auto kFirstRawIccid = "980000000000000000F1";
constexpr auto kGid1Metadata = "000000020000040000000000000000";
constexpr auto kImsiMetadata = "000000090000040000000000000000";

class FakeEfIoPort final : public EfIoPort {
public:
    explicit FakeEfIoPort(bool withGid1 = false) : withGid1_(withGid1) {}

    std::vector<ResourceKey> InitialResources() const override
    {
        std::vector<ResourceKey> keys {{"primary-shared"}, {"other-card-ef"}};
        if (withGid1_) { keys.push_back({"same-card-gid1"}); }
        return keys;
    }

    std::optional<EfIoRoute> ResolveEfRoute(const SessionRef &session, EfField field) override
    {
        if (field == EfField::Gid1) {
            if (!withGid1_) { return std::nullopt; }
            const char *path = session.application.applicationKey == "SIM" ? "3F007F20" : "3F007FFF";
            return EfIoRoute {{{"same-card-gid1"}}, path, routeRevision};
        }
        const char *domain = session.application.slot == SlotId {0} ? "other-card-ef" : "primary-shared";
        if (field == EfField::Imsi) {
            const char *path = session.application.applicationKey == "SIM" ? "3F007F20" : "3F007FFF";
            return EfIoRoute {{{domain}}, path, routeRevision};
        }
        if (field == EfField::Iccid) { return EfIoRoute {{{domain}}, "3F00", routeRevision}; }
        return std::nullopt;
    }

    bool SubmitEfIo(const CardCommandTicket &ticket, const EfIoRoute &route, const EfIoCommand &command) override
    {
        const auto current = ResolveEfRoute(ticket.session, static_cast<EfField>(command.fileId));
        if (!current || current->revision != route.revision || current->path != route.path ||
            command.path != route.path ||
            !std::equal(current->resources.begin(), current->resources.end(), route.resources.begin(),
                route.resources.end(), [](const auto &left, const auto &right) {
                    return left.verifiedPhysicalDomain == right.verifiedPhysicalDomain;
                })) {
            return false;
        }
        commands.emplace_back(ticket, command);
        if (replyInline) {
            auto reply = Reply(commands.size() - 1,
                command.code == EfIoCommand::Code::GetResponse ? kIccidMetadata : kFirstRawIccid);
            replyInline(reply);
        }
        return handoffAccepted;
    }

    bool handoffAccepted {true};
    uint64_t routeRevision {1};
    CardCommandEvidence Reply(size_t index, const std::string &hex) const
    {
        return {commands.at(index).first, EffectKnowledge::ConfirmedApplied, true, true, true, false, hex};
    }

    std::vector<std::pair<CardCommandTicket, EfIoCommand>> commands;
    std::function<void(const CardCommandEvidence &)> replyInline;
private:
    bool withGid1_;
};

struct EfModuleTestFixture {
    CoreSimModuleHandle module;
    // ICCID can reach discovery; independent Records fields cannot.
    std::function<std::pair<unsigned, unsigned>()> discoveryCalls;
};

EfModuleTestFixture MakeEfModule(const std::shared_ptr<EfIoPort> &device);
} // namespace OHOS::Telephony::MultiSim::Test
#endif
