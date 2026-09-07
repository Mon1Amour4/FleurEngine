#include "FVkCommand.h"
#include "FVkDynamicRendering.h"
#include "FVkDebugMessenger.h"
#include <array>
#include <vector>
#include <limits>
#include <gtest/gtest.h>
#include <stdexcept>
#include <utility>

namespace {
unsigned liveBuffers, nextBuffer;
VkResult allocateResult, beginResult, endResult, resetResult;
VkDeviceSize vertexOffsetBytes, indexOffsetBytes;
int32_t drawVertexOffset;
uint32_t descriptorCalls, firstDescriptorSet, colorCount;
std::vector<VkDescriptorSet> boundSets;
std::vector<VkImageView> colorViews;
bool hasDepth;
VkImageView depthView;
}
VKAPI_ATTR VkResult VKAPI_CALL vkAllocateCommandBuffers(VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer* buffer) {
    if (allocateResult == VK_SUCCESS) {
        *buffer = reinterpret_cast<VkCommandBuffer>(static_cast<uintptr_t>(++nextBuffer));
        ++liveBuffers;
    }
    return allocateResult;
}
VKAPI_ATTR void VKAPI_CALL vkFreeCommandBuffers(VkDevice, VkCommandPool, uint32_t count, const VkCommandBuffer*) { liveBuffers -= count; }
VKAPI_ATTR VkResult VKAPI_CALL vkBeginCommandBuffer(VkCommandBuffer, const VkCommandBufferBeginInfo*) { return beginResult; }
VKAPI_ATTR VkResult VKAPI_CALL vkEndCommandBuffer(VkCommandBuffer) { return endResult; }
VKAPI_ATTR VkResult VKAPI_CALL vkResetCommandBuffer(VkCommandBuffer, VkCommandBufferResetFlags) { return resetResult; }
VKAPI_ATTR void VKAPI_CALL vkCmdBindPipeline(VkCommandBuffer, VkPipelineBindPoint, VkPipeline) {}
VKAPI_ATTR void VKAPI_CALL vkCmdSetViewport(VkCommandBuffer, uint32_t, uint32_t, const VkViewport*) {}
VKAPI_ATTR void VKAPI_CALL vkCmdSetScissor(VkCommandBuffer, uint32_t, uint32_t, const VkRect2D*) {}
VKAPI_ATTR void VKAPI_CALL vkCmdBindVertexBuffers(VkCommandBuffer, uint32_t, uint32_t, const VkBuffer*, const VkDeviceSize* offsets) { vertexOffsetBytes = offsets[0]; }
VKAPI_ATTR void VKAPI_CALL vkCmdBindIndexBuffer(VkCommandBuffer, VkBuffer, VkDeviceSize offset, VkIndexType) { indexOffsetBytes = offset; }
VKAPI_ATTR void VKAPI_CALL vkCmdBindDescriptorSets(VkCommandBuffer, VkPipelineBindPoint, VkPipelineLayout, uint32_t firstSet, uint32_t count, const VkDescriptorSet* sets, uint32_t, const uint32_t*) {
    ++descriptorCalls; firstDescriptorSet = firstSet; boundSets.assign(sets, sets + count);
}
VKAPI_ATTR void VKAPI_CALL vkCmdDraw(VkCommandBuffer, uint32_t, uint32_t, uint32_t, uint32_t) {}
VKAPI_ATTR void VKAPI_CALL vkCmdDrawIndexed(VkCommandBuffer, uint32_t, uint32_t, uint32_t, int32_t offset, uint32_t) { drawVertexOffset = offset; }
VKAPI_ATTR void VKAPI_CALL vkCmdBeginRendering(VkCommandBuffer, const VkRenderingInfo* info) {
    colorCount = info->colorAttachmentCount;
    colorViews.clear();
    for (uint32_t i = 0; i < colorCount; ++i) colorViews.push_back(info->pColorAttachments[i].imageView);
    hasDepth = info->pDepthAttachment != nullptr;
    depthView = hasDepth ? info->pDepthAttachment->imageView : VK_NULL_HANDLE;
}
VKAPI_ATTR void VKAPI_CALL vkCmdEndRendering(VkCommandBuffer) {}

class VulkanCommandBuffer : public testing::Test {
protected:
    VkDevice device = reinterpret_cast<VkDevice>(1);
    VkCommandPool pool = reinterpret_cast<VkCommandPool>(2);
    void SetUp() override {
        liveBuffers = nextBuffer = descriptorCalls = 0;
        boundSets.clear(); colorViews.clear();
        allocateResult = beginResult = endResult = resetResult = VK_SUCCESS;
    }
    void TearDown() override { EXPECT_EQ(liveBuffers, 0); }
};
TEST_F(VulkanCommandBuffer, RejectsReinitialization) {
    FVkCommandBuffer buffer;
    buffer.Init(device, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY);
    EXPECT_THROW(buffer.Init(device, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY), std::logic_error);
    EXPECT_EQ(liveBuffers, 1);
}
TEST_F(VulkanCommandBuffer, ReportsRecordingErrors) {
    FVkCommandBuffer buffer;
    buffer.Init(device, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY);
    beginResult = endResult = resetResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    EXPECT_THROW(buffer.Begin(), std::runtime_error);
    EXPECT_THROW(buffer.End(), std::runtime_error);
    EXPECT_THROW(buffer.Reset(), std::runtime_error);
}
TEST_F(VulkanCommandBuffer, FailedAllocationCanBeRetried) {
    FVkCommandBuffer buffer;
    allocateResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    EXPECT_THROW(buffer.Init(device, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY), std::runtime_error);
    EXPECT_EQ(liveBuffers, 0);
    allocateResult = VK_SUCCESS;
    buffer.Init(device, pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY);
    EXPECT_EQ(liveBuffers, 1);
}

TEST_F(VulkanCommandBuffer, RejectsInvalidInitialization) {
    FVkCommandBuffer buffer;
    EXPECT_THROW(buffer.Init(VK_NULL_HANDLE, pool), std::invalid_argument);
    EXPECT_THROW(buffer.Init(device, VK_NULL_HANDLE), std::invalid_argument);
    EXPECT_THROW(buffer.Init(device, pool, VK_COMMAND_BUFFER_LEVEL_SECONDARY), std::invalid_argument);
    EXPECT_EQ(buffer.GetCommandBuffer(), VK_NULL_HANDLE);
    EXPECT_EQ(liveBuffers, 0);
}
TEST_F(VulkanCommandBuffer, TransfersOwnershipAndReleasesDestination) {
    FVkCommandBuffer source;
    source.Init(device, pool);
    const auto handle = source.GetCommandBuffer();
    FVkCommandBuffer moved(std::move(source));
    EXPECT_EQ(source.GetCommandBuffer(), VK_NULL_HANDLE);
    EXPECT_EQ(moved.GetCommandBuffer(), handle);
    FVkCommandBuffer destination;
    destination.Init(device, pool);
    destination = std::move(moved);
    EXPECT_EQ(moved.GetCommandBuffer(), VK_NULL_HANDLE);
    EXPECT_EQ(std::as_const(destination).GetCommandBuffer(), handle);
    EXPECT_EQ(liveBuffers, 1);
    destination = std::move(destination);
    EXPECT_EQ(destination.GetCommandBuffer(), handle);
}
TEST_F(VulkanCommandBuffer, SupportsByteOffsetsAndNegativeVertexOffset) {
    FVkCommandBuffer buffer;
    buffer.Init(device, pool);
    const auto data = reinterpret_cast<VkBuffer>(3);
    buffer.BindVertexBuffer(data, 64);
    buffer.BindIndexBuffer(data, VK_INDEX_TYPE_UINT32, 128);
    buffer.DrawIndexed(3, 2, -4, 1, 0);
    EXPECT_EQ(vertexOffsetBytes, 64);
    EXPECT_EQ(indexOffsetBytes, 128);
    EXPECT_EQ(drawVertexOffset, -4);
}
TEST_F(VulkanCommandBuffer, BindsDescriptorRangeAndSkipsEmptyRange) {
    FVkCommandBuffer buffer;
    buffer.Init(device, pool);
    const auto layout = reinterpret_cast<VkPipelineLayout>(3);
    const std::array sets{reinterpret_cast<VkDescriptorSet>(4), reinterpret_cast<VkDescriptorSet>(5)};
    buffer.BindDescriptorSets(layout, sets, 2);
    EXPECT_EQ(firstDescriptorSet, 2);
    EXPECT_EQ(boundSets, (std::vector<VkDescriptorSet>{sets[0], sets[1]}));
    buffer.BindDescriptorSets(layout, {}, 2);
    EXPECT_EQ(descriptorCalls, 1);
    EXPECT_THROW(buffer.BindDescriptorSets(layout, sets, std::numeric_limits<uint32_t>::max()), std::out_of_range);
    EXPECT_EQ(descriptorCalls, 1);
}
TEST_F(VulkanCommandBuffer, SupportsDepthOnlyAndMultipleColorAttachments) {
    FVkCommandBuffer buffer;
    buffer.Init(device, pool);
    FRenderingDepthAttachmentDesc depth;
    depth.imageView = reinterpret_cast<VkImageView>(6);
    FBeginRenderingDesc desc;
    desc.depthAttachment = &depth;
    buffer.BeginRendering(desc);
    EXPECT_EQ(colorCount, 0);
    EXPECT_TRUE(hasDepth);
    EXPECT_EQ(depthView, depth.imageView);
    buffer.EndRendering();
    FRenderingColorAttachmentDesc colors[2];
    colors[0].imageView = reinterpret_cast<VkImageView>(7);
    colors[1].imageView = reinterpret_cast<VkImageView>(8);
    desc.colorAttachment = colors;
    desc.colorAttachmentCount = 2;
    desc.depthAttachment = nullptr;
    buffer.BeginRendering(desc);
    EXPECT_EQ(colorCount, 2);
    EXPECT_EQ(colorViews, (std::vector<VkImageView>{colors[0].imageView, colors[1].imageView}));
    EXPECT_FALSE(hasDepth);
    buffer.EndRendering();
}

TEST(VulkanCommandDebug, NamesPointerAndIntegerHandlesAndPreservesErrors) {
    const auto callback = +[](VkDevice, const VkDebugUtilsObjectNameInfoEXT* info) -> VkResult {
        EXPECT_EQ(info->objectHandle, 42);
        EXPECT_STREQ(info->pObjectName, "test buffer");
        return VK_ERROR_OUT_OF_HOST_MEMORY;
    };
    const auto device = reinterpret_cast<VkDevice>(1);
    EXPECT_EQ(vk::SetObjectName(callback, device, VK_OBJECT_TYPE_BUFFER, uint64_t{42}, "test buffer"), VK_ERROR_OUT_OF_HOST_MEMORY);
    EXPECT_EQ(vk::SetObjectName(callback, device, VK_OBJECT_TYPE_COMMAND_BUFFER, reinterpret_cast<VkCommandBuffer>(42), "test buffer"), VK_ERROR_OUT_OF_HOST_MEMORY);
    EXPECT_EQ(vk::SetObjectName(nullptr, device, VK_OBJECT_TYPE_BUFFER, uint64_t{42}, "test buffer"), VK_SUCCESS);
    EXPECT_EQ(vk::SetObjectName(callback, device, VK_OBJECT_TYPE_BUFFER, uint64_t{0}, "test buffer"), VK_SUCCESS);
    EXPECT_EQ(vk::SetObjectName(callback, device, VK_OBJECT_TYPE_BUFFER, uint64_t{42}, nullptr), VK_SUCCESS);
}
