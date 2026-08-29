#include "FVkGBuffer.h"

FVkGBuffer::FVkGBuffer(VkDevice device, VkPhysicalDevice physicalDevice, FVkMemoryTracker& memoryTracker, uint32_t width, uint32_t height)
    : m_Device(device)
    , m_PhysicalDevice(physicalDevice)
    , m_MemoryTracker(memoryTracker)
    , m_Width(width)
    , m_Height(height)
{
    createTexture(position, VK_FORMAT_R16G16B16A16_SFLOAT);
    createTexture(normal, VK_FORMAT_R16G16B16A16_SFLOAT);
    createTexture(albedo, VK_FORMAT_R8G8B8A8_UNORM);
}

FVkGBuffer::~FVkGBuffer()
{
}

void FVkGBuffer::Resize(uint32_t width, uint32_t height)
{
    m_Width = width;
    m_Height = height;

    const VkExtent3D extent{width, height, 1};
    for (FVkTexture* texture : {&position, &normal, &albedo})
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

void FVkGBuffer::createTexture(FVkTexture& texture, VkFormat format)
{
    // Written as an attachment by the G-buffer pass, read back by the lighting pass.
    const FVkTextureDesc desc = FVkTextureDesc::ColorTarget({m_Width, m_Height}, format, VK_SAMPLE_COUNT_1_BIT, true);

    const FVkTextureContext textureContext{m_Device, m_PhysicalDevice, &m_MemoryTracker};
    texture.Create(textureContext, desc);

    texture.CreateImageView();
}
