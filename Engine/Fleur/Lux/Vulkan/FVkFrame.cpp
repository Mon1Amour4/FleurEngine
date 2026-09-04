#include "FVkFrame.h"

#include <cassert>
#include <vector>

#include "../Graphics.hpp"
#include "VkHelper.h"

void FVkFrame::Init(const FVkFrameContext& context)
{
    assert(context.device != VK_NULL_HANDLE);
    assert(context.memoryTracker != nullptr);

    FVkMemoryTracker& memoryTracker = *context.memoryTracker;

    scene.m_SceneNodeTransformsStorageBuffer.Init(context.device, context.physicalDevice, memoryTracker, FVkAllocationCategory::Buffer,
                                                  VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                                  FL_MAX_NODE_TRANSFORMS * sizeof(Fleur::Mat4) + sizeof(Fleur::Mat4), sizeof(Fleur::Mat4));

    scene.m_DirectionalShadowMatricesBuffer.Init(context.device, context.physicalDevice, memoryTracker, FVkAllocationCategory::Buffer,
                                                 VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, sizeof(DirectionalShadowMatrices),
                                                 sizeof(Fleur::Mat4));

    scene.m_SceneDataBuffer.Init(context.device, context.physicalDevice, memoryTracker, FVkAllocationCategory::Buffer,
                                 VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, sizeof(Fleur::Graphics::SFLSceneDataUBO),
                                 sizeof(Fleur::Mat4));

    std::vector<vk::abstraction::DescriptorAllocator::PoolSizeRatio> poolSizes = {
        {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, context.framesInFlight},          // ssbo
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, context.framesInFlight * 2},      // camera data + directional shadow matrices
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, context.framesInFlight},  // shadowMap
    };
    frameDescriptors.init(context.device, 0, 1000, poolSizes);

    m_CommandPools.Init(context.device, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, context.graphicsQueueFamilyIndex);
    m_CommandBuffers.Init(context.device, m_CommandPools.GetCommandPool(), VK_COMMAND_BUFFER_LEVEL_PRIMARY);

    const VkSemaphoreCreateInfo semaphoreInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VK_CHECK(vkCreateSemaphore(context.device, &semaphoreInfo, nullptr, &m_ImagesAvailable));

    // Signalled, so the first wait on it returns instead of hanging on work never submitted.
    const VkFenceCreateInfo fenceInfo{.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = VK_FENCE_CREATE_SIGNALED_BIT};
    VK_CHECK(vkCreateFence(context.device, &fenceInfo, nullptr, &m_InFlightFences));
}

void FVkFrame::Destroy(VkDevice device)
{
    if (device == VK_NULL_HANDLE)
        return;

    if (m_ImagesAvailable != VK_NULL_HANDLE)
        vkDestroySemaphore(device, m_ImagesAvailable, nullptr);
    if (m_InFlightFences != VK_NULL_HANDLE)
        vkDestroyFence(device, m_InFlightFences, nullptr);

    frameDescriptors.destroy_pools(device);

    m_ImagesAvailable = VK_NULL_HANDLE;
    m_InFlightFences = VK_NULL_HANDLE;
}
