#include "FVkShaderProgram.h"

#include <spirv_reflect.h>

#include <algorithm>
#include <cassert>
#include <limits>

#include <Fleur/Log.h>

#include "../Graphics.hpp"

namespace
{
VkShaderStageFlagBits ToVkShaderStage(SpvReflectShaderStageFlagBits stage)
{
    switch (stage)
    {
    case SPV_REFLECT_SHADER_STAGE_VERTEX_BIT:
        return VK_SHADER_STAGE_VERTEX_BIT;
    case SPV_REFLECT_SHADER_STAGE_TESSELLATION_CONTROL_BIT:
        return VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
    case SPV_REFLECT_SHADER_STAGE_TESSELLATION_EVALUATION_BIT:
        return VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
    case SPV_REFLECT_SHADER_STAGE_GEOMETRY_BIT:
        return VK_SHADER_STAGE_GEOMETRY_BIT;
    case SPV_REFLECT_SHADER_STAGE_FRAGMENT_BIT:
        return VK_SHADER_STAGE_FRAGMENT_BIT;
    case SPV_REFLECT_SHADER_STAGE_COMPUTE_BIT:
        return VK_SHADER_STAGE_COMPUTE_BIT;
    case SPV_REFLECT_SHADER_STAGE_TASK_BIT_NV:
        return VK_SHADER_STAGE_TASK_BIT_EXT;
    case SPV_REFLECT_SHADER_STAGE_MESH_BIT_NV:
        return VK_SHADER_STAGE_MESH_BIT_EXT;
    case SPV_REFLECT_SHADER_STAGE_RAYGEN_BIT_KHR:
        return VK_SHADER_STAGE_RAYGEN_BIT_KHR;
    case SPV_REFLECT_SHADER_STAGE_ANY_HIT_BIT_KHR:
        return VK_SHADER_STAGE_ANY_HIT_BIT_KHR;
    case SPV_REFLECT_SHADER_STAGE_CLOSEST_HIT_BIT_KHR:
        return VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;
    case SPV_REFLECT_SHADER_STAGE_MISS_BIT_KHR:
        return VK_SHADER_STAGE_MISS_BIT_KHR;
    case SPV_REFLECT_SHADER_STAGE_INTERSECTION_BIT_KHR:
        return VK_SHADER_STAGE_INTERSECTION_BIT_KHR;
    case SPV_REFLECT_SHADER_STAGE_CALLABLE_BIT_KHR:
        return VK_SHADER_STAGE_CALLABLE_BIT_KHR;
    default:
        return static_cast<VkShaderStageFlagBits>(0);
    }
}

VkDescriptorType ToVkDescriptorType(SpvReflectDescriptorType type)
{
    switch (type)
    {
    case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLER:
        return VK_DESCRIPTOR_TYPE_SAMPLER;
    case SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
        return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
        return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE:
        return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER:
        return VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER;
    case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER:
        return VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER;
    case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
        return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER:
        return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
        return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
        return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
    case SPV_REFLECT_DESCRIPTOR_TYPE_INPUT_ATTACHMENT:
        return VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
    case SPV_REFLECT_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR:
        return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
    default:
        return VK_DESCRIPTOR_TYPE_MAX_ENUM;
    }
}

VkFormat ToVkFormat(SpvReflectFormat format)
{
    switch (format)
    {
    case SPV_REFLECT_FORMAT_UNDEFINED:      return VK_FORMAT_UNDEFINED;
    case SPV_REFLECT_FORMAT_R16_UINT:       return VK_FORMAT_R16_UINT;
    case SPV_REFLECT_FORMAT_R16_SINT:       return VK_FORMAT_R16_SINT;
    case SPV_REFLECT_FORMAT_R16_SFLOAT:     return VK_FORMAT_R16_SFLOAT;
    case SPV_REFLECT_FORMAT_R16G16_UINT:    return VK_FORMAT_R16G16_UINT;
    case SPV_REFLECT_FORMAT_R16G16_SINT:    return VK_FORMAT_R16G16_SINT;
    case SPV_REFLECT_FORMAT_R16G16_SFLOAT:  return VK_FORMAT_R16G16_SFLOAT;
    case SPV_REFLECT_FORMAT_R16G16B16_UINT: return VK_FORMAT_R16G16B16_UINT;
    case SPV_REFLECT_FORMAT_R16G16B16_SINT: return VK_FORMAT_R16G16B16_SINT;
    case SPV_REFLECT_FORMAT_R16G16B16_SFLOAT: return VK_FORMAT_R16G16B16_SFLOAT;
    case SPV_REFLECT_FORMAT_R16G16B16A16_UINT: return VK_FORMAT_R16G16B16A16_UINT;
    case SPV_REFLECT_FORMAT_R16G16B16A16_SINT: return VK_FORMAT_R16G16B16A16_SINT;
    case SPV_REFLECT_FORMAT_R16G16B16A16_SFLOAT: return VK_FORMAT_R16G16B16A16_SFLOAT;
    case SPV_REFLECT_FORMAT_R32_UINT:       return VK_FORMAT_R32_UINT;
    case SPV_REFLECT_FORMAT_R32_SINT:       return VK_FORMAT_R32_SINT;
    case SPV_REFLECT_FORMAT_R32_SFLOAT:     return VK_FORMAT_R32_SFLOAT;
    case SPV_REFLECT_FORMAT_R32G32_UINT:    return VK_FORMAT_R32G32_UINT;
    case SPV_REFLECT_FORMAT_R32G32_SINT:    return VK_FORMAT_R32G32_SINT;
    case SPV_REFLECT_FORMAT_R32G32_SFLOAT:  return VK_FORMAT_R32G32_SFLOAT;
    case SPV_REFLECT_FORMAT_R32G32B32_UINT: return VK_FORMAT_R32G32B32_UINT;
    case SPV_REFLECT_FORMAT_R32G32B32_SINT: return VK_FORMAT_R32G32B32_SINT;
    case SPV_REFLECT_FORMAT_R32G32B32_SFLOAT: return VK_FORMAT_R32G32B32_SFLOAT;
    case SPV_REFLECT_FORMAT_R32G32B32A32_UINT: return VK_FORMAT_R32G32B32A32_UINT;
    case SPV_REFLECT_FORMAT_R32G32B32A32_SINT: return VK_FORMAT_R32G32B32A32_SINT;
    case SPV_REFLECT_FORMAT_R32G32B32A32_SFLOAT: return VK_FORMAT_R32G32B32A32_SFLOAT;
    case SPV_REFLECT_FORMAT_R64_UINT:       return VK_FORMAT_R64_UINT;
    case SPV_REFLECT_FORMAT_R64_SINT:       return VK_FORMAT_R64_SINT;
    case SPV_REFLECT_FORMAT_R64_SFLOAT:     return VK_FORMAT_R64_SFLOAT;
    case SPV_REFLECT_FORMAT_R64G64_UINT:    return VK_FORMAT_R64G64_UINT;
    case SPV_REFLECT_FORMAT_R64G64_SINT:    return VK_FORMAT_R64G64_SINT;
    case SPV_REFLECT_FORMAT_R64G64_SFLOAT:  return VK_FORMAT_R64G64_SFLOAT;
    case SPV_REFLECT_FORMAT_R64G64B64_UINT: return VK_FORMAT_R64G64B64_UINT;
    case SPV_REFLECT_FORMAT_R64G64B64_SINT: return VK_FORMAT_R64G64B64_SINT;
    case SPV_REFLECT_FORMAT_R64G64B64_SFLOAT: return VK_FORMAT_R64G64B64_SFLOAT;
    case SPV_REFLECT_FORMAT_R64G64B64A64_UINT: return VK_FORMAT_R64G64B64A64_UINT;
    case SPV_REFLECT_FORMAT_R64G64B64A64_SINT: return VK_FORMAT_R64G64B64A64_SINT;
    case SPV_REFLECT_FORMAT_R64G64B64A64_SFLOAT: return VK_FORMAT_R64G64B64A64_SFLOAT;
    default:
        return VK_FORMAT_UNDEFINED;
    }
}
}  // namespace

FVkShaderProgram::~FVkShaderProgram()
{
    destroyModules();
}

void FVkShaderProgram::destroyModules()
{
    if (m_Device != VK_NULL_HANDLE)
    {
        for (const FVkShaderStage& stage : m_Stages)
        {
            if (stage.module != VK_NULL_HANDLE)
                vkDestroyShaderModule(m_Device, stage.module, nullptr);
        }
    }
    m_Stages.clear();
    m_StageInfos.clear();
}

bool FVkShaderProgram::Init(VkDevice device, const vk::ShaderCreateInfo& shaderInfo, const FVkDescriptorCapabilities& capabilities,
                            const vk::FVkDescriptorPolicy& policy)
{
    if (IsInitialized())
        return true;

    assert(shaderInfo.pVertexData);
    assert(shaderInfo.pFragmentData);

    m_Device = device;
    m_Policy = policy;

    m_Stages.reserve(3);  // vertex, optional geometry, fragment

    try
    {
        if (!addStage(shaderInfo.pVertexData, shaderInfo.vertexSize))
        {
            destroyModules();
            return false;
        }
        if (shaderInfo.pGeometryData && shaderInfo.geometrySize > 0)
        {
            if (!addStage(shaderInfo.pGeometryData, shaderInfo.geometrySize))
            {
                destroyModules();
                return false;
            }
        }
        if (!addStage(shaderInfo.pFragmentData, shaderInfo.fragmentSize))
        {
            destroyModules();
            return false;
        }
        mergePushConstants();

        buildStageInfos();

        std::sort(m_Reflection.descriptorBindings.begin(), m_Reflection.descriptorBindings.end(), [](const auto& lhs, const auto& rhs) {
            if (lhs.set != rhs.set)
                return lhs.set < rhs.set;
            return lhs.binding < rhs.binding;
        });
        m_Reflection.pushConstants = m_PushConstants;

        // Inside the try on purpose: the layout throws on a descriptor type this backend
        // cannot map, and a program that failed there must not keep its modules.
        m_Layout.Init(m_Device, m_Reflection, capabilities, m_Policy);
    }
    catch (...)
    {
        destroyModules();
        throw;
    }

    return true;
}

void FVkShaderProgram::buildStageInfos()
{
    m_StageInfos.clear();
    m_StageInfos.reserve(m_Stages.size());
    for (const FVkShaderStage& stage : m_Stages)
    {
        m_StageInfos.push_back(VkPipelineShaderStageCreateInfo{.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                                                               .stage = stage.stage,
                                                               .module = stage.module,
                                                               .pName = stage.entryPoint.c_str()});
    }
}

bool FVkShaderProgram::addStage(const void* code, size_t codeSize)
{
    VkShaderModuleCreateInfo moduleCreateInfo{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = codeSize, .pCode = reinterpret_cast<const uint32_t*>(code)};

    VkShaderModule shaderModule = VK_NULL_HANDLE;
    VK_CHECK(vkCreateShaderModule(m_Device, &moduleCreateInfo, nullptr, &shaderModule));

    SpvReflectShaderModule module;
    SpvReflectResult result = spvReflectCreateShaderModule(codeSize, code, &module);
    assert(result == SPV_REFLECT_RESULT_SUCCESS);

    // The module is owned from here on: m_Stages carries it, destroyModules releases it.
    FVkShaderStage& stage = m_Stages.emplace_back();
    stage.module = shaderModule;
    stage.entryPoint = module.entry_point_name;
    stage.stage = ToVkShaderStage(module.shader_stage);

    const VkShaderStageFlagBits stageBit = stage.stage;

    const auto failReflection = [&]() {
        spvReflectDestroyShaderModule(&module);
        return false;
    };

    if (stageBit == VK_SHADER_STAGE_VERTEX_BIT)
    {
        m_VertexInput.bindingDescription = VkVertexInputBindingDescription{.binding = 0, .stride = 0, .inputRate = VK_VERTEX_INPUT_RATE_VERTEX};

        uint32_t inputOffset = 0;
        for (size_t i = 0; i < module.entry_points->input_variable_count; i++)
        {
            SpvReflectInterfaceVariable* inputVariable = module.entry_points->input_variables[i];
            uint32_t location = inputVariable->location;
            if (location == std::numeric_limits<uint32_t>::max())
                continue;

            VkFormat format = ToVkFormat(inputVariable->format);
            uint32_t offset = inputOffset;
            m_VertexInput.attributes.emplace_back(location, m_VertexInput.bindingDescription.binding, format, offset);

            uint32_t componentCount = inputVariable->numeric.vector.component_count;
            uint32_t componentSize = inputVariable->numeric.scalar.width / 8;
            inputOffset += componentCount * componentSize;

            FL_CORE_INFO("[Vulkan][VertexLayout] stage={} location={} format={} offset={} size={}", static_cast<uint32_t>(stageBit), location,
                         static_cast<uint32_t>(format), offset, componentCount * componentSize);
        }

        bool isModelVertexLayout = false;
        if (m_VertexInput.attributes.size() == 3 || m_VertexInput.attributes.size() == 4)
        {
            bool hasPosition = false;
            bool hasTexCoord = false;
            bool hasNormal = false;
            for (const auto& attribute : m_VertexInput.attributes)
            {
                hasPosition |= attribute.location == 0 && attribute.format == VK_FORMAT_R32G32B32_SFLOAT;
                hasTexCoord |= attribute.location == 1 && attribute.format == VK_FORMAT_R32G32_SFLOAT;
                hasNormal |= attribute.location == 2 && attribute.format == VK_FORMAT_R32G32B32_SFLOAT;
            }
            isModelVertexLayout = hasPosition && hasTexCoord && hasNormal;
        }

        if (isModelVertexLayout)
        {
            for (auto& attribute : m_VertexInput.attributes)
            {
                switch (attribute.location)
                {
                    case 0: attribute.offset = offsetof(Fleur::Graphics::SVertexData, Position); break;
                    case 1: attribute.offset = offsetof(Fleur::Graphics::SVertexData, TexCoord); break;
                    case 2: attribute.offset = offsetof(Fleur::Graphics::SVertexData, Normal); break;
                    case 3: attribute.offset = offsetof(Fleur::Graphics::SVertexData, Tangent); break;
                    default: break;
                }
            }
            m_VertexInput.bindingDescription.stride = sizeof(Fleur::Graphics::SVertexData);
        }
        else
        {
            m_VertexInput.bindingDescription.stride = inputOffset;
        }

        FL_CORE_INFO("[Vulkan][VertexLayout] stage={} attributes={} finalStride={} explicitModelLayout={}", static_cast<uint32_t>(stageBit),
                     m_VertexInput.attributes.size(), m_VertexInput.bindingDescription.stride, isModelVertexLayout);

        const bool hasVertexAttributes = !m_VertexInput.attributes.empty();
        m_VertexInput.createInfo =
            VkPipelineVertexInputStateCreateInfo{.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                                                 .vertexBindingDescriptionCount = hasVertexAttributes ? 1u : 0u,
                                                 .pVertexBindingDescriptions = hasVertexAttributes ? &m_VertexInput.bindingDescription : nullptr,
                                                 .vertexAttributeDescriptionCount = static_cast<uint32_t>(m_VertexInput.attributes.size()),
                                                 .pVertexAttributeDescriptions = hasVertexAttributes ? m_VertexInput.attributes.data() : nullptr};
    }

    for (size_t i = 0; i < module.descriptor_set_count; i++)
    {
        SpvReflectDescriptorSet* currentDescriptorSet = module.descriptor_sets + i;
        for (size_t j = 0; j < currentDescriptorSet->binding_count; j++)
        {
            SpvReflectDescriptorBinding* reflectBinding = currentDescriptorSet->bindings[j];
            const VkDescriptorType descriptorType = ToVkDescriptorType(reflectBinding->descriptor_type);
            const uint32_t descriptorCount = reflectBinding->count;
            if (descriptorCount == 0)
            {
                FL_CORE_ERROR("[Vulkan] Shader reflection failed: stage={} has unsupported runtime descriptor array at set={}, binding={}",
                              static_cast<uint32_t>(stageBit), currentDescriptorSet->set, reflectBinding->binding);
                return failReflection();
            }

            auto existing = std::find_if(m_Reflection.descriptorBindings.begin(), m_Reflection.descriptorBindings.end(), [&](const auto& binding) {
                return binding.set == currentDescriptorSet->set && binding.binding == reflectBinding->binding;
            });

            if (existing == m_Reflection.descriptorBindings.end())
            {
                m_Reflection.descriptorBindings.push_back(vk::FVkDescriptorBindingReflection{
                    .set = currentDescriptorSet->set,
                    .binding = reflectBinding->binding,
                    .descriptorType = descriptorType,
                    .descriptorCount = descriptorCount,
                    .stageFlags = static_cast<VkShaderStageFlags>(stageBit),
                });
            }
            else
            {
                if (existing->descriptorType != descriptorType || existing->descriptorCount != descriptorCount)
                {
                    FL_CORE_ERROR("[Vulkan] Shader reflection failed: incompatible descriptor at set={}, binding={}, stage={}", currentDescriptorSet->set,
                                  reflectBinding->binding, static_cast<uint32_t>(stageBit));
                    return failReflection();
                }
                existing->stageFlags |= stageBit;
            }
        }
    }

    for (size_t i = 0; i < module.push_constant_block_count; i++)
    {
        SpvReflectBlockVariable* currentReflectionPushConstant = module.push_constant_blocks + i;
        auto& pushConstant = m_PushConstants.emplace_back();
        pushConstant.stageFlags = stageBit;
        pushConstant.offset = currentReflectionPushConstant->offset;
        pushConstant.size = currentReflectionPushConstant->size;
    }

    spvReflectDestroyShaderModule(&module);
    return true;
}

FVkPipeline& FVkShaderProgram::GetPipeline(const FGraphicsPipelineState& state)
{
    FVkPipeline& pipeline = m_Pipelines[state];
    if (!pipeline.GetPipelineLayout())
    {
        FGraphicsPipelineDesc desc{};
        desc.state = state;
        desc.pVertexInputState = &m_VertexInput.createInfo;
        desc.shaderStages = &m_StageInfos;
        desc.colorBlendAttachment.blendEnable = state.blendEnable;

        pipeline.Init(m_Device, desc, m_Layout);
    }
    return pipeline;
}

void FVkShaderProgram::mergePushConstants()
{
    std::vector<VkPushConstantRange> merged;
    merged.reserve(m_PushConstants.size());

    for (const VkPushConstantRange& range : m_PushConstants)
    {
        auto it = std::find_if(merged.begin(), merged.end(),
                               [&](const VkPushConstantRange& existing) { return existing.offset == range.offset && existing.size == range.size; });

        if (it != merged.end())
            it->stageFlags |= range.stageFlags;
        else
            merged.push_back(range);
    }

    m_PushConstants = std::move(merged);
}
