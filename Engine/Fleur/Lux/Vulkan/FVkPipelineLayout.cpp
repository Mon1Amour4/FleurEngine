#include "FVkPipelineLayout.h"

#include "VkHelper.h"

#include <Fleur/Log.h>

#include <algorithm>
#include <cassert>
#include <stdexcept>

namespace
{
// A flag the device was not created with is a validation error at layout creation, so a
// policy that asks for one is answered with a warning and the flag dropped.
VkDescriptorBindingFlags FilterUnsupported(VkDescriptorBindingFlags flags, VkDescriptorType type, const FVkDescriptorCapabilities& capabilities,
                                           uint32_t set, uint32_t binding)
{
    const auto drop = [&](VkDescriptorBindingFlags bit, const char* name) {
        if ((flags & bit) == 0)
            return;

        FL_CORE_WARN("[Vulkan] set={} binding={} asks for {}, but the device was not created with the feature for it. Flag dropped.", set, binding, name);
        flags &= ~bit;
    };

    if (!capabilities.SupportsUpdateAfterBind(type))
        drop(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT, "UPDATE_AFTER_BIND");
    if (!capabilities.updateUnusedWhilePending)
        drop(VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT, "UPDATE_UNUSED_WHILE_PENDING");
    if (!capabilities.partiallyBound)
        drop(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT, "PARTIALLY_BOUND");
    if (!capabilities.variableDescriptorCount)
        drop(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT, "VARIABLE_DESCRIPTOR_COUNT");

    return flags;
}
}  // namespace

FVkPipelineLayout::~FVkPipelineLayout()
{
    Destroy();
}

void FVkPipelineLayout::Destroy()
{
    if (m_Device != VK_NULL_HANDLE)
    {
        if (m_PipelineLayout != VK_NULL_HANDLE)
            vkDestroyPipelineLayout(m_Device, m_PipelineLayout, nullptr);

        for (VkDescriptorSetLayout layout : m_SetLayouts)
        {
            if (layout != VK_NULL_HANDLE)
                vkDestroyDescriptorSetLayout(m_Device, layout, nullptr);
        }
    }

    m_SetLayouts.clear();
    m_SetLayoutFlags.clear();
    m_BindingFlags.clear();
    m_PipelineLayout = VK_NULL_HANDLE;
    m_Device = VK_NULL_HANDLE;
}

VkDescriptorSetLayout FVkPipelineLayout::CreateDescriptorSetLayout(const std::vector<VkDescriptorSetLayoutBinding>& bindings,
                                                                   const std::vector<VkDescriptorBindingFlags>& bindingFlags,
                                                                   VkDescriptorSetLayoutCreateFlags layoutFlags) const
{
    assert(bindingFlags.size() == bindings.size());

    VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlagsInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
    bindingFlagsInfo.bindingCount = static_cast<uint32_t>(bindingFlags.size());
    bindingFlagsInfo.pBindingFlags = bindingFlags.empty() ? nullptr : bindingFlags.data();

    VkDescriptorSetLayoutCreateInfo createInfo{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext = bindings.empty() ? nullptr : &bindingFlagsInfo,
        .flags = layoutFlags,
        .bindingCount = static_cast<uint32_t>(bindings.size()),
        .pBindings = bindings.empty() ? nullptr : bindings.data(),
    };

    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    VK_CHECK(vkCreateDescriptorSetLayout(m_Device, &createInfo, nullptr, &layout));
    return layout;
}

std::vector<VkPushConstantRange> FVkPipelineLayout::NormalizePushConstants(const std::vector<VkPushConstantRange>& ranges)
{
    if (ranges.empty())
        return {};

    std::vector<uint32_t> boundaries;
    boundaries.reserve(ranges.size() * 2);
    for (const VkPushConstantRange& range : ranges)
    {
        if (range.size == 0 || range.offset % 4 != 0 || range.size % 4 != 0)
        {
            assert(false && "FVkPipelineLayout: invalid push constant range alignment");
            return {};
        }

        boundaries.push_back(range.offset);
        boundaries.push_back(range.offset + range.size);
    }

    std::sort(boundaries.begin(), boundaries.end());
    boundaries.erase(std::unique(boundaries.begin(), boundaries.end()), boundaries.end());

    std::vector<VkPushConstantRange> normalized;
    for (size_t i = 0; i + 1 < boundaries.size(); ++i)
    {
        const uint32_t begin = boundaries[i];
        const uint32_t end = boundaries[i + 1];
        VkShaderStageFlags stages = 0;

        for (const VkPushConstantRange& range : ranges)
        {
            const uint32_t rangeEnd = range.offset + range.size;
            if (range.offset <= begin && end <= rangeEnd)
                stages |= range.stageFlags;
        }

        if (stages == 0)
            continue;

        if (!normalized.empty() && normalized.back().offset + normalized.back().size == begin && normalized.back().stageFlags == stages)
        {
            normalized.back().size += end - begin;
        }
        else
        {
            normalized.push_back(VkPushConstantRange{.stageFlags = stages, .offset = begin, .size = end - begin});
        }
    }

    return normalized;
}

void FVkPipelineLayout::Init(VkDevice device, const vk::FVkShaderReflection& reflection, const FVkDescriptorCapabilities& capabilities,
                             const vk::FVkDescriptorPolicy& policy)
{
    Destroy();
    if (device == VK_NULL_HANDLE)
        throw std::invalid_argument("FVkPipelineLayout: device is null");

    m_Device = device;

    uint32_t maxSet = 0;
    bool hasBindings = false;
    for (const auto& binding : reflection.descriptorBindings)
    {
        if (binding.descriptorType == VK_DESCRIPTOR_TYPE_MAX_ENUM)
        {
            FL_CORE_ERROR("[Vulkan] Shader declares a descriptor type this backend cannot map, at set={}, binding={}", binding.set, binding.binding);
            throw std::runtime_error("FVkPipelineLayout: unmappable descriptor type");
        }

        maxSet = std::max(maxSet, binding.set);
        hasBindings = true;
    }

    // A shader picking a high set number silently costs every slot below it, and the
    // guaranteed minimum is only four. Say so here rather than through a driver error.
    const uint32_t setCount = hasBindings ? maxSet + 1 : 0;
    if (setCount > capabilities.maxBoundDescriptorSets)
    {
        FL_CORE_ERROR("[Vulkan] Shader needs {} descriptor sets, device allows {}. Highest set index used is {}.", setCount,
                      capabilities.maxBoundDescriptorSets, maxSet);
        throw std::runtime_error("FVkPipelineLayout: too many descriptor sets");
    }

    m_SetLayouts.resize(setCount, VK_NULL_HANDLE);
    m_SetLayoutFlags.resize(setCount, 0);
    m_BindingFlags.resize(setCount);
    for (uint32_t set = 0; set < m_SetLayouts.size(); ++set)
    {
        std::vector<VkDescriptorSetLayoutBinding> bindings;
        for (const auto& reflected : reflection.descriptorBindings)
        {
            if (reflected.set != set)
                continue;

            bindings.push_back(VkDescriptorSetLayoutBinding{
                .binding = reflected.binding,
                .descriptorType = reflected.descriptorType,
                .descriptorCount = reflected.descriptorCount,
                .stageFlags = reflected.stageFlags,
                .pImmutableSamplers = nullptr,
            });
        }

        // Expected, not a mistake: the set ABI in shared/constants.h reserves an index per
        // resource kind engine-wide, so a shader that needs none of what a lower set holds
        // still leaves that index unused rather than renumbering around it.
        if (bindings.empty())
            FL_CORE_TRACE("[Vulkan] Descriptor set {} is empty — reserved by the set ABI, unused by this shader", set);

        std::sort(bindings.begin(), bindings.end(), [](const auto& lhs, const auto& rhs) { return lhs.binding < rhs.binding; });

        // Binding flags are the caller's policy, not the shader's: nothing in the SPIR-V
        // says whether an array is rewritten while bound. What reflection contributes is
        // the descriptor count, which is all the default rule looks at.
        std::vector<VkDescriptorBindingFlags> bindingFlags(bindings.size(), 0);
        for (size_t i = 0; i < bindings.size(); ++i)
        {
            const VkDescriptorBindingFlags requested = policy.Resolve(set, bindings[i].binding, bindings[i].descriptorCount);
            bindingFlags[i] = FilterUnsupported(requested, bindings[i].descriptorType, capabilities, set, bindings[i].binding);

            // Only the last binding of a set may have a variable count, and the count is
            // then supplied at allocation time. Keeping an invalid one would fail layout
            // creation with a VUID that does not name the policy that asked for it.
            if ((bindingFlags[i] & VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT) != 0 && i + 1 != bindings.size())
            {
                FL_CORE_ERROR("[Vulkan] set={} binding={} asks for VARIABLE_DESCRIPTOR_COUNT but is not the highest binding of its set. Flag dropped.", set,
                              bindings[i].binding);
                bindingFlags[i] &= ~VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;
            }
        }

        // The pool flag is required as soon as a single binding is update-after-bind, and
        // forbidden to differ from the per-binding flags, so it follows them.
        const bool anyUpdateAfterBind = std::any_of(bindingFlags.begin(), bindingFlags.end(),
                                                    [](VkDescriptorBindingFlags f) { return (f & VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT) != 0; });
        const VkDescriptorSetLayoutCreateFlags layoutFlags =
            anyUpdateAfterBind ? VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT : VkDescriptorSetLayoutCreateFlags{0};

        m_SetLayouts[set] = CreateDescriptorSetLayout(bindings, bindingFlags, layoutFlags);
        m_SetLayoutFlags[set] = layoutFlags;
        m_BindingFlags[set] = std::move(bindingFlags);
    }

    const std::vector<VkPushConstantRange> pushConstants = NormalizePushConstants(reflection.pushConstants);
    VkPipelineLayoutCreateInfo createInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = static_cast<uint32_t>(m_SetLayouts.size()),
        .pSetLayouts = m_SetLayouts.empty() ? nullptr : m_SetLayouts.data(),
        .pushConstantRangeCount = static_cast<uint32_t>(pushConstants.size()),
        .pPushConstantRanges = pushConstants.empty() ? nullptr : pushConstants.data(),
    };

    VK_CHECK(vkCreatePipelineLayout(m_Device, &createInfo, nullptr, &m_PipelineLayout));
}
