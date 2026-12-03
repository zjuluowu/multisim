/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#include <gtest/gtest.h>

#include "../../shared/imsi_records_scenario.h"
#include "ef_module_fixture.h"

namespace OHOS::Telephony::MultiSim::Test {
namespace {
using SimGuard::ExerciseImsiRecords;
using SimGuard::ImsiRecordsInput;
constexpr auto kFirstImsi = "080910102143658709";
constexpr auto kSecondImsi = "0801101021436587f9";
constexpr auto kShortImsi = "04011010f2ffffffff";

class ImsiRecordsTestFixture : public testing::Test {
protected:
    const std::shared_ptr<FakeEfIoPort> device = std::make_shared<FakeEfIoPort>(true);
    const EfModuleTestFixture fixture = MakeEfModule(device);
    const CoreSimModuleHandle module = fixture.module;

    void LoadAndReply(const SessionRef &session, const std::string &raw)
    {
        const auto first = device->commands.size();
        const auto load = module->LoadImsi(session);
        ASSERT_TRUE(load);
        ASSERT_EQ(device->commands.size(), first + 1);
        const auto [metadataTicket, metadataCommand] = device->commands[first];
        EXPECT_EQ(metadataTicket.session, session);
        EXPECT_EQ(metadataTicket.kind, CardCommandKind::ReadImsi);
        EXPECT_EQ(metadataTicket.step.request, *load);
        EXPECT_EQ(metadataCommand.fileId, 0x6f07);
        EXPECT_EQ(metadataCommand.path, session.application.applicationKey == "SIM" ? "3F007F20" : "3F007FFF");
        EXPECT_EQ(metadataCommand.code, EfIoCommand::Code::GetResponse);
        EXPECT_EQ(metadataCommand.size, 15);
        const auto metadata = device->Reply(first, kImsiMetadata);
        EXPECT_FALSE(module->AcceptIccidIoEvidence(metadata));
        EXPECT_FALSE(module->AcceptGid1IoEvidence(metadata));
        ASSERT_TRUE(module->AcceptImsiIoEvidence(metadata));

        ASSERT_EQ(device->commands.size(), first + 2);
        const auto [readTicket, readCommand] = device->commands[first + 1];
        EXPECT_EQ(readTicket.session, metadataTicket.session);
        EXPECT_EQ(readTicket.step.request, metadataTicket.step.request);
        EXPECT_FALSE(readTicket.step == metadataTicket.step);
        EXPECT_EQ(readTicket.kind, metadataTicket.kind);
        EXPECT_EQ(readCommand.fileId, metadataCommand.fileId);
        EXPECT_EQ(readCommand.path, metadataCommand.path);
        EXPECT_EQ(readCommand.code, EfIoCommand::Code::ReadBinary);
        EXPECT_EQ(readCommand.size, 9);
        const auto result = device->Reply(first + 1, raw);
        EXPECT_FALSE(module->AcceptIccidIoEvidence(result));
        EXPECT_FALSE(module->AcceptGid1IoEvidence(result));
        EXPECT_TRUE(module->AcceptImsiIoEvidence(result));
        EXPECT_FALSE(module->AcceptImsiIoEvidence(result));
    }

    void TearDown() override
    {
        EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::Drained);
    }
};

using AF2Imsi = ImsiRecordsTestFixture;

TEST_F(AF2Imsi, ImsiRecordsValueContract)
{
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(session);
    ExerciseImsiRecords([&](const ImsiRecordsInput &input) {
        LoadAndReply(*session, input.rawEf);
    }, [&] { return module->ReadImsiRecords(*session).value_or(""); });
    EXPECT_EQ(module->ReadImsiMcc(*session), "001");
    EXPECT_EQ(module->ReadImsiMnc(*session), "01");
    EXPECT_FALSE(module->ReadIccidRecords(*session));
    EXPECT_FALSE(module->FindBinding({1}));
    EXPECT_EQ(fixture.discoveryCalls(), (std::pair {0u, 0u}));
}

TEST_F(AF2Imsi, RejectsMalformedLengthsDigitsTypeParityAndPadding)
{
    const auto session = module->ObserveCardApplication({{1}, "SIM"}, 1);
    ASSERT_TRUE(session);
    LoadAndReply(*session, kSecondImsi);
    ASSERT_EQ(module->ReadImsiRecords(*session), "00101123456789");
    const auto metadata = device->commands.size();
    ASSERT_TRUE(module->LoadImsi(*session));
    ASSERT_TRUE(module->AcceptImsiIoEvidence(device->Reply(metadata, "000000080000040000000000000000")));
    EXPECT_EQ(device->commands.size(), metadata + 1);
    EXPECT_FALSE(module->ReadImsiRecords(*session));
    for (const auto *raw : {
        "0809101021436587",     // Truncated READ BINARY
        "080910102143658709FF", // Trailing byte
        "000910102143658709",   // Missing significant payload
        "090910102143658709",   // Significant length larger than the EF
        "080A10102143658709",   // Identity type is not IMSI
        "08A910102143658709",   // First digit is invalid BCD
        "0809F0102143658709",   // Padding inside digits
        "080110102143658709",   // Even length without filler
        "0809101021436587F9",   // Odd length with filler
        "04011010F2FF00FFFF",   // Non-filler after significant bytes
        "0809101021436587ZZ",   // Invalid transport representation
    }) {
        SCOPED_TRACE(raw);
        LoadAndReply(*session, raw);
        EXPECT_FALSE(module->ReadImsiRecords(*session));
    }
    LoadAndReply(*session, kShortImsi);
    EXPECT_EQ(module->ReadImsiRecords(*session), "001012");
    EXPECT_EQ(fixture.discoveryCalls(), (std::pair {0u, 0u}));
}

TEST_F(AF2Imsi, RefreshInvalidatesOnlyImsiAndRetainsOriginalInFlightResource)
{
    const auto session = module->ObserveCardApplication({{1}, "USIM"}, 1);
    const auto neighbour = module->ObserveCardApplication({{0}, "USIM"}, 1);
    ASSERT_TRUE(session && neighbour);
    ASSERT_TRUE(module->LoadIccid(*session));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(device->Reply(0, kIccidMetadata)));
    ASSERT_TRUE(module->AcceptIccidIoEvidence(device->Reply(1, kFirstRawIccid)));
    const auto binding = module->FindBinding({1});
    ASSERT_TRUE(binding);
    LoadAndReply(*session, kFirstImsi);
    ASSERT_EQ(module->ReadImsiRecords(*session), "001011234567890");

    ASSERT_TRUE(module->LoadImsi(*session));
    ASSERT_TRUE(module->AcceptImsiIoEvidence(device->Reply(4, kImsiMetadata)));
    ASSERT_TRUE(module->LoadGid1(*session));
    ASSERT_TRUE(module->AcceptGid1IoEvidence(device->Reply(6, kGid1Metadata)));
    ASSERT_TRUE(module->LoadImsi(*neighbour));
    ASSERT_TRUE(module->AcceptImsiIoEvidence(device->Reply(8, kImsiMetadata)));
    ASSERT_EQ(device->commands.size(), 10u);
    ASSERT_TRUE(module->RefreshImsi(*session));
    EXPECT_FALSE(module->ReadImsiRecords(*session));
    module->LoadImsi(*session);
    EXPECT_EQ(device->commands.size(), 10u);

    EXPECT_TRUE(module->AcceptGid1IoEvidence(device->Reply(7, "A0fe")));
    EXPECT_TRUE(module->AcceptImsiIoEvidence(device->Reply(9, kSecondImsi)));
    EXPECT_EQ(module->ReadGid1Records(*session), "A0fe");
    EXPECT_EQ(module->ReadImsiRecords(*neighbour), "00101123456789");
    const auto obsolete = device->Reply(5, kFirstImsi);
    EXPECT_TRUE(module->AcceptImsiIoEvidence(obsolete));
    EXPECT_FALSE(module->ReadImsiRecords(*session));
    LoadAndReply(*session, kShortImsi);
    EXPECT_FALSE(module->AcceptImsiIoEvidence(obsolete));
    EXPECT_EQ(module->ReadImsiRecords(*session), "001012");
    const auto currentBinding = module->FindBinding({1});
    ASSERT_TRUE(currentBinding);
    EXPECT_EQ(currentBinding->subscription, binding->subscription);
    EXPECT_EQ(currentBinding->bindingRevision, binding->bindingRevision);
    const auto iccid = module->ReadIccidRecords(*session);
    ASSERT_TRUE(iccid);
    EXPECT_EQ(iccid->decimal, "8900000000000000001");
    EXPECT_EQ(fixture.discoveryCalls(), (std::pair {1u, 1u}));
}

TEST_F(AF2Imsi, ReplacementAndStopKeepTransportEvidenceOnOriginalSession)
{
    const auto original = module->ObserveCardApplication({{1}, "USIM"}, 1);
    ASSERT_TRUE(original);
    ASSERT_TRUE(module->LoadImsi(*original));
    ASSERT_TRUE(module->AcceptImsiIoEvidence(device->Reply(0, kImsiMetadata)));
    const auto replacement = module->ObserveCardApplication({{1}, "USIM"}, 2);
    ASSERT_TRUE(replacement);
    EXPECT_FALSE(*replacement == *original);
    EXPECT_FALSE(module->ReadImsiRecords(*original));
    EXPECT_FALSE(module->RefreshImsi(*original));

    auto old = device->Reply(1, kFirstImsi);
    old.commandEnded = false;
    old.resourceReusable = false;
    ASSERT_TRUE(module->AcceptImsiIoEvidence(old));
    EXPECT_FALSE(module->ReadImsiRecords(*replacement));
    EXPECT_EQ(module->StopAcceptingAndDrain(), SimModule::DrainResult::DeviceEffectsUnresolved);
    EXPECT_FALSE(module->LoadImsi(*replacement));
    auto recovered = device->Reply(1, kFirstImsi);
    EXPECT_FALSE(module->AcceptImsiIoEvidence(recovered));
    recovered.currentStateVerified = true;
    EXPECT_TRUE(module->AcceptImsiIoEvidence(recovered));
    EXPECT_FALSE(module->AcceptImsiIoEvidence(recovered));
    EXPECT_EQ(fixture.discoveryCalls(), (std::pair {0u, 0u}));
}
} // namespace
} // namespace OHOS::Telephony::MultiSim::Test
