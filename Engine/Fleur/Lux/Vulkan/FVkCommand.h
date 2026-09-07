#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <span>

struct FBeginRenderingDesc;

class FVkCommandPool
{
public:
    FVkCommandPool() = default;
    ~FVkCommandPool();

    FVkCommandPool(const FVkCommandPool&) = delete;
    FVkCommandPool& operator=(const FVkCommandPool&) = delete;
    FVkCommandPool(FVkCommandPool&& other) noexcept;
    // Release the destination's command-buffer wrappers before replacing its pool.
    FVkCommandPool& operator=(FVkCommandPool&& other) noexcept;

    // Creates the pool once; device must outlive it.
    void Init(VkDevice device, VkCommandPoolCreateFlags flags, uint32_t queueFamilyIndex);
    // Resets all command buffers; their GPU work must be finished.
    void Reset();

    inline VkCommandPool GetCommandPool() const
    {
        return m_CommandPool;
    }

private:
    VkCommandPool m_CommandPool{VK_NULL_HANDLE};
    VkDevice m_Device{VK_NULL_HANDLE};
};

class FVkCommandBuffer
{
public:
    FVkCommandBuffer();
    ~FVkCommandBuffer();

    FVkCommandBuffer(const FVkCommandBuffer&) = delete;
    FVkCommandBuffer& operator=(const FVkCommandBuffer&) = delete;
    FVkCommandBuffer(FVkCommandBuffer&& other) noexcept;
    // Previous GPU work must finish before freeing or replacing this buffer.
    FVkCommandBuffer& operator=(FVkCommandBuffer&& other) noexcept;

    // Creates a primary buffer once; device and pool must outlive it.
    void Init(VkDevice device, VkCommandPool pool, VkCommandBufferLevel level = VK_COMMAND_BUFFER_LEVEL_PRIMARY);

    // Requires a pool with RESET_COMMAND_BUFFER_BIT and finished GPU work.
    void Reset();
    // Records commands; waiting for previous GPU work is the caller's responsibility.
    void Begin();
    void End();

    void BindPipeline(VkPipeline pipeline);

    void SetViewport(VkViewport viewport);
    void SetScissors(VkRect2D scissors);

    void BindVertexBuffer(VkBuffer buffer, VkDeviceSize offsetBytes = 0);
    void BindIndexBuffer(VkBuffer buffer, VkIndexType indexType, VkDeviceSize offsetBytes = 0);
    void BindDescriptorSets(VkPipelineLayout pipelineLayout, std::span<const VkDescriptorSet> descriptorSets, uint32_t firstSet = 0);

    void CmdBeginDebugLabel(PFN_vkCmdBeginDebugUtilsLabelEXT func, const char* name);
    void CmdEndDebugLabel(PFN_vkCmdEndDebugUtilsLabelEXT func);

    template <typename T>
    void PushConstant(VkPipelineLayout pipelineLayout, VkShaderStageFlags shaderStage, const T& constant)
    {
        vkCmdPushConstants(m_CommandBuffer, pipelineLayout, shaderStage, 0, sizeof(T), &constant);
    }

    void Draw(uint32_t count, uint32_t vertexStart = 0);
    void DrawIndexed(uint32_t indexCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t instanceCount, uint32_t firstInstance);

    void BeginRendering(const FBeginRenderingDesc& desc);
    void EndRendering();

    // Borrowed handle; the wrapper retains ownership.
    inline VkCommandBuffer GetCommandBuffer() const
    {
        return m_CommandBuffer;
    }

private:
    VkDevice m_Device;
    VkCommandPool m_CommandPool;
    VkCommandBuffer m_CommandBuffer;
};

class FVkSingleTimeCommandBuffer
{
public:
    FVkSingleTimeCommandBuffer(VkDevice device, VkCommandPool pool);
    ~FVkSingleTimeCommandBuffer();

    void TransitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout, VkImageAspectFlags aspectMask,
                               uint32_t mipMapCount, uint32_t layerCount);
    void CopyBufferToImage(VkBuffer buffer, VkImage image, VkExtent2D imageExtent, uint32_t layerSize, uint32_t layerCount);
    void CopyBufferToImage(VkBuffer buffer, VkImage image, VkExtent3D imageExtent, uint32_t layerSize, uint32_t layerCount);
    void Submit(VkQueue queue);

    void GenerateMipMaps(VkPhysicalDevice physicalDevice, VkImage image, VkFormat imageFormat, int32_t texWidth, int32_t texHeight, uint32_t mipLevels);

    inline VkCommandBuffer GetCommandBuffer()
    {
        return m_CommandBuffer;
    }

private:
    VkDevice m_Device;
    VkCommandPool m_CommandPool;
    VkCommandBuffer m_CommandBuffer;
    VkFence m_Fence;
};
