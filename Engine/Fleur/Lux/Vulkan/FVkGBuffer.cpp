#include "FVkGBuffer.h"

FVkGBuffer::FVkGBuffer(VkDevice device, VkPhysicalDevice physicalDevice, FVkMemoryTracker& memoryTracker, uint32_t width, uint32_t height,
                       VkFormat depthFormat)
    : m_Device(device)
    , m_PhysicalDevice(physicalDevice)
    , m_MemoryTracker(memoryTracker)
    , m_Width(width)
    , m_Height(height)
{
    createTexture(position, VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_ASPECT_COLOR_BIT);
    createTexture(normal, VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_ASPECT_COLOR_BIT);
    createTexture(albedo, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
    createTexture(depth, depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);
}

FVkGBuffer::~FVkGBuffer()
{
}

void FVkGBuffer::Resize(uint32_t width, uint32_t height)
{
    m_Width = width;
    m_Height = height;

    const VkExtent3D extent{width, height, 1};
    for (FVkTexture* texture : {&position, &normal, &albedo, &depth})
    {
        texture->Recreate(extent);
        texture->CreateImageView();
    }
}

void FVkGBuffer::TransitionColorTargets(VkCommandBuffer cmd, VkImageLayout newLayout)
{
    position.TransitionTo(cmd, newLayout);
    normal.TransitionTo(cmd, newLayout);
    albedo.TransitionTo(cmd, newLayout);
}

void FVkGBuffer::createTexture(FVkTexture& texture, VkFormat format, VkImageAspectFlags aspect)
{
    const bool isDepth = (aspect & VK_IMAGE_ASPECT_DEPTH_BIT) != 0;
    const VkExtent2D extent{m_Width, m_Height};

    // Both halves of the G-buffer are written as attachments and read back by the
    // lighting pass, so both are created sampled.
    FVkTextureDesc desc = isDepth ? FVkTextureDesc::DepthTarget(extent, format, VK_SAMPLE_COUNT_1_BIT, true)
                                  : FVkTextureDesc::ColorTarget(extent, format, VK_SAMPLE_COUNT_1_BIT, true);
    desc.aspect = aspect;

    const FVkTextureContext textureContext{m_Device, m_PhysicalDevice, &m_MemoryTracker};
    texture.Create(textureContext, desc);

    texture.CreateImageView();
}
