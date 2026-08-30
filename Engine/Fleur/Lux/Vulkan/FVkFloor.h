#pragma once

#include <vulkan/vulkan.h>

#include <memory>

#include <Graphics.hpp>

#include "FVkBuffer.h"
#include "FVkDevice.h"
#include "FVkPipeline.h"
#include "FVkShaderProgram.h"
#include "FVkSwapchain.h"

class FVkFloor
{
public:
    ~FVkFloor();
    void Create(const FVkDevice* device, const FVkSwapchain* swapchain, FVkShaderProgram* program, VkImageView textureView,
                float height, VkSampleCountFlagBits sampleCount, VkFormat depthFormat);

    void SetFloor(VkImageView textureView);
    void SetFloor(VkImageView textureView, float height);

    void Record(VkCommandBuffer commandBuffer, VkDescriptorSet cameraDescriptor, VkExtent2D extent,
                const Fleur::Graphics::SFLCameraData& cameraData);

private:
    struct PushConstants
    {
        // x = grid height
        // y = half quad size
        // z = camera X
        // w = camera Z
        Fleur::Math::Vec4 gridParams;
    };

    VkDevice m_Device{VK_NULL_HANDLE};
    FVkDescriptorCapabilities m_DescriptorCapabilities{};
    FVkShaderProgram* m_Program{nullptr};
    FVkPipeline* m_Pipeline{nullptr};  // borrowed from m_Program
    float m_Height{0.0f};
    VkViewport m_Viewport{};
    VkRect2D m_Scissor{};
};
