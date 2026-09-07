#include "FVkBuffer.h"
#include <array>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <gtest/gtest.h>

// Exercise the real wrapper with deterministic memory and Vulkan failures.
namespace {
std::array<unsigned char, 64> bytes;
VkResult mapResult;
unsigned mapCalls;
bool allocationFails;
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateBuffer(VkDevice, const VkBufferCreateInfo*, const VkAllocationCallbacks*, VkBuffer* buffer)
{ *buffer = reinterpret_cast<VkBuffer>(1); return VK_SUCCESS; }
VKAPI_ATTR void VKAPI_CALL vkDestroyBuffer(VkDevice, VkBuffer, const VkAllocationCallbacks*) {}
VKAPI_ATTR void VKAPI_CALL vkGetBufferMemoryRequirements(VkDevice, VkBuffer, VkMemoryRequirements* requirements)
{ *requirements = {64, 1, 1}; }
VKAPI_ATTR VkResult VKAPI_CALL vkBindBufferMemory(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize) { return VK_SUCCESS; }
VKAPI_ATTR VkResult VKAPI_CALL vkMapMemory(VkDevice, VkDeviceMemory, VkDeviceSize offset, VkDeviceSize, VkMemoryMapFlags, void** mapped)
{ ++mapCalls; if (mapResult == VK_SUCCESS) *mapped = bytes.data() + offset; return mapResult; }
VKAPI_ATTR void VKAPI_CALL vkUnmapMemory(VkDevice, VkDeviceMemory) {}
VkDeviceMemory FVkMemoryTracker::Allocate(const VkMemoryRequirements&, VkMemoryPropertyFlags, FVkAllocationCategory)
{ return allocationFails ? VK_NULL_HANDLE : reinterpret_cast<VkDeviceMemory>(1); }
void FVkMemoryTracker::Free(VkDeviceMemory) {}

class VulkanBuffer : public testing::Test {
protected:
    FVkMemoryTracker tracker;
    FVkBuffer buffer;
    std::array<unsigned char, 16> data{};
    void SetUp() override {
        bytes.fill(0); data.fill(42); mapCalls = 0; mapResult = VK_SUCCESS; allocationFails = false;
        buffer.Init({reinterpret_cast<VkDevice>(1), VK_NULL_HANDLE, &tracker},
                    FVkAllocationCategory::Buffer, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, 64, 4);
    }
    void TearDown() override { allocationFails = false; }
};

TEST_F(VulkanBuffer, WriteExtendsButNeverShrinksCursor) {
    buffer.Write(data.data(), 8, 8);
    EXPECT_EQ(buffer.CurrentSize(), 16);
    buffer.Write(data.data(), 4, 0);
    EXPECT_EQ(buffer.CurrentSize(), 16);
    buffer.Write(data.data(), 8, 12);
    EXPECT_EQ(buffer.CurrentSize(), 20);
    EXPECT_EQ(bytes[19], 42);
    EXPECT_EQ(bytes[20], 0);
}
TEST_F(VulkanBuffer, AppendUsesStrideAndReturnsByteOffset) {
    buffer.Write(data.data(), 8);
    EXPECT_EQ(buffer.Append(data.data(), 3), 8);
    EXPECT_EQ(buffer.CurrentSize(), 20);
    buffer.ResetCursor();
    EXPECT_EQ(buffer.CurrentSize(), 0);
    EXPECT_EQ(bytes[19], 42);
}
TEST_F(VulkanBuffer, RejectsRangesBeforeMappingOrChangingData) {
    buffer.Write(data.data(), 8);
    const auto before = bytes;
    const auto calls = mapCalls;
    EXPECT_THROW(buffer.Write(data.data(), 8, 60), std::out_of_range);
    EXPECT_THROW(buffer.Write(data.data(), 1, UINT64_MAX), std::out_of_range);
    EXPECT_THROW((void)buffer.Append(data.data(), UINT64_MAX), std::out_of_range);
    EXPECT_THROW((void)buffer.Append(data.data(), 15), std::out_of_range);
    EXPECT_EQ(buffer.CurrentSize(), 8);
    EXPECT_EQ(mapCalls, calls);
    EXPECT_EQ(bytes, before);
}
TEST_F(VulkanBuffer, ExactEndAndEmptyWrites) {
    buffer.Write(data.data(), 4, 60);
    EXPECT_EQ(buffer.CurrentSize(), 64);
    EXPECT_EQ(buffer.Append(nullptr, 0), 64);
    buffer.Write(nullptr, 0);
    EXPECT_EQ(buffer.CurrentSize(), 64);
    EXPECT_THROW((void)buffer.Append(data.data(), 1), std::out_of_range);
}
TEST_F(VulkanBuffer, FailedMapLeavesCursorAndDataUnchanged) {
    const auto before = bytes;
    mapResult = VK_ERROR_MEMORY_MAP_FAILED;
    EXPECT_THROW(buffer.Write(data.data(), 8), std::runtime_error);
    EXPECT_EQ(buffer.CurrentSize(), 0);
    EXPECT_EQ(bytes, before);
    mapResult = VK_SUCCESS;
    buffer.Write(data.data(), 8);
    EXPECT_EQ(buffer.CurrentSize(), 8);
    EXPECT_EQ(bytes[7], 42);
}
TEST_F(VulkanBuffer, RejectsNullData) {
    EXPECT_THROW(buffer.Write(nullptr, 4), std::invalid_argument);
    EXPECT_EQ(mapCalls, 0);
}
TEST_F(VulkanBuffer, InitRejectsNullDevice) {
    FVkBuffer empty;
    EXPECT_THROW(empty.Init({VK_NULL_HANDLE, VK_NULL_HANDLE, &tracker}, FVkAllocationCategory::Buffer,
                            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, 64, 4), std::invalid_argument);
}
TEST_F(VulkanBuffer, InitReportsAllocationFailure) {
    FVkBuffer empty;
    allocationFails = true;
    EXPECT_THROW(empty.Init({reinterpret_cast<VkDevice>(1), VK_NULL_HANDLE, &tracker}, FVkAllocationCategory::Buffer,
                            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, 64, 4), std::runtime_error);
    EXPECT_EQ(empty.GetBuffer(), VK_NULL_HANDLE);
}
