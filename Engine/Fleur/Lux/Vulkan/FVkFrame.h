#pragma once

#include <vulkan/vulkan.h>

#include <array>
#include <cstddef>
#include <cstdint>

#include <Fleur/Math/Math.hpp>

#include "shared/constants.h"

#include "DescriptorPoolAllocator.h"
#include "FVkBuffer.h"
#include "FVkCommand.h"
#include "FVkMemoryTracker.h"
#include "FVkTexture.h"

// The cascade matrices the shadow pass writes and the opaque pass reads back. One per frame
// in flight, so it lives here rather than beside the renderer. The layout is matched by the
// shader, hence the padding and the assertions.
struct DirectionalShadowMatrices
{
    std::array<Fleur::Mat4, FL_MAX_CASCADE_COUNT> lightSpaceMatrices{};
    uint32_t cascadeCount = 0;
    uint32_t padding[3]{};
    std::array<Fleur::Vec4, 4> cascadeSplits{};
};

static_assert(sizeof(DirectionalShadowMatrices) == 1104);
static_assert(offsetof(DirectionalShadowMatrices, lightSpaceMatrices) == 0);
static_assert(offsetof(DirectionalShadowMatrices, cascadeCount) == 1024);
static_assert(offsetof(DirectionalShadowMatrices, cascadeSplits) == 1040);

// Per-frame scene data and the descriptor sets that point at it. The sets are allocated by
// the renderer, because their layouts belong to passes and a frame knows nothing about
// passes; the buffers are owned here.
struct FVkFrameSceneResources
{
    VkDescriptorSet m_ShadowMapDescriptorSet{VK_NULL_HANDLE};
    VkDescriptorSet m_DirectionalShadowMatricesDescriptor{VK_NULL_HANDLE};
    FVkBuffer m_DirectionalShadowMatricesBuffer;

    FVkBuffer m_SceneDataBuffer;
    VkDescriptorSet m_SceneDataDescriptor{VK_NULL_HANDLE};

    FVkBuffer m_SceneNodeTransformsStorageBuffer;
    VkDescriptorSet m_SceneNodeTransformsDescriptor{VK_NULL_HANDLE};

    VkDescriptorSet m_positionDescriptor{VK_NULL_HANDLE};
    VkDescriptorSet m_NormalDescriptor{VK_NULL_HANDLE};
    VkDescriptorSet m_albedoDescriptor{VK_NULL_HANDLE};
};

// What a frame needs to build its own resources. Passed in rather than reached for, so the
// frame does not depend on the renderer.
struct FVkFrameContext
{
    VkDevice device{VK_NULL_HANDLE};
    VkPhysicalDevice physicalDevice{VK_NULL_HANDLE};
    FVkMemoryTracker* memoryTracker{nullptr};
    uint32_t graphicsQueueFamilyIndex{0};
    // Sizes the descriptor pool; each frame allocates its own sets from it.
    uint32_t framesInFlight{1};
};

// Everything that exists once per frame in flight: its command recording, its
// CPU/GPU synchronisation, its scene buffers and its shadow map.
//
// Members stay public. The renderer drives them directly at some twenty sites during a
// frame, and wrapping a resource bundle in getters would buy nothing. What this type does
// own is their lifetime.
//
// Special members are left implicit: m_Frames is a std::vector sized once with resize(),
// which needs the move constructor. The vector is filled before anything takes a reference
// into it and never grows again, so the handles below are never left in two places at once.
struct FVkFrame
{
    // Creates the command pool and buffer, the fence and the acquire semaphore, the scene
    // buffers and the descriptor pool. The shadow map is not created here: it is a depth
    // attachment built the same way as the renderer's other ones, and it is rebuilt on resize
    // when the cascade count changes.
    void Init(const FVkFrameContext& context);
    void Destroy(VkDevice device);

    FVkCommandPool m_CommandPools;
    FVkCommandBuffer m_CommandBuffers;
    VkFence m_InFlightFences{VK_NULL_HANDLE};
    VkSemaphore m_ImagesAvailable{VK_NULL_HANDLE};

    FVkTexture m_DirectionalLightShadowMap;

    // Persistent frame descriptors: scene UBO/SSBO and shadow maps.
    vk::abstraction::DescriptorAllocator frameDescriptors;
    FVkFrameSceneResources scene;
};
