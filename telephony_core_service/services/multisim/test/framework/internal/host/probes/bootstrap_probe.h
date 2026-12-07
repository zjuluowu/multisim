#pragma once
#include <cstddef>
namespace SimHost {
/** @brief Read-only observations from an uninitialized Legacy bootstrap entry. */
struct BootstrapObservation {
    int simHasCardResult_;
    bool simHasCard_;
    int simStateResult_;
    int simState_;
    int simAccountsResult_;
    std::size_t simAccountsCount_;
};
/**
 * @brief Executes the uninitialized read-only bootstrap probe.
 *
 * @return Public bootstrap observations; no initialization is performed.
 */
BootstrapObservation ObserveBootstrap();
}
