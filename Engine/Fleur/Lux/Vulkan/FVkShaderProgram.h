#pragma once

#include <vulkan/vulkan.h>

#include <span>
#include <string>
#include <unordered_map>
#include <vector>

#include "FVkDescriptorPolicy.h"
#include "FVkDevice.h"
#include "FVkPipeline.h"
#include "FVkPipelineLayout.h"
#include "FVkShaderReflection.h"

// One shader stage: its module, which stage it is, and its entry point.
struct FVkShaderStage
{
    VkShaderModule module{VK_NULL_HANDLE};
    VkShaderStageFlagBits stage{VK_SHADER_STAGE_FLAG_BITS_MAX_ENUM};
    std::string entryPoint;
};

// A named set of shader modules, the pipeline layout reflected out of them, and every
// pipeline built from that pair.
//
// The three used to live in three containers keyed by the same invented string, so nothing
// tied a layout to the shader it was reflected from except that string. Here the layout is a
// member, and pipelines can only be asked for through the program that owns them, so a
// pipeline cannot be built against a layout from a different shader.
//
// Neither copyable nor movable: m_StageInfos points into m_Stages' entry-point strings and
// m_VertexInput.createInfo points at its own siblings, so the object cannot change address.
// Construct it in place — std::unordered_map does, std::vector would not.
class FVkShaderProgram
{
public:
    FVkShaderProgram() = default;
    ~FVkShaderProgram();

    FVkShaderProgram(const FVkShaderProgram&) = delete;
    FVkShaderProgram& operator=(const FVkShaderProgram&) = delete;
    FVkShaderProgram(FVkShaderProgram&&) = delete;
    FVkShaderProgram& operator=(FVkShaderProgram&&) = delete;

    // Creates every module, reflects them, and builds the layout. `policy` supplies the
    // descriptor binding flags the layout is built with — see FVkDescriptorPolicy. On
    // failure the program is left empty and false is returned — the caller is expected to
    // drop it rather than keep a half-built one.
    bool Init(VkDevice device, const vk::ShaderCreateInfo& shaderInfo, const FVkDescriptorCapabilities& capabilities,
              const vk::FVkDescriptorPolicy& policy = {});

    bool IsInitialized() const
    {
        return !m_Stages.empty();
    }

    // Returns the pipeline for this state, building it on first request.
    FVkPipeline& GetPipeline(const FGraphicsPipelineState& state);

    const FVkPipelineLayout& GetLayout() const
    {
        return m_Layout;
    }

    VkPipelineLayout GetVkPipelineLayout() const
    {
        return m_Layout.Get();
    }

    VkDescriptorSetLayout GetSetLayout(uint32_t set) const
    {
        return m_Layout.GetSetLayout(set);
    }

    const vk::FVkShaderReflection& GetReflection() const
    {
        return m_Reflection;
    }

    // The policy the layout was built with. A second caller asking for the same modules
    // gets this program, layout included, so it has to check that it wanted the same flags.
    const vk::FVkDescriptorPolicy& GetDescriptorPolicy() const
    {
        return m_Policy;
    }

    // Flags of the built layout, for whoever creates the pool the set is allocated from.
    VkDescriptorPoolCreateFlags GetPoolCreateFlags(uint32_t set) const
    {
        return m_Layout.GetPoolCreateFlags(set);
    }

    VkDescriptorSetLayoutCreateFlags GetSetLayoutFlags(uint32_t set) const
    {
        return m_Layout.GetSetLayoutFlags(set);
    }

    std::span<const VkDescriptorBindingFlags> GetBindingFlags(uint32_t set) const
    {
        return m_Layout.GetBindingFlags(set);
    }

private:
    // Creates the module and reflects it, appending to m_Stages. Vertex input and descriptor
    // bindings are accumulated as a side effect.
    bool addStage(const void* code, size_t codeSize);
    // Fills m_StageInfos once m_Stages has stopped growing: the entry-point pointers inside
    // would dangle if taken while the vector could still reallocate.
    void buildStageInfos();
    void mergePushConstants();
    void destroyModules();

    VkDevice m_Device{VK_NULL_HANDLE};

    std::vector<FVkShaderStage> m_Stages;
    std::vector<VkPipelineShaderStageCreateInfo> m_StageInfos;

    struct VertexInput
    {
        std::vector<VkVertexInputAttributeDescription> attributes;
        VkVertexInputBindingDescription bindingDescription{};
        VkPipelineVertexInputStateCreateInfo createInfo{};
    } m_VertexInput;

    std::vector<VkPushConstantRange> m_PushConstants;
    vk::FVkShaderReflection m_Reflection;
    vk::FVkDescriptorPolicy m_Policy;

    // Declaration order is destruction order reversed: pipelines go first, then the layout
    // they were built against. Do not reorder.
    FVkPipelineLayout m_Layout;
    std::unordered_map<FGraphicsPipelineState, FVkPipeline, std::hash<FGraphicsPipelineState>> m_Pipelines;
};
