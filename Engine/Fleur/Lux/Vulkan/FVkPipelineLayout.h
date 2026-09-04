#pragma once

#include <vulkan/vulkan.h>

#include <span>
#include <vector>

#include "FVkDescriptorPolicy.h"
#include "FVkDevice.h"
#include "FVkShaderReflection.h"

class FVkPipelineLayout
{
public:
    FVkPipelineLayout() = default;
    ~FVkPipelineLayout();

    FVkPipelineLayout(const FVkPipelineLayout&) = delete;
    FVkPipelineLayout& operator=(const FVkPipelineLayout&) = delete;

    // Builds the set layouts from the shader's reflection. `policy` decides the binding
    // flags — reflection cannot, they are not in the SPIR-V. `capabilities` then drops the
    // ones the device was not created with.
    void Init(VkDevice device, const vk::FVkShaderReflection& reflection, const FVkDescriptorCapabilities& capabilities,
              const vk::FVkDescriptorPolicy& policy = {});
    void Destroy();

    VkPipelineLayout Get() const
    {
        return m_PipelineLayout;
    }

    VkDescriptorSetLayout GetSetLayout(uint32_t set) const
    {
        return set < m_SetLayouts.size() ? m_SetLayouts[set] : VK_NULL_HANDLE;
    }

    const std::vector<VkDescriptorSetLayout>& GetSetLayouts() const
    {
        return m_SetLayouts;
    }

    // The flags the set layout was actually created with, after the policy was filtered
    // against the device.
    VkDescriptorSetLayoutCreateFlags GetSetLayoutFlags(uint32_t set) const
    {
        return set < m_SetLayoutFlags.size() ? m_SetLayoutFlags[set] : VkDescriptorSetLayoutCreateFlags{0};
    }

    // Per binding of the set, ordered by binding number ascending — the same order the
    // layout was created in, not indexed by binding number.
    std::span<const VkDescriptorBindingFlags> GetBindingFlags(uint32_t set) const
    {
        return set < m_BindingFlags.size() ? std::span<const VkDescriptorBindingFlags>(m_BindingFlags[set]) : std::span<const VkDescriptorBindingFlags>{};
    }

    // What a pool must be created with to allocate this set: update-after-bind on the layout
    // forces the matching pool flag. Derive it from here rather than repeating the decision
    // at the pool's call site, where it silently goes stale.
    VkDescriptorPoolCreateFlags GetPoolCreateFlags(uint32_t set) const
    {
        return (GetSetLayoutFlags(set) & VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT) != 0
                   ? VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT
                   : VkDescriptorPoolCreateFlags{0};
    }

private:
    static std::vector<VkPushConstantRange> NormalizePushConstants(const std::vector<VkPushConstantRange>& ranges);
    VkDescriptorSetLayout CreateDescriptorSetLayout(const std::vector<VkDescriptorSetLayoutBinding>& bindings,
                                                    const std::vector<VkDescriptorBindingFlags>& bindingFlags,
                                                    VkDescriptorSetLayoutCreateFlags layoutFlags) const;

    VkDevice m_Device{VK_NULL_HANDLE};
    VkPipelineLayout m_PipelineLayout{VK_NULL_HANDLE};
    std::vector<VkDescriptorSetLayout> m_SetLayouts;

    // Parallel to m_SetLayouts, kept so the pool that allocates a set can be given flags
    // that match the layout instead of hand-written ones.
    std::vector<VkDescriptorSetLayoutCreateFlags> m_SetLayoutFlags;
    std::vector<std::vector<VkDescriptorBindingFlags>> m_BindingFlags;
};
