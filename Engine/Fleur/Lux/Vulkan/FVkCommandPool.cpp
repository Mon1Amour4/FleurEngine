#include "FVkCommand.h"
#include "VkHelper.h"
#include <utility>

FVkCommandPool::FVkCommandPool(FVkCommandPool&& other) noexcept
    : m_CommandPool(std::exchange(other.m_CommandPool, VK_NULL_HANDLE))
    , m_Device(std::exchange(other.m_Device, VK_NULL_HANDLE))
{
}
FVkCommandPool::~FVkCommandPool()
{
    if (m_CommandPool)
        vkDestroyCommandPool(m_Device, m_CommandPool, nullptr);
}

FVkCommandPool& FVkCommandPool::operator=(FVkCommandPool&& other) noexcept
{
    if (this != &other)
    {
        if (m_CommandPool)
            vkDestroyCommandPool(m_Device, m_CommandPool, nullptr);
        m_CommandPool = std::exchange(other.m_CommandPool, VK_NULL_HANDLE);
        m_Device = std::exchange(other.m_Device, VK_NULL_HANDLE);
    }
    return *this;
}

void FVkCommandPool::Init(VkDevice device, VkCommandPoolCreateFlags flags, uint32_t queueFamilyIndex)
{
    if (m_CommandPool)
        throw std::logic_error("FVkCommandPool::Init: pool is already initialized");
    if (device == VK_NULL_HANDLE)
        throw std::invalid_argument("FVkCommandPool::Init: null device");

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = flags;
    poolInfo.queueFamilyIndex = queueFamilyIndex;

    VkCommandPool pool = VK_NULL_HANDLE;
    VK_CHECK(vkCreateCommandPool(device, &poolInfo, nullptr, &pool));
    m_Device = device;
    m_CommandPool = pool;
}

void FVkCommandPool::Reset()
{
    VK_CHECK(vkResetCommandPool(m_Device, m_CommandPool, 0));
}


