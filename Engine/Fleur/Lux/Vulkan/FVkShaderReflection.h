#pragma once

#include <stdint.h>
#include <vulkan/vulkan.h>

#include <vector>

// What reflection extracts from a set of SPIR-V modules. Kept apart from the shader program
// so FVkPipelineLayout can be built from it without knowing what a program is.
namespace vk
{
struct FVkDescriptorBindingReflection
{
    uint32_t set = 0;
    uint32_t binding = 0;
    VkDescriptorType descriptorType = VK_DESCRIPTOR_TYPE_MAX_ENUM;
    uint32_t descriptorCount = 0;
    VkShaderStageFlags stageFlags = 0;
};

struct FVkShaderReflection
{
    std::vector<FVkDescriptorBindingReflection> descriptorBindings;
    std::vector<VkPushConstantRange> pushConstants;
};

struct ShaderCreateInfo
{
    const void* const pVertexData;
    size_t vertexSize;

    const void* const pGeometryData{nullptr};
    size_t geometrySize{0};

    const void* const pFragmentData;
    size_t fragmentSize;
};
}  // namespace vk
