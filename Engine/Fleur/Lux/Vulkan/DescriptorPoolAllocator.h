#pragma once

#include <vulkan/vulkan.h>

#include <queue>
#include <span>
#include <vector>

namespace vk::abstraction
{

// Growable descriptor pool. Pool sizing:
//   maxSets = setCount, descriptorCount = ratio * setCount
class DescriptorAllocator
{
public:
    // Descriptors of `type` per one set - array elements, not bindings:
    // `uniform sampler2D tex[1000]` costs ratio 1000.
    struct PoolSizeRatio
    {
        VkDescriptorType type;
        uint32_t ratio;
    };

    //   init(dev, 0, 10, {{UNIFORM_BUFFER, 1}, {COMBINED_IMAGE_SAMPLER, 4}})
    //     -> maxSets = 10, 10 uniform buffers, 40 image samplers
    // Next pools grow 1.5x (clamped 4092); integer truncation keeps 1 at 1.
    void init(VkDevice device, VkDescriptorPoolCreateFlags poolFlags, uint32_t initialSets, std::span<PoolSizeRatio> poolRatios);

    // Resets every pool for reuse - all sets handed out become invalid.
    void clear_pools(VkDevice device);
    // Destroys every pool; GPU must be idle.
    void destroy_pools(VkDevice device);

    // One set of `layout`; new pool created if the current one is full.
    // `pNext` for extension structs (variable descriptor count).
    // Only setsCount == 1 is safe: a single layout and a single set handle.
    [[nodiscard]] VkDescriptorSet allocate(VkDevice device, VkDescriptorSetLayout layout, uint32_t setsCount, void* pNext = nullptr);

private:
    VkDescriptorPool get_pool(VkDevice device);
    VkDescriptorPool create_pool(VkDevice device, uint32_t setCount, std::span<PoolSizeRatio> poolRatios);

    uint32_t m_SetsPerPool;  // maxSets for the next pool
    std::vector<PoolSizeRatio> m_Ratios;
    std::vector<VkDescriptorPool> m_FullPulls;   // out of memory, parked until clear_pools()
    std::vector<VkDescriptorPool> m_ReadyPools;  // still allocatable
    VkDescriptorPoolCreateFlags m_PoolFlags{0};  // e.g. UPDATE_AFTER_BIND_BIT
};

struct DescriptorWriter
{
    std::deque<VkDescriptorImageInfo> imageInfos;
    std::vector<std::vector<VkDescriptorImageInfo>> imageArrayInfos;
    std::deque<VkDescriptorBufferInfo> bufferInfos;
    std::vector<VkWriteDescriptorSet> writes;

    void write_image(int binding, VkImageView image, VkSampler sampler, VkImageLayout layout, VkDescriptorType type);
    void write_image_array(int binding, const VkDescriptorImageInfo* imageInfos, uint32_t imageCount, VkDescriptorType type);
    void write_buffer(int binding, VkBuffer buffer, size_t size, size_t offset, VkDescriptorType type);

    void clear();
    void update_set(VkDevice device, VkDescriptorSet set);
};

}  // namespace vk::abstraction
