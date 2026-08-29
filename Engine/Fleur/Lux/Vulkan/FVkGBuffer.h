#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>

#include "FVkMemoryTracker.h"
#include "FVkTexture.h"

// The deferred pass writes position/normal/albedo here and the lighting pass samples them
// back. The depth target is created but the pass currently uses the renderer's own depth
// attachment instead.
class FVkGBuffer
{
public:
    FVkGBuffer(VkDevice device, VkPhysicalDevice physicalDevice, FVkMemoryTracker& memoryTracker, uint32_t width, uint32_t height, VkFormat depthFormat);
    ~FVkGBuffer();

    FVkGBuffer(const FVkGBuffer&) = delete;
    FVkGBuffer& operator=(const FVkGBuffer&) = delete;

    VkViewport GetViewport() const
    {
        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(m_Width);
        viewport.height = static_cast<float>(m_Height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        return viewport;
    }
    VkRect2D GetRenderArea() const
    {
        VkRect2D renderArea{};
        renderArea.offset = {0, 0};
        renderArea.extent = {m_Width, m_Height};
        return renderArea;
    }
    const FVkTexture& GetPositionTexture() const
    {
        return position;
    }
    const FVkTexture& GetNormalTexture() const
    {
        return normal;
    }
    const FVkTexture& GetAlbedoTexture() const
    {
        return albedo;
    }
    // The three colour targets are always written and sampled as a set, so they move
    // through layouts together. Each one tracks its own state; this just drives all three.
    void TransitionColorTargets(VkCommandBuffer cmd, VkImageLayout newLayout);

    // Rebuilds every attachment at the new size. Every image view changes, so any
    // descriptor set that samples the G-buffer has to be written again afterwards.
    void Resize(uint32_t width, uint32_t height);

    const FVkTexture& GetDepthTexture() const
    {
        return depth;
    }

private:
    VkDevice m_Device;
    VkPhysicalDevice m_PhysicalDevice;
    FVkMemoryTracker& m_MemoryTracker;

    uint32_t m_Width;
    uint32_t m_Height;

    FVkTexture position;
    FVkTexture normal;
    FVkTexture albedo;  // Color + Specular
    FVkTexture depth;

    void createTexture(FVkTexture& texture, VkFormat format, VkImageAspectFlags aspect);
};
