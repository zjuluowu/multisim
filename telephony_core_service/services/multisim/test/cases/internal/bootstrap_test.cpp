#include <gtest/gtest.h>
#include "bootstrap_probe.h"
TEST(SimCharacterization, BeforeInitialization)
{
    RecordProperty("case_id", "SIM-CHAR-001");
    RecordProperty("level", "C");
    RecordProperty("oracle_id", "O-Q11,O-H01,O-H02");
    RecordProperty("synthetic_only", "true");
    RecordProperty("initialization", "NOT_CALLED");
    RecordProperty("card_state_input", "NOT_ESTABLISHED");
    const auto observed = SimHost::ObserveBootstrap();
    RecordProperty("has_card_return", observed.simHasCardResult_);
    RecordProperty("has_card_output", observed.simHasCard_ ? "true" : "false");
    RecordProperty("state_return", observed.simStateResult_);
    RecordProperty("state_output", observed.simState_);
    RecordProperty("accounts_return", observed.simAccountsResult_);
    RecordProperty("accounts_count", static_cast<int>(observed.simAccountsCount_));
    // Capture current public observations only; no unconfirmed business assertions.
}
