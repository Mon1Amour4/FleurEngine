#pragma once

#include <vulkan/vulkan.h>

#include <vector>

#include "FVkDevice.h"
#include "FVkShaderReflection.h"

class FVkPipelineLayout
{
public:
    FVkPipelineLayout() = default;
    ~FVkPipelineLayout();

    FVkPipelineLayout(const FVkPipelineLayout&) = delete;
    FVkPipelineLayout& operator=(const FVkPipelineLayout&) = delete;

    // Builds the set layouts from the shader's reflection. `capabilities` decides which
    // bindings may carry UPDATE_AFTER_BIND — that depends on features the device was
    // created with, which reflection cannot know.
    void Init(VkDevice device, const vk::FVkShaderReflection& reflection, const FVkDescriptorCapabilities& capabilities);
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

private:
    static std::vector<VkPushConstantRange> NormalizePushConstants(const std::vector<VkPushConstantRange>& ranges);
    VkDescriptorSetLayout CreateDescriptorSetLayout(const std::vector<VkDescriptorSetLayoutBinding>& bindings,
                                                    const std::vector<VkDescriptorBindingFlags>& bindingFlags) const;

    VkDevice m_Device{VK_NULL_HANDLE};
    VkPipelineLayout m_PipelineLayout{VK_NULL_HANDLE};
    std::vector<VkDescriptorSetLayout> m_SetLayouts;
};
