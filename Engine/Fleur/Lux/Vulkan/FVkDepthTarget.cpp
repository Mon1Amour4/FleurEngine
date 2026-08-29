#include "FVkDepthTarget.h"

#include <cassert>

#include "VkHelper.h"

void FVkDepthTarget::Create(const FVkDevice* device, FVkCommandPool* immediateCommandPool, VkExtent2D extent, VkSampleCountFlagBits sampleCount, bool sampled,
                            uint32_t layerCount)
{
    Destroy();

    assert(device);
    assert(immediateCommandPool);
    assert(layerCount > 0);

    m_DeviceContext = device;
    m_ImmediateCommandPoolContext = immediateCommandPool;
    m_Extent = extent;
    m_SampleCount = sampleCount;
    m_Sampled = sampled;
    m_LayerCount = layerCount;
    m_Format = FindDepthFormat(m_DeviceContext->GetPhysicalDevice());

    const FVkTextureContext textureContext{m_DeviceContext->GetLogicalDevice(), m_DeviceContext->GetPhysicalDevice(),
                                           &m_DeviceContext->GetMemoryTracker()};

    m_Texture = std::make_unique<FVkTexture>();
    VkImage vkImage = m_Texture->Create(textureContext, FVkTextureDesc::DepthTarget(extent, m_Format, sampleCount, sampled, layerCount));
    if (layerCount > 1)
        m_Texture->CreateImageView(VK_IMAGE_VIEW_TYPE_2D_ARRAY, layerCount);
    else
        m_Texture->CreateImageView();

    {
        FVkSingleTimeCommandBuffer frameCmd = FVkSingleTimeCommandBuffer(m_DeviceContext->GetLogicalDevice(), m_ImmediateCommandPoolContext->GetCommandPool());
        frameCmd.TransitionImageLayout(vkImage, m_Format, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, GetDepthAspect(m_Format),
                                       1, layerCount);
        frameCmd.Submit(m_DeviceContext->GetGraphicsQueue());
    }

    // The transition above went through a one-shot command buffer the texture never saw.
    m_Texture->SetLayout(VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);

    m_Initialized = true;
}

void FVkDepthTarget::Recreate(VkExtent2D extent, VkSampleCountFlagBits sampleCount, bool sampled, uint32_t layerCount)
{
    assert(m_DeviceContext);
    assert(m_ImmediateCommandPoolContext);
    Create(m_DeviceContext, m_ImmediateCommandPoolContext, extent, sampleCount, sampled, layerCount);
}

void FVkDepthTarget::Destroy()
{
    m_Texture.reset();
    m_Format = VK_FORMAT_UNDEFINED;
    m_Extent = {0, 0};
    m_SampleCount = VK_SAMPLE_COUNT_1_BIT;
    m_Sampled = false;
    m_LayerCount = 1;
    m_Initialized = false;
}

VkImageView FVkDepthTarget::GetImageView() const
{
    return m_Texture ? m_Texture->GetImageView() : VK_NULL_HANDLE;
}

VkImage FVkDepthTarget::GetImage() const
{
    return m_Texture ? m_Texture->GetImage() : VK_NULL_HANDLE;
}

VkImageLayout FVkDepthTarget::GetLayout() const
{
    return m_Texture ? m_Texture->GetLayout() : VK_IMAGE_LAYOUT_UNDEFINED;
}

void FVkDepthTarget::TransitionTo(VkCommandBuffer cmd, VkImageLayout newLayout)
{
    assert(m_Texture);
    m_Texture->TransitionTo(cmd, newLayout);
}
