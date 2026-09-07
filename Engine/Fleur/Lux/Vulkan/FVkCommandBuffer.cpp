#include "FVkCommand.h"

#include <limits>
#include <utility>

#include "FVkDynamicRendering.h"

#include "VkHelper.h"
FVkCommandBuffer::FVkCommandBuffer()
    : m_Device(VK_NULL_HANDLE)
    , m_CommandPool(VK_NULL_HANDLE)
    , m_CommandBuffer(VK_NULL_HANDLE)
{
}
FVkCommandBuffer::~FVkCommandBuffer()
{
    if (m_CommandPool && m_CommandBuffer)
        vkFreeCommandBuffers(m_Device, m_CommandPool, 1, &m_CommandBuffer);
}

FVkCommandBuffer::FVkCommandBuffer(FVkCommandBuffer&& other) noexcept
    : FVkCommandBuffer()
{
    *this = std::move(other);
}

FVkCommandBuffer& FVkCommandBuffer::operator=(FVkCommandBuffer&& other) noexcept
{
    if (this != &other)
    {
        if (m_CommandPool && m_CommandBuffer)
            vkFreeCommandBuffers(m_Device, m_CommandPool, 1, &m_CommandBuffer);
        m_Device = std::exchange(other.m_Device, VK_NULL_HANDLE);
        m_CommandPool = std::exchange(other.m_CommandPool, VK_NULL_HANDLE);
        m_CommandBuffer = std::exchange(other.m_CommandBuffer, VK_NULL_HANDLE);
    }
    return *this;
}

void FVkCommandBuffer::Init(VkDevice device, VkCommandPool pool, VkCommandBufferLevel level)
{
    if (m_CommandBuffer != VK_NULL_HANDLE)
        throw std::logic_error("FVkCommandBuffer::Init: already initialized");
    if (device == VK_NULL_HANDLE || pool == VK_NULL_HANDLE)
        throw std::invalid_argument("FVkCommandBuffer::Init: device and pool are required");
    if (level != VK_COMMAND_BUFFER_LEVEL_PRIMARY)
        throw std::invalid_argument("FVkCommandBuffer::Init: only primary buffers are supported");

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = pool;
    allocInfo.level = level;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer buffer = VK_NULL_HANDLE;
    VK_CHECK(vkAllocateCommandBuffers(device, &allocInfo, &buffer));
    m_Device = device;
    m_CommandPool = pool;
    m_CommandBuffer = buffer;
}

void FVkCommandBuffer::Reset()
{
    VK_CHECK(vkResetCommandBuffer(m_CommandBuffer, 0));
}

void FVkCommandBuffer::Begin()
{
    VkCommandBufferBeginInfo beginInfo = {.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .pNext = nullptr, .flags = 0, .pInheritanceInfo = nullptr};

    VK_CHECK(vkBeginCommandBuffer(m_CommandBuffer, &beginInfo));
}
void FVkCommandBuffer::End()
{
    VK_CHECK(vkEndCommandBuffer(m_CommandBuffer));
}

void FVkCommandBuffer::BindPipeline(VkPipeline pipeline)
{
    vkCmdBindPipeline(m_CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
}

void FVkCommandBuffer::SetViewport(VkViewport viewport)
{
    vkCmdSetViewport(m_CommandBuffer, 0, 1, &viewport);
}

void FVkCommandBuffer::SetScissors(VkRect2D scissors)
{
    vkCmdSetScissor(m_CommandBuffer, 0, 1, &scissors);
}

void FVkCommandBuffer::BindVertexBuffer(VkBuffer buffer, VkDeviceSize offsetBytes)
{
    vkCmdBindVertexBuffers(m_CommandBuffer, 0, 1, &buffer, &offsetBytes);
}

void FVkCommandBuffer::BindIndexBuffer(VkBuffer buffer, VkIndexType indexType, VkDeviceSize offsetBytes)
{
    vkCmdBindIndexBuffer(m_CommandBuffer, buffer, offsetBytes, indexType);
}

void FVkCommandBuffer::BindDescriptorSets(VkPipelineLayout pipelineLayout, std::span<const VkDescriptorSet> descriptorSets, uint32_t firstSet)
{
    if (descriptorSets.empty())
        return;
    if (descriptorSets.size() > std::numeric_limits<uint32_t>::max() - firstSet)
        throw std::out_of_range("FVkCommandBuffer::BindDescriptorSets: set range overflows");
    vkCmdBindDescriptorSets(m_CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, firstSet,
                            static_cast<uint32_t>(descriptorSets.size()), descriptorSets.data(), 0, nullptr);
}

void FVkCommandBuffer::CmdBeginDebugLabel(PFN_vkCmdBeginDebugUtilsLabelEXT func, const char* name)
{
    if (!func)
        return;

    VkDebugUtilsLabelEXT label{};
    label.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
    label.pLabelName = name;

    func(m_CommandBuffer, &label);
}

void FVkCommandBuffer::CmdEndDebugLabel(PFN_vkCmdEndDebugUtilsLabelEXT func)
{
    if (!func)
        return;

    func(m_CommandBuffer);
}

void FVkCommandBuffer::Draw(uint32_t count, uint32_t vertexStart)
{
    vkCmdDraw(m_CommandBuffer, count, 1, vertexStart, 0);
}

void FVkCommandBuffer::DrawIndexed(uint32_t indexCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t instanceCount, uint32_t firstInstance)
{
    vkCmdDrawIndexed(m_CommandBuffer, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
}

void FVkCommandBuffer::BeginRendering(const FBeginRenderingDesc& desc)
{
    ::BeginRendering(m_CommandBuffer, desc);
}

void FVkCommandBuffer::EndRendering()
{
    vkCmdEndRendering(m_CommandBuffer);
}
