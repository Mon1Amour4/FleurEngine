#include "FVkCommand.h"
#include <gtest/gtest.h>
#include <stdexcept>
#include <type_traits>
#include <utility>

static_assert(!std::is_copy_constructible_v<FVkCommandPool>);
static_assert(!std::is_copy_assignable_v<FVkCommandPool>);
static_assert(std::is_nothrow_move_constructible_v<FVkCommandPool>);
static_assert(std::is_nothrow_move_assignable_v<FVkCommandPool>);
static_assert(!std::is_copy_constructible_v<FVkCommandBuffer>);

namespace {
unsigned livePools, resetCalls, nextPool;
VkResult createResult, resetResult;
VkCommandPoolCreateFlags lastFlags;
uint32_t lastFamily;
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateCommandPool(VkDevice, const VkCommandPoolCreateInfo* info, const VkAllocationCallbacks*, VkCommandPool* pool) {
    lastFlags = info->flags; lastFamily = info->queueFamilyIndex;
    if (createResult == VK_SUCCESS) { ++livePools; *pool = reinterpret_cast<VkCommandPool>(static_cast<uintptr_t>(++nextPool)); }
    return createResult;
}
VKAPI_ATTR void VKAPI_CALL vkDestroyCommandPool(VkDevice, VkCommandPool pool, const VkAllocationCallbacks*) { if (pool) --livePools; }
VKAPI_ATTR VkResult VKAPI_CALL vkResetCommandPool(VkDevice, VkCommandPool, VkCommandPoolResetFlags) { ++resetCalls; return resetResult; }

class VulkanCommandPool : public testing::Test {
protected:
    VkDevice device = reinterpret_cast<VkDevice>(1);
    void SetUp() override { livePools = resetCalls = nextPool = 0; createResult = resetResult = VK_SUCCESS; }
    void TearDown() override { EXPECT_EQ(livePools, 0); }
};
TEST_F(VulkanCommandPool, OwnsPoolAndRejectsReinitialization) {
    FVkCommandPool pool;
    pool.Init(device, VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, 2);
    const auto handle = pool.GetCommandPool();
    EXPECT_THROW(pool.Init(device, 0, 3), std::logic_error);
    EXPECT_EQ(pool.GetCommandPool(), handle);
    EXPECT_EQ(livePools, 1);
}
TEST_F(VulkanCommandPool, AcceptsCombinedFlagsAndResets) {
    FVkCommandPool pool;
    const VkCommandPoolCreateFlags flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool.Init(device, flags, 2);
    EXPECT_EQ(lastFlags, flags);
    EXPECT_EQ(lastFamily, 2);
    pool.Reset();
    EXPECT_EQ(resetCalls, 1);
    resetResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    EXPECT_THROW(pool.Reset(), std::runtime_error);
}
TEST_F(VulkanCommandPool, TransfersOwnershipOnMove) {
    FVkCommandPool source;
    source.Init(device, 0, 0);
    const auto handle = source.GetCommandPool();
    FVkCommandPool destination(std::move(source));
    EXPECT_EQ(source.GetCommandPool(), VK_NULL_HANDLE);
    EXPECT_EQ(destination.GetCommandPool(), handle);
    FVkCommandPool assigned;
    assigned.Init(device, 0, 0);
    assigned = std::move(destination);
    EXPECT_EQ(destination.GetCommandPool(), VK_NULL_HANDLE);
    EXPECT_EQ(assigned.GetCommandPool(), handle);
    EXPECT_EQ(livePools, 1);
}
TEST_F(VulkanCommandPool, FailedCreationCanBeRetried) {
    FVkCommandPool pool;
    EXPECT_THROW(pool.Init(VK_NULL_HANDLE, 0, 0), std::invalid_argument);
    createResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    EXPECT_THROW(pool.Init(device, 0, 0), std::runtime_error);
    EXPECT_EQ(pool.GetCommandPool(), VK_NULL_HANDLE);
    createResult = VK_SUCCESS;
    pool.Init(device, 0, 0);
    EXPECT_EQ(livePools, 1);
}
