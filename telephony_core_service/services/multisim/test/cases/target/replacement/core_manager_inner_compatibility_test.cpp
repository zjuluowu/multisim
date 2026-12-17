// SPDX-License-Identifier: Apache-2.0
/** @file Compares the original CMI delegation contract and isolates its call-entry cost. */

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <new>
#include <thread>
#include <vector>

#include "core_manager_inner.h"
#include "../../../framework/internal/host/replacement/unmigrated_sim_manager.h"
#include "telephony_errors.h"

#if (defined(__has_feature) && (__has_feature(address_sanitizer) || __has_feature(thread_sanitizer))) || \
    defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
#define CMI_DISABLE_ALLOCATION_TRACKING
#endif

namespace {
std::atomic<bool> trackAllocations {false};
std::atomic<uint64_t> trackedAllocations {0};

#ifdef CMI_DISABLE_ALLOCATION_TRACKING
constexpr bool ALLOCATION_TRACKING_SUPPORTED = false;
#else
constexpr bool ALLOCATION_TRACKING_SUPPORTED = true;
#endif
}

#ifndef CMI_DISABLE_ALLOCATION_TRACKING
void *operator new(std::size_t size)
{
    if (trackAllocations.load(std::memory_order_relaxed)) {
        trackedAllocations.fetch_add(1, std::memory_order_relaxed);
    }
    void *memory = std::malloc(size == 0 ? 1 : size);
    if (memory != nullptr) {
        return memory;
    }
    throw std::bad_alloc();
}

void *operator new[](std::size_t size)
{
    return ::operator new(size);
}

void operator delete(void *memory) noexcept
{
    std::free(memory);
}

void operator delete[](void *memory) noexcept
{
    std::free(memory);
}

void operator delete(void *memory, std::size_t) noexcept
{
    std::free(memory);
}

void operator delete[](void *memory, std::size_t) noexcept
{
    std::free(memory);
}
#endif

namespace OHOS::Telephony::MultiSim::Test {
namespace {
constexpr int32_t INITIAL_OUTPUT = 907;

/** @brief Exposes exact CMI delegation observations without reproducing SIM business state. */
class RecordingCmiQueryManager final : public UnmigratedSimManager {
public:
    /**
     * @brief Creates one deterministic Manager result/source identity.
     * @param[in] result Return value supplied to the CMI caller.
     * @param[in] value Output value written for accepted slots.
     * @param[in] rejected Invalid-slot cutoff that preserves the output.
     */
    explicit RecordingCmiQueryManager(int32_t result, int32_t value, int32_t rejected = 2)
        : simResult_(result), simValue_(value), simRejectedSlot_(rejected) {}

    /** @brief Records the real consumer delegation while preserving the configured out contract. */
    int32_t QueryImsSwitch(int32_t slotId, int32_t &preference) override
    {
        if (slotId >= 0 && slotId < simRejectedSlot_) {
            preference = simValue_;
        }
        return slotId < 0 || slotId >= simRejectedSlot_ ?
            TELEPHONY_ERR_ARGUMENT_INVALID : simResult_;
    }

private:
    int32_t simResult_;
    int32_t simValue_;
    int32_t simRejectedSlot_;
};

uint64_t ReadIterations()
{
    const char *configured = std::getenv("SIM_CMI_BENCH_ITERATIONS");
    return configured == nullptr ? 10000 : std::max<uint64_t>(100, std::strtoull(configured, nullptr, 10));
}

struct CmiLatencyTestRecord {
    double simMedianNs_;
    double simP95Ns_;
};

CmiLatencyTestRecord Summarize(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    const auto medianIndex = values.size() / 2;
    const auto p95Index = (values.size() * 95 + 99) / 100 - 1;
    return {values[medianIndex], values[p95Index]};
}

// SIM_TEST_FLOW_BEGIN
// id: CoreManagerInnerCompatibility.PreservesDefaultDelegationAndReadiness
// business: Default Legacy CMI OnInit and IMS delegation compatibility
// preconditions: Real CoreManagerInner singleton with deterministic Manager substitutes
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::QueryImsSwitch
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::QueryImsSwitch → ISimManager::QueryImsSwitch
// test_doubles: deterministic ISimManager Query-only substitute
// assertions: Null OnInit readiness remains true; missing Manager error/out, normal delegation, replacement and null publication remain unchanged
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::QueryImsSwitch | ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::OnInit
// coverage_boundary: Linux direct production CMI entry; real Legacy Provider/Owner compatibility remains in the IMS replacement and full Admission suites
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(CoreManagerInnerCompatibility, PreservesDefaultDelegationAndReadiness)
{
    auto &consumer = CoreManagerInner::GetInstance();
    consumer.OnInit(nullptr, nullptr, nullptr);
    EXPECT_TRUE(consumer.IsInitFinished());
    int32_t preference = INITIAL_OUTPUT;
    EXPECT_EQ(consumer.QueryImsSwitch(1, preference), TELEPHONY_ERROR);
    EXPECT_EQ(preference, INITIAL_OUTPUT);

    auto first = std::make_shared<RecordingCmiQueryManager>(TELEPHONY_ERR_SUCCESS, 17);
    consumer.OnInit(nullptr, first, nullptr);
    EXPECT_TRUE(consumer.IsInitFinished());
    EXPECT_EQ(consumer.QueryImsSwitch(1, preference), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(preference, 17);
    preference = INITIAL_OUTPUT;
    EXPECT_EQ(consumer.QueryImsSwitch(-1, preference), TELEPHONY_ERR_ARGUMENT_INVALID);
    EXPECT_EQ(preference, INITIAL_OUTPUT);

    auto second = std::make_shared<RecordingCmiQueryManager>(TELEPHONY_ERR_SUCCESS, 23);
    consumer.OnInit(nullptr, second, nullptr);
    EXPECT_EQ(consumer.QueryImsSwitch(1, preference), TELEPHONY_ERR_SUCCESS);
    EXPECT_EQ(preference, 23);

    consumer.OnInit(nullptr, nullptr, nullptr);
    EXPECT_TRUE(consumer.IsInitFinished());
    preference = INITIAL_OUTPUT;
    EXPECT_EQ(consumer.QueryImsSwitch(1, preference), TELEPHONY_ERROR);
    EXPECT_EQ(preference, INITIAL_OUTPUT);
}

// SIM_TEST_FLOW_BEGIN
// id: CoreManagerInnerCompatibility.IsolatedQueryPerformance
// business: CMI IMS consumer latency, allocation and multithread throughput
// preconditions: Real CMI function and deterministic Query-only Manager; no Provider, RIL or persistence cost
// level: service_integration
// entry_type: direct_service
// production_entry: CoreManagerInner::QueryImsSwitch
// production_source: ../../frameworks/native/src/core_manager_inner.cpp
// call_chain: CoreManagerInner::QueryImsSwitch → ISimManager::QueryImsSwitch
// test_doubles: allocation-free deterministic ISimManager Query substitute
// assertions: Zero Query-path allocations after warm-up; stable result/out; batch median/P95 and four-thread throughput recorded
// breakpoints: ../../frameworks/native/src/core_manager_inner.cpp#CoreManagerInner::QueryImsSwitch
// coverage_boundary: Host CMI microbenchmark, not OpenHarmony product performance
// binary_target: sim_test_replacement_target_host
// SIM_TEST_FLOW_END
TEST(CoreManagerInnerCompatibility, IsolatedQueryPerformance)
{
    auto &consumer = CoreManagerInner::GetInstance();
    consumer.OnInit(nullptr,
        std::make_shared<RecordingCmiQueryManager>(TELEPHONY_ERR_SUCCESS, 31), nullptr);
    const uint64_t iterations = ReadIterations();
    int32_t preference = INITIAL_OUTPUT;
    for (uint64_t index = 0; index < iterations / 10; ++index) {
        ASSERT_EQ(consumer.QueryImsSwitch(1, preference), TELEPHONY_ERR_SUCCESS);
    }

    constexpr uint64_t BATCHES = 200;
    const uint64_t callsPerBatch = std::max<uint64_t>(100, iterations / BATCHES);
    std::vector<double> samples;
    samples.reserve(BATCHES);
    trackedAllocations.store(0, std::memory_order_relaxed);
    trackAllocations.store(true, std::memory_order_relaxed);
    for (uint64_t batch = 0; batch < BATCHES; ++batch) {
        const auto start = std::chrono::steady_clock::now();
        for (uint64_t call = 0; call < callsPerBatch; ++call) {
            if (consumer.QueryImsSwitch(1, preference) != TELEPHONY_ERR_SUCCESS) {
                trackAllocations.store(false, std::memory_order_relaxed);
                FAIL() << "Benchmark query returned an unexpected result";
            }
        }
        const auto elapsed = std::chrono::steady_clock::now() - start;
        samples.push_back(std::chrono::duration<double, std::nano>(elapsed).count() / callsPerBatch);
    }
    trackAllocations.store(false, std::memory_order_relaxed);
    const auto latency = Summarize(samples);
    const auto allocations = trackedAllocations.load(std::memory_order_relaxed);
    if constexpr (ALLOCATION_TRACKING_SUPPORTED) {
        EXPECT_EQ(allocations, 0u);
    }
    EXPECT_EQ(preference, 31);

    constexpr unsigned THREADS = 4;
    const uint64_t callsPerThread = std::max<uint64_t>(1000, iterations / THREADS);
    std::atomic<unsigned> ready {0};
    std::atomic<bool> start {false};
    std::vector<std::thread> workers;
    const auto parallelStart = std::chrono::steady_clock::now();
    for (unsigned thread = 0; thread < THREADS; ++thread) {
        workers.emplace_back([&consumer, &ready, &start, callsPerThread] {
            int32_t output = INITIAL_OUTPUT;
            ready.fetch_add(1, std::memory_order_release);
            while (!start.load(std::memory_order_acquire)) {
                std::this_thread::yield();
            }
            for (uint64_t call = 0; call < callsPerThread; ++call) {
                if (consumer.QueryImsSwitch(1, output) != TELEPHONY_ERR_SUCCESS) {
                    std::abort();
                }
            }
        });
    }
    while (ready.load(std::memory_order_acquire) != THREADS) {
        std::this_thread::yield();
    }
    start.store(true, std::memory_order_release);
    for (auto &worker : workers) {
        worker.join();
    }
    const auto parallelElapsed = std::chrono::steady_clock::now() - parallelStart;
    const double throughput = static_cast<double>(THREADS * callsPerThread) /
        std::chrono::duration<double>(parallelElapsed).count();

    RecordProperty("cmi_query_iterations", std::to_string(iterations));
    RecordProperty("cmi_query_median_ns", std::to_string(latency.simMedianNs_));
    RecordProperty("cmi_query_p95_ns", std::to_string(latency.simP95Ns_));
    RecordProperty("cmi_query_allocations", std::to_string(allocations));
    RecordProperty("cmi_query_allocation_tracking",
        ALLOCATION_TRACKING_SUPPORTED ? "PASS" : "NOT_RUN_SANITIZER");
    RecordProperty("cmi_query_threads", std::to_string(THREADS));
    RecordProperty("cmi_query_throughput_qps", std::to_string(throughput));
    std::cout << "CMI_QUERY_PERF median_ns=" << latency.simMedianNs_
              << " p95_ns=" << latency.simP95Ns_
              << " allocations=" << allocations
              << " throughput_qps=" << throughput << '\n';
    consumer.OnInit(nullptr, nullptr, nullptr);
}
}
}
