// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
namespace SimGuard
{
/** @brief Physical or logical form of test equipment, independent of SIM identity. */
enum class ResourceForm
{
    Removable,
    EmbeddedProfile,
    Virtual
};
/** @brief Location attributes used to allocate a declared test resource. */
struct ResourceLocation
{
    ResourceForm simForm_;
    std::optional<int> simPhysicalSlot_;
    std::optional<int> simPort_;
    std::string simProfile_;
    std::optional<int> simModem_;
    std::string simVirtualEndpoint_{};
};
/** @brief Named test resource and its equipment-level location. */
struct TestResource
{
    std::string simName_;
    ResourceLocation simLocation_;
};
/**
 * @brief Catalog of declared test equipment, not production SIM identities.
 *
 * Resource cardinality is independent of the selected Legacy/product capability.
 */
class ResourceCatalog
{
  public:
    void Declare(std::string name, ResourceLocation location)
    {
        if (name.empty())
            throw std::invalid_argument("Empty resource name");
        for (const auto &resource : simResourceBarrier_)
            if (resource.simName_ == name)
                throw std::invalid_argument("Duplicate resource name");
        simResourceBarrier_.push_back({std::move(name), std::move(location)});
    }
    const TestResource &At(const std::string &name) const
    {
        for (const auto &resource : simResourceBarrier_)
            if (resource.simName_ == name)
                return resource;
        throw std::out_of_range("Unknown test resource");
    }
    size_t Size() const { return simResourceBarrier_.size(); }

  private:
    std::vector<TestResource> simResourceBarrier_;
};
} // namespace SimGuard
