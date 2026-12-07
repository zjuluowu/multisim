/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef SIM_TEST_ACCOUNT_RELOAD_SCENARIO_H
#define SIM_TEST_ACCOUNT_RELOAD_SCENARIO_H

#include <array>
#include <string>
#include <gtest/gtest.h>

namespace SimGuard {
/** @brief Selects the account view observed by a shared reload scenario. */
enum class ReloadView { Current, Historical };

inline constexpr int kCurrentAccount = 2;
inline constexpr int kHistoricalAccount = 1;
inline constexpr char kCurrentReloadIccid[] = "8900000000000000001";
inline constexpr char kHistoricalReloadIccid[] = "8900000000000000009";

/**
 * @brief Checks that independently refreshed views retain their own snapshots.
 *
 * Legacy and Target provide storage, reload, and read callbacks; the scenario
 * supplies the shared sequencing and stale-view Oracle.
 *
 * @param[in] setStorage Installs the current and historical Provider images.
 * @param[in] reload Reloads the requested account view.
 * @param[in] readName Reads a name by view and sparse subscription identity.
 */
template<class SetStorage, class Reload, class ReadName>
void ExerciseFreshAccountReload(SetStorage setStorage, Reload reload, ReadName readName)
{
    using V = ReloadView;
    setStorage(u"Current A", u"Historical A");
    ASSERT_TRUE(reload(V::Current));
    ASSERT_TRUE(reload(V::Historical));
    EXPECT_EQ(readName(V::Current, kCurrentAccount), u"Current A");
    EXPECT_TRUE(readName(V::Current, kHistoricalAccount).empty());
    EXPECT_EQ(readName(V::Historical, kCurrentAccount), u"Current A");
    EXPECT_EQ(readName(V::Historical, kHistoricalAccount), u"Historical A");

    setStorage(u"Current B", u"Historical B");
    ASSERT_TRUE(reload(V::Current));
    EXPECT_EQ(readName(V::Current, kCurrentAccount), u"Current B");
    EXPECT_EQ(readName(V::Historical, kCurrentAccount), u"Current A");
    EXPECT_EQ(readName(V::Historical, kHistoricalAccount), u"Historical A");

    ASSERT_TRUE(reload(V::Historical));
    EXPECT_EQ(readName(V::Historical, kCurrentAccount), u"Current B");
    EXPECT_EQ(readName(V::Historical, kHistoricalAccount), u"Historical B");
}
inline constexpr int kSparseCurrentAccount = 41;
inline constexpr int kSparseHistoricalAccount = 49;

/**
 * @brief Runs the sparse-identity reload Oracle shared by both backends.
 *
 * CD-04 distinguishes the observed Legacy behavior from the Target contract
 * through the caller-supplied historical-preservation expectation.
 *
 * @param[in] setStorage Installs sparse Provider rows.
 * @param[in] reload Reloads the requested account view.
 * @param[in] readName Reads a name by view and sparse identity.
 * @param[in] preservesHistorical Whether this backend promises historical rows.
 */
template<class SetStorage, class Reload, class ReadName>
void ExerciseSparseAccountReload(SetStorage setStorage, Reload reload, ReadName readName, bool preservesHistorical)
{
    using V = ReloadView;
    const auto verifyHistorical = [&](const std::u16string &current, const std::u16string &historical) {
        EXPECT_EQ(readName(V::Historical, kSparseCurrentAccount),
            preservesHistorical ? current : std::u16string {});
        EXPECT_EQ(readName(V::Historical, kSparseHistoricalAccount),
            preservesHistorical ? historical : std::u16string {});
        EXPECT_TRUE(readName(V::Historical, 42).empty());
    };
    setStorage(u"Current A", u"Historical A", false, true);
    ASSERT_TRUE(reload(V::Current));
    ASSERT_TRUE(reload(V::Historical));
    EXPECT_EQ(readName(V::Current, kSparseCurrentAccount), u"Current A");
    EXPECT_TRUE(readName(V::Current, kSparseHistoricalAccount).empty());
    EXPECT_TRUE(readName(V::Current, 42).empty());
    verifyHistorical(u"Current A", u"Historical A");

    setStorage(u"Current B", u"Historical B", true, true);
    ASSERT_TRUE(reload(V::Current));
    EXPECT_EQ(readName(V::Current, kSparseCurrentAccount), u"Current B");
    verifyHistorical(u"Current A", u"Historical A");
    ASSERT_TRUE(reload(V::Historical));
    verifyHistorical(u"Current B", u"Historical B");

    // Provider image after deleting row 49. Row 41 must keep its original ID.
    setStorage(u"Current C", u"", false, false);
    ASSERT_TRUE(reload(V::Historical));
    verifyHistorical(u"Current C", u"");
    EXPECT_EQ(readName(V::Current, kSparseCurrentAccount), u"Current B");
    ASSERT_TRUE(reload(V::Current));
    EXPECT_EQ(readName(V::Current, kSparseCurrentAccount), u"Current C");
}

/** @brief Sparse persisted account identity and its currently observed card placement. */
struct SparseCardPlacement {
    int simId;
    int simSlot_;
    const char *simIccid_;
    const char16_t *simName_;
};

/**
 * @brief Verifies that slot movement does not replace sparse account identity.
 *
 * Backend callbacks only control placement and reload; this scenario owns the
 * stable-ID Oracle and the expected absence of an unlisted dense row.
 *
 * @param[in] setPlacement Installs sparse card placements.
 * @param[in] reload Reloads the requested account view.
 * @param[in] readSlot Reads the slot projection for a sparse identity.
 * @param[in] readName Reads a projected name by view and sparse identity.
 * @param[in] preservesHistorical Whether this backend preserves historical names.
 */
template<class SetPlacement, class Reload, class ReadSlot, class ReadName>
void ExerciseSparseCardRebind(SetPlacement setPlacement, Reload reload, ReadSlot readSlot, ReadName readName,
    bool preservesHistorical)
{
    using V = ReloadView;
    const SparseCardPlacement first {kSparseCurrentAccount, 0, kCurrentReloadIccid, u"Card 41"};
    const SparseCardPlacement second {kSparseHistoricalAccount, 1, kHistoricalReloadIccid, u"Card 49"};
    const auto check = [&](const SparseCardPlacement &card) {
        EXPECT_EQ(readSlot(card.simId), card.simSlot_);
        EXPECT_EQ(readName(V::Current, card.simId), card.simName_);
        EXPECT_EQ(readName(V::Historical, card.simId), preservesHistorical ? card.simName_ : u"");
    };

    ASSERT_TRUE(setPlacement(std::array {first, second}));
    ASSERT_TRUE(reload(V::Current));
    ASSERT_TRUE(reload(V::Historical));
    check(first);
    check(second);

    auto movedFirst = first;
    auto movedSecond = second;
    movedFirst.simSlot_ = 1;
    movedSecond.simSlot_ = 0;
    ASSERT_TRUE(setPlacement(std::array {movedSecond, movedFirst}));
    ASSERT_TRUE(reload(V::Current));
    check(movedFirst);
    check(movedSecond);
    ASSERT_TRUE(reload(V::Historical));
    ASSERT_TRUE(reload(V::Current));
    check(movedFirst);
    check(movedSecond);
    EXPECT_EQ(readSlot(42), -1);
    EXPECT_TRUE(readName(V::Current, 42).empty());
    EXPECT_TRUE(readName(V::Historical, 42).empty());
}
} // namespace SimGuard

#endif // SIM_TEST_ACCOUNT_RELOAD_SCENARIO_H
