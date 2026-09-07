#include "FVkBuffer.h"

#include <cassert>
#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>

#include "VkHelper.h"


FVkBuffer::FVkBuffer()
    : m_Device(nullptr)
    , m_MemoryTracker(nullptr)
    , m_SizeBytes(0)
    , m_CurrentSizeBytes(0)
    , m_StrideSizeBytes(0)
    , m_VkBuffer(nullptr)
    , m_Memory(VK_NULL_HANDLE)
    , m_MemoryUsage(0)
    , m_MappedMemory(nullptr)
{
}

FVkBuffer::FVkBuffer(FVkBuffer&& other) noexcept
{
    moveFrom(std::move(other));
}

FVkBuffer& FVkBuffer::operator=(FVkBuffer&& other) noexcept
{
    if (this != &other)
    {
        Destroy();
        moveFrom(std::move(other));
    }

    return *this;
}

FVkBuffer::~FVkBuffer()
{
    Destroy();
}

void FVkBuffer::Destroy()
{
    if (m_MappedMemory)
    {
        vkUnmapMemory(m_Device, m_Memory);
        m_MappedMemory = nullptr;
    }

    if (m_VkBuffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(m_Device, m_VkBuffer, nullptr);
        m_VkBuffer = VK_NULL_HANDLE;
    }

    if (m_Memory != VK_NULL_HANDLE)
    {
        assert(m_MemoryTracker != nullptr);
        m_MemoryTracker->Free(m_Memory);
        m_Memory = VK_NULL_HANDLE;
    }

    m_Device = VK_NULL_HANDLE;
    m_MemoryTracker = nullptr;
    m_SizeBytes = 0;
    m_CurrentSizeBytes = 0;
    m_StrideSizeBytes = 0;
    m_MemoryUsage = 0;
}

void FVkBuffer::Init(const FVkResourceContext& context, FVkAllocationCategory category,
                     VkBufferUsageFlags usage, VkDeviceSize sizeBytes, VkDeviceSize strideSize)
{
    const VkDevice device = context.device;
    if (context.memoryTracker == nullptr)
        throw std::invalid_argument("FVkBuffer::Init: null memory tracker");
    if (device == VK_NULL_HANDLE)
        throw std::invalid_argument("FVkBuffer::Init: null device");
    if (sizeBytes == 0 || sizeBytes > std::numeric_limits<size_t>::max())
        throw std::invalid_argument("FVkBuffer: invalid buffer size");
    if (strideSize == 0 || strideSize > std::numeric_limits<uint32_t>::max())
        throw std::invalid_argument("FVkBuffer: invalid element stride");
    Destroy();
    m_Device = device;
    m_MemoryTracker = context.memoryTracker;
    m_SizeBytes = sizeBytes;
    m_StrideSizeBytes = strideSize;

    VkBufferCreateInfo bufferInfo = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferInfo.size = sizeBytes;
    bufferInfo.usage = usage;

    try
    {
        VK_CHECK(vkCreateBuffer(m_Device, &bufferInfo, nullptr, &m_VkBuffer));

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(m_Device, m_VkBuffer, &memRequirements);

        m_Memory = m_MemoryTracker->Allocate(memRequirements, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, category);
        if (m_Memory == VK_NULL_HANDLE)
            throw std::runtime_error("FVkBuffer::Init: memory allocation failed");

        VK_CHECK(vkBindBufferMemory(m_Device, m_VkBuffer, m_Memory, 0));
    }
    catch (...)
    {
        // Release anything created before the failure.
        Destroy();
        throw;
    }
}

void FVkBuffer::moveFrom(FVkBuffer&& other) noexcept
{
    m_Device = other.m_Device;
    m_MemoryTracker = other.m_MemoryTracker;
    m_SizeBytes = other.m_SizeBytes;
    m_CurrentSizeBytes = other.m_CurrentSizeBytes;
    m_StrideSizeBytes = other.m_StrideSizeBytes;
    m_VkBuffer = other.m_VkBuffer;
    m_Memory = other.m_Memory;
    m_MemoryUsage = other.m_MemoryUsage;
    m_MappedMemory = other.m_MappedMemory;

    other.m_Device = VK_NULL_HANDLE;
    other.m_MemoryTracker = nullptr;
    other.m_VkBuffer = VK_NULL_HANDLE;
    other.m_Memory = VK_NULL_HANDLE;
    other.m_MappedMemory = nullptr;
    other.m_SizeBytes = 0;
    other.m_CurrentSizeBytes = 0;
    other.m_StrideSizeBytes = 0;
    other.m_MemoryUsage = 0;
}

void FVkBuffer::Write(const void* data, VkDeviceSize sizeBytes, VkDeviceSize offsetBytes)
{
    // Subtraction avoids overflowing offset + size during validation.
    if (offsetBytes > m_SizeBytes || sizeBytes > m_SizeBytes - offsetBytes)
        throw std::out_of_range("FVkBuffer::Write: range exceeds buffer capacity");
    if (sizeBytes == 0)
        return;
    if (data == nullptr)
        throw std::invalid_argument("FVkBuffer::Write: null data");

    const bool wasMapped = m_MappedMemory != nullptr;
    auto* destination = static_cast<unsigned char*>(Map()) + offsetBytes;
    std::memcpy(destination, data, static_cast<size_t>(sizeBytes));
    if (!wasMapped)
        Unmap();
    m_CurrentSizeBytes = std::max(m_CurrentSizeBytes, offsetBytes + sizeBytes);
}

VkDeviceSize FVkBuffer::Append(const void* data, uint64_t count)
{
    const VkDeviceSize offset = m_CurrentSizeBytes;
    if (count == 0)
        return offset;
    if (m_StrideSizeBytes == 0)
        throw std::logic_error("FVkBuffer::Append: buffer is not initialized");
    // Check element count before multiplying it by the stride.
    if (offset > m_SizeBytes || count > (m_SizeBytes - offset) / m_StrideSizeBytes)
        throw std::out_of_range("FVkBuffer::Append: elements exceed buffer capacity");
    Write(data, count * m_StrideSizeBytes, offset);
    return offset;
}

void* FVkBuffer::Map()
{
    if (m_MappedMemory)
        return m_MappedMemory;

    void* mapped = nullptr;
    VK_CHECK(vkMapMemory(m_Device, m_Memory, 0, m_SizeBytes, 0, &mapped));
    m_MappedMemory = mapped;

    return m_MappedMemory;
}

void FVkBuffer::Unmap()
{
    if (!m_MappedMemory)
        return;

    vkUnmapMemory(m_Device, m_Memory);
    m_MappedMemory = nullptr;
}
