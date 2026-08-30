#pragma once

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>

#include "FVkMemoryTracker.h"
#include "FVkTexture.h"

// The deferred pass writes position/normal/albedo here and the lighting pass samples them back.
class FVkGBuffer
{
public:
    FVkGBuffer(VkDevice device, VkPhysicalDevice physicalDevice, FVkMemoryTracker& memoryTracker, uint32_t width, uint32_t height);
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

    // The pipeline that renders into the G-buffer must declare exactly these formats and this
    // sample count, so it reads them here instead of repeating the literals.
    static constexpr uint32_t kColorAttachmentCount = 3;

    std::array<VkFormat, kColorAttachmentCount> GetColorFormats() const
    {
        return {position.GetDesc().format, normal.GetDesc().format, albedo.GetDesc().format};
    }

    VkSampleCountFlagBits GetSamplesCount() const
    {
        return position.GetDesc().samples;
    }
    // The three colour targets are always written and sampled as a set, so they move
    // through layouts together. Each one tracks its own state; this just drives all three.
    void TransitionColorTargets(VkCommandBuffer cmd, VkImageLayout newLayout);

    // Rebuilds every attachment at the new size. Every image view changes, so any
    // descriptor set that samples the G-buffer has to be written again afterwards.
    void Resize(uint32_t width, uint32_t height);

private:
    VkDevice m_Device;
    VkPhysicalDevice m_PhysicalDevice;
    FVkMemoryTracker& m_MemoryTracker;

    uint32_t m_Width;
    uint32_t m_Height;

    FVkTexture position;
    FVkTexture normal;
    FVkTexture albedo;  // Color + Specular

    void createTexture(FVkTexture& texture, VkFormat format);
};
