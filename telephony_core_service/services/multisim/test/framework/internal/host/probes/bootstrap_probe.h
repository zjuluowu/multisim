#pragma once
#include <cstddef>
namespace SimHost {
struct BootstrapObservation {
    int simHasCardResult_;
    bool simHasCard_;
    int simStateResult_;
    int simState_;
    int simAccountsResult_;
    std::size_t simAccountsCount_;
};
BootstrapObservation ObserveBootstrap();
}
