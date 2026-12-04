#include "bootstrap_probe.h"
#include "sim_manager.h"
namespace SimHost {
BootstrapObservation ObserveBootstrap()
{
    OHOS::Telephony::SimManager production(nullptr);
    OHOS::Telephony::ISimManager &component = production;
    BootstrapObservation result{};
    result.simHasCard_ = true;
    result.simHasCardResult_ = component.HasSimCard(0, result.simHasCard_);
    auto state = OHOS::Telephony::SimState::SIM_STATE_UNKNOWN;
    result.simStateResult_ = component.GetSimState(0, state);
    result.simState_ = static_cast<int>(state);
    std::vector<OHOS::Telephony::IccAccountInfo> accounts;
    result.simAccountsResult_ = component.GetActiveSimAccountInfoList(false, accounts);
    result.simAccountsCount_ = accounts.size();
    return result;
}
}
