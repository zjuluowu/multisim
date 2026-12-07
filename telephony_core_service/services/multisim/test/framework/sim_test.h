// SPDX-License-Identifier: Apache-2.0
#ifndef OHOS_TELEPHONY_MULTISIM_TEST_FRAMEWORK_SIM_TEST_H
#define OHOS_TELEPHONY_MULTISIM_TEST_FRAMEWORK_SIM_TEST_H
#include "internal/common/resource_catalog.h"
#include "internal/common/sim_types.h"
#include <gtest/gtest.h>
#include <memory>

namespace SimGuard
{
class StateProtocol;
class PrimaryProtocol;
/**
 * @brief Opaque card resource prepared for a business test.
 *
 * A Card identifies the controlled physical endpoint; it does not model a
 * persistent subscription, dense slot index, or Target binding.
 */
struct Card
{
    std::string simName_;
    CardKind simKind_;
    std::string simIccid_;

  private:
    friend class SimTest;
    friend class PrimaryProtocol;
    int simPhysicalSlot_;
    Card(std::string label, int endpoint, CardKind type, std::string identity)
        : simName_(std::move(label)), simKind_(type), simIccid_(std::move(identity)),
          simPhysicalSlot_(endpoint)
    {
    }
};
/**
 * @brief Fixture for ordinary Legacy/Target SIM business scenarios.
 *
 * The environment owns the backend resources and tears them down after each
 * test. Tests prepare cards through this API rather than reaching Host queues,
 * scheduler state, Provider mocks, or RIL implementation details.
 */
class SimTest : public testing::Test
{
  public:
    SimTest();
    ~SimTest() override;

  protected:
    void SetUp() override;
    void TearDown() override;
    Card AddCard(std::string name, CardKind kind, State state, Lock lock = Lock::None);
    int CardCapacity();
    Card ExistingCard(int physicalSlot = 0);
    void ExpectReadableCard(const Card &card);
    State ReadCardState(const Card &card);
    int ReadCapacity();
    bool ParameterBoundaryObserved();
    void Start();
    // Real Primary slice: bootstrap the requested loaded card, then call Core.
    void StartPrimary(const Card &card);
    int SelectPrimary(const Card &card);
    void ExpectPrimary(const Card &card, const std::string &persistedIdentity = "");
    void ExpectPrimaryChanged(const Card &card);
    void ExpectPrimaryResult(bool success);
    void ExpectPrimaryIdle();
    void ChangeCard(const Card &card, State state, Lock lock = Lock::None);
    UnlockResult UnlockPuk(const Card &card, const std::string &newPin, const std::string &puk);
    UnlockResult UnlockPin(const Card &card, const std::string &pin);
    void ExpectCardState(const Card &card, State state);
    void ExpectStateNotification(const Card &card, State state, Lock lock = Lock::None);

  private:
    Card AddCard(std::string name, int physicalSlot, CardKind kind, State state, Lock lock);
    friend class StateProtocol;
    friend class PrimaryProtocol;
    struct Environment;
    std::unique_ptr<Environment> simEnvironment_;
};
} // namespace SimGuard

#endif // OHOS_TELEPHONY_MULTISIM_TEST_FRAMEWORK_SIM_TEST_H
