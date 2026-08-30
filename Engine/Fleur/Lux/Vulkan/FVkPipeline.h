#pragma once

#include <vulkan/vulkan.h>

#include <cassert>
#include <array>
#include <functional>
#include <memory>

#include "VkHelper.h"

class FVkPipelineLayout;

// Everything about a pipeline that the caller chooses. Holds no handles and no pointers,
// so it can serve as a cache key by value.
struct FGraphicsPipelineState
{
    // IA
    VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    // Raster / Depth
    bool depthTestEnable = false;
    bool depthWriteEnable = true;
    VkCompareOp depthCompareOp = VK_COMPARE_OP_LESS;

    VkCullModeFlags cullMode = VK_CULL_MODE_NONE;
    VkFrontFace frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

    // Depth bias
    bool depthBiasEnable = false;
    float depthBiasConstantFactor = 0.0f;
    float depthBiasClamp = 0.0f;
    float depthBiasSlopeFactor = 0.0f;

    // Formats (dynamic rendering)
    uint32_t colorAttachmentCount = 1;
    VkFormat colorFormat = VK_FORMAT_UNDEFINED;
    std::array<VkFormat, 8> colorFormats{};
    VkFormat depthFormat = VK_FORMAT_UNDEFINED;

    // MSAA
    VkSampleCountFlagBits samplesCount = VK_SAMPLE_COUNT_1_BIT;

    bool blendEnable = false;

    bool operator==(const FGraphicsPipelineState& rhs) const noexcept
    {
        return topology == rhs.topology && depthTestEnable == rhs.depthTestEnable && depthWriteEnable == rhs.depthWriteEnable &&
               depthCompareOp == rhs.depthCompareOp && cullMode == rhs.cullMode && frontFace == rhs.frontFace &&

               depthBiasEnable == rhs.depthBiasEnable && depthBiasConstantFactor == rhs.depthBiasConstantFactor &&
               depthBiasClamp == rhs.depthBiasClamp && depthBiasSlopeFactor == rhs.depthBiasSlopeFactor &&

               colorAttachmentCount == rhs.colorAttachmentCount && colorFormat == rhs.colorFormat && colorFormats == rhs.colorFormats &&
               depthFormat == rhs.depthFormat && samplesCount == rhs.samplesCount &&

               blendEnable == rhs.blendEnable;
    }
};

// State plus the parts only the shader program can supply. Assembled at creation time and
// never stored, so raw pointers into the program are fine here.
struct FGraphicsPipelineDesc
{
    FGraphicsPipelineState state;

    // Stages carry their own modules and entry points; push constants belong to the pipeline
    // layout, not the pipeline, so neither is repeated here.
    const std::vector<VkPipelineShaderStageCreateInfo>* shaderStages = nullptr;

    const VkPipelineVertexInputStateCreateInfo* pVertexInputState = nullptr;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{
        .blendEnable = false,
        .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
        .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
        .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
        .alphaBlendOp = VK_BLEND_OP_ADD,
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
    };
};

namespace std
{
template <>
struct hash<FGraphicsPipelineState>
{
    size_t operator()(const FGraphicsPipelineState& state) const noexcept
    {
        size_t h = 0;

        auto hashCombine = [&h](size_t value) { h ^= value + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2); };

        hashCombine(std::hash<uint32_t>{}(static_cast<uint32_t>(state.topology)));
        hashCombine(std::hash<bool>{}(state.depthTestEnable));
        hashCombine(std::hash<bool>{}(state.depthWriteEnable));
        hashCombine(std::hash<uint32_t>{}(static_cast<uint32_t>(state.depthCompareOp)));
        hashCombine(std::hash<uint32_t>{}(state.cullMode));
        hashCombine(std::hash<uint32_t>{}(static_cast<uint32_t>(state.frontFace)));

        hashCombine(std::hash<bool>{}(state.depthBiasEnable));
        hashCombine(std::hash<float>{}(state.depthBiasConstantFactor));
        hashCombine(std::hash<float>{}(state.depthBiasClamp));
        hashCombine(std::hash<float>{}(state.depthBiasSlopeFactor));

        hashCombine(std::hash<uint32_t>{}(state.colorFormat));
        for (uint32_t i = 0; i < state.colorAttachmentCount && i < state.colorFormats.size(); ++i)
            hashCombine(std::hash<uint32_t>{}(state.colorFormats[i]));
        hashCombine(std::hash<uint32_t>{}(state.depthFormat));
        hashCombine(std::hash<uint32_t>{}(static_cast<uint32_t>(state.samplesCount)));

        hashCombine(std::hash<bool>{}(state.blendEnable));

        return h;
    }
};
}  // namespace std

class FVkPipeline
{
public:
    FVkPipeline();
    ~FVkPipeline();

    // The layout is not owned here: whoever owns it must outlive this pipeline. That is the
    // shader program, which declares its pipelines after its layout.
    void Init(VkDevice device, FGraphicsPipelineDesc& desc, const FVkPipelineLayout& pipelineLayout);
    void Destroy();

    VkPipeline GetPipeline() const
    {
        return m_Pipeline;
    }
    VkPipelineLayout GetPipelineLayout() const
    {
        return m_PipelineLayout;
    }
private:
    VkDevice m_Device;
    VkPipeline m_Pipeline;
    VkPipelineLayout m_PipelineLayout;

};
