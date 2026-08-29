#include "FVkMultisampler.h"

#include <cassert>

FVkMultisampler::FVkMultisampler()
    : m_MSAASamples(VK_SAMPLE_COUNT_1_BIT)
    , m_Device(nullptr)
{
}
FVkMultisampler::~FVkMultisampler()
{
}

void FVkMultisampler::Init(VkDevice device, VkPhysicalDevice physicalDevice, FVkMemoryTracker& memoryTracker,
                           VkSampleCountFlagBits desiredSampleCount, uint32_t width, uint32_t height, VkFormat format)
{
    m_Device = device;
    m_PhysicalDevice = physicalDevice;

    m_MSAASamples = getMaxUsableSampleCount(true);
    if (desiredSampleCount <= m_MSAASamples)
        m_MSAASamples = desiredSampleCount;

    const FVkTextureContext textureContext{m_Device, m_PhysicalDevice, &memoryTracker};
    m_Texture.Create(textureContext, FVkTextureDesc::TransientColorTarget(VkExtent2D{width, height}, format, m_MSAASamples));
    m_Texture.CreateImageView();
}

void FVkMultisampler::Resize(uint32_t width, uint32_t height)
{
    m_Texture.Recreate(VkExtent3D{width, height, 1});
    m_Texture.CreateImageView();
}

VkSampleCountFlagBits FVkMultisampler::getMaxUsableSampleCount(bool depth)
{
    VkPhysicalDeviceProperties physicalDeviceProperties;
    vkGetPhysicalDeviceProperties(m_PhysicalDevice, &physicalDeviceProperties);

    VkSampleCountFlags counts = 0;
    if (depth)
        counts = physicalDeviceProperties.limits.framebufferColorSampleCounts & physicalDeviceProperties.limits.framebufferDepthSampleCounts;
    else
        counts = physicalDeviceProperties.limits.framebufferColorSampleCounts;

    if (counts & VK_SAMPLE_COUNT_64_BIT)
    {
        return VK_SAMPLE_COUNT_64_BIT;
    }
    if (counts & VK_SAMPLE_COUNT_32_BIT)
    {
        return VK_SAMPLE_COUNT_32_BIT;
    }
    if (counts & VK_SAMPLE_COUNT_16_BIT)
    {
        return VK_SAMPLE_COUNT_16_BIT;
    }
    if (counts & VK_SAMPLE_COUNT_8_BIT)
    {
        return VK_SAMPLE_COUNT_8_BIT;
    }
    if (counts & VK_SAMPLE_COUNT_4_BIT)
    {
        return VK_SAMPLE_COUNT_4_BIT;
    }
    if (counts & VK_SAMPLE_COUNT_2_BIT)
    {
        return VK_SAMPLE_COUNT_2_BIT;
    }

    return VK_SAMPLE_COUNT_1_BIT;
}
