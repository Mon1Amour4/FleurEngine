#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <unordered_map>

// Reflection reports what a shader declares — set, binding, type, count, stages. It cannot
// report descriptor binding flags, because those are not in the SPIR-V: UPDATE_AFTER_BIND,
// PARTIALLY_BOUND and friends are a renderer decision about lifetime and pool policy. This
// is where that decision is made, and it is passed into the pipeline layout alongside the
// reflection.
namespace vk
{
struct FVkDescriptorPolicy
{
    // Keyed by Key(set, binding).
    std::unordered_map<uint64_t, VkDescriptorBindingFlags> bindingOverrides;

    // What a binding no rule mentions gets. An array binding is the bindless case: its
    // descriptors are rewritten while the set may still be bound, so it needs update-after-
    // bind. This is what the backend did before the policy existed; clear it to make every
    // flag explicit instead.
    bool arrayDefaultsToUpdateAfterBind{true};

    // Two call sites naming the same shader modules share one program, layout included.
    // Comparing the policies is how the second one finds out it would have asked for
    // different flags than the layout it is about to get.
    bool operator==(const FVkDescriptorPolicy&) const = default;

    static constexpr uint64_t Key(uint32_t set, uint32_t binding)
    {
        return (static_cast<uint64_t>(set) << 32) | binding;
    }

    void SetBindingFlags(uint32_t set, uint32_t binding, VkDescriptorBindingFlags flags)
    {
        bindingOverrides[Key(set, binding)] = flags;
    }

    // descriptorCount only matters for the array fallback. What comes back is what the
    // policy asks for — the pipeline layout still drops flags the device was not created
    // with, since asking for one is not the same as having it.
    VkDescriptorBindingFlags Resolve(uint32_t set, uint32_t binding, uint32_t descriptorCount) const
    {
        if (const auto it = bindingOverrides.find(Key(set, binding)); it != bindingOverrides.end())
            return it->second;

        if (arrayDefaultsToUpdateAfterBind && descriptorCount > 1)
            return VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT;

        return 0;
    }
};
}  // namespace vk
