#pragma once

#include <vulkan/vulkan.h>

#include <Fleur/Math/Math.hpp>
#include <memory>
#include <vector>

#include "../shared/constants.h"
#include "FVkBuffer.h"
#include "FVkCommand.h"
#include "FVkDevice.h"
#include "FVkPipeline.h"
#include "FVkShaderProgram.h"
#include "FVkSwapchain.h"

struct OverlayVertex
{
    Fleur::Vec3 pos;
    Fleur::Vec2 uv;
};

struct OverlayPushConstant
{
    Fleur::IVec4 params{-1, 0, 0, 0};  // x = textureIdx, y = sample mode, z = shadow layer
    Fleur::Vec4 color{1.f};
};

class FVkOverlayPass
{
public:
    FVkOverlayPass() = default;
    ~FVkOverlayPass();

    void Create(const FVkDevice* device, const FVkSwapchain* swapchain, VkDescriptorSet texturesDescriptorSet,
                uint32_t shadowMapTextureSlot, VkSampleCountFlagBits sampleCount, VkFormat depthFormat, uint32_t framesInFlight);
    void SetProgram(FVkShaderProgram* overlayProgram);
    void SetShadowMapDescriptorSet(VkDescriptorSet descriptorSet)
    {
        m_ShadowMapDescriptorSet = descriptorSet;
    }
    void SetShadowMapLayer(int32_t layer)
    {
        m_ShadowMapLayer = layer;
    }
    VkDescriptorSetLayout GetShadowMapSetLayout() const
    {
        return m_Program ? m_Program->GetSetLayout(FL_SET_DIRECTIONAL_SHADOW) : VK_NULL_HANDLE;
    }

    void AddQuad(Fleur::Vec2 a, Fleur::Vec2 b, Fleur::Vec2 c, Fleur::Vec2 d, Fleur::Vec4 color);
    void AddQuad(Fleur::Vec2 a, Fleur::Vec2 b, Fleur::Vec2 c, Fleur::Vec2 d, uint32_t textureIdx);
    void AddTriangle(Fleur::Vec2 a, Fleur::Vec2 b, Fleur::Vec2 c, Fleur::Vec4 color);
    void AddTriangle(Fleur::Vec2 a, Fleur::Vec2 b, Fleur::Vec2 c, uint32_t textureIdx);
    void AddShadowMapQuad(Fleur::Vec2 min, Fleur::Vec2 max);

    void Record(FVkCommandBuffer& cmd, uint32_t frameIndex);
    void Clear();

    bool IsInitialized() const
    {
        return m_Initialized;
    }

private:
    struct Material
    {
        int32_t textureIdx{-1};
        int32_t textureSource{0};  // 0 = color, 1 = texture rgba, 2 = texture depth
        Fleur::Vec4 color{Fleur::Vec4(-1, -1, -1, -1)};
    };

    struct DrawInfo
    {
        uint32_t vertexCount;
        uint32_t vertexOffset;
        uint32_t materialIdx;
    };

    bool m_Initialized{false};
    VkDevice m_Device{nullptr};
    FVkDescriptorCapabilities m_DescriptorCapabilities{};
    VkPhysicalDevice m_PhysicalDevice{nullptr};

    FVkShaderProgram* m_Program{nullptr};
    FVkPipeline* m_Pipeline{nullptr};  // borrowed from m_Program
    VkDescriptorSet m_TexturesDescriptorSet{VK_NULL_HANDLE};
    VkDescriptorSet m_ShadowMapDescriptorSet{VK_NULL_HANDLE};
    int32_t m_ShadowMapLayer{0};
    uint32_t m_ShadowMapTextureSlot{0};

    std::vector<FVkBuffer> m_Buffers;
    std::vector<OverlayVertex> m_Geometry;
    std::vector<Material> m_Materials;
    std::vector<DrawInfo> m_DrawInfos;

    VkFormat m_ColorFormat{VK_FORMAT_UNDEFINED};
    VkFormat m_DepthFormat{VK_FORMAT_UNDEFINED};
    VkSampleCountFlagBits m_SampleCount{VK_SAMPLE_COUNT_1_BIT};

    static constexpr uint32_t kMaxVertsPerFrame = 256u * 1024u;
};
