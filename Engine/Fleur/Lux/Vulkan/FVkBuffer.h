#pragma once

#include <vulkan/vulkan.h>

#include "FVkMemoryTracker.h"

class FVkBuffer
{
public:
    FVkBuffer();
    ~FVkBuffer();

    FVkBuffer(const FVkBuffer&) = delete;
    FVkBuffer& operator=(const FVkBuffer&) = delete;
    FVkBuffer(FVkBuffer&& other) noexcept;
    FVkBuffer& operator=(FVkBuffer&& other) noexcept;

    void Destroy();

    // Creates a usable buffer or throws; device and tracker must outlive it.
    void Init(VkDevice device, VkPhysicalDevice physicalDevice, FVkMemoryTracker& memoryTracker, FVkAllocationCategory category,
              VkBufferUsageFlags usage, VkDeviceSize sizeBytes, VkDeviceSize strideSize);

    // Writes bytes at an offset; extends the cursor if needed.
    void Write(const void* data, VkDeviceSize sizeBytes, VkDeviceSize offsetBytes = 0);
    // Appends count elements of StrideBytes(); returns their byte offset.
    [[nodiscard]] VkDeviceSize Append(const void* data, uint64_t count);

    // Resets the cursor without clearing the buffer.
    inline void ResetCursor()
    {
        m_CurrentSizeBytes = 0;
    }

    inline uint64_t Size() const
    {
        return m_SizeBytes;
    }
    inline uint64_t CurrentSize() const
    {
        return m_CurrentSizeBytes;
    }
    inline uint32_t StrideBytes() const
    {
        return m_StrideSizeBytes;
    }
    inline VkBuffer& GetBuffer()
    {
        return m_VkBuffer;
    }

private:
    // Maps the whole buffer; requires successful Init and no subsequent Destroy.
    void* Map();
    void Unmap();

    VkDevice m_Device;
    FVkMemoryTracker* m_MemoryTracker;

    uint64_t m_SizeBytes;
    uint64_t m_CurrentSizeBytes;
    uint32_t m_StrideSizeBytes;

    VkBuffer m_VkBuffer;
    VkDeviceMemory m_Memory;

    VkMemoryPropertyFlags m_MemoryUsage;
    void* m_MappedMemory;

    void moveFrom(FVkBuffer&& other) noexcept;
};
