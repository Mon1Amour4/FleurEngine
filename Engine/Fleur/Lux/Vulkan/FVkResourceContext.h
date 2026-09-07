#pragma once

#include <vulkan/vulkan.h>

class FVkMemoryTracker;

// Non-owning allocation dependencies shared by buffers and textures.
// The device and memory tracker must outlive every resource using this context.
struct FVkResourceContext
{
    VkDevice device{VK_NULL_HANDLE};
    VkPhysicalDevice physicalDevice{VK_NULL_HANDLE};
    FVkMemoryTracker* memoryTracker{nullptr};
};
