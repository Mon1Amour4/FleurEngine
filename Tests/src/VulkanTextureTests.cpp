#include "FVkTexture.h"
#include "FVkCommand.h"
#include <stdexcept>
#include <gtest/gtest.h>

namespace {
unsigned images, views;
VkResult viewResult, bindResult;
VkImageViewType lastViewType;
VkExtent3D lastExtent;
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateImage(VkDevice, const VkImageCreateInfo* info, const VkAllocationCallbacks*, VkImage* image)
{ ++images; lastExtent = info->extent; *image = reinterpret_cast<VkImage>(1); return VK_SUCCESS; }
VKAPI_ATTR void VKAPI_CALL vkDestroyImage(VkDevice, VkImage image, const VkAllocationCallbacks*)
{ if (image) { EXPECT_EQ(views, 0); --images; } }
VKAPI_ATTR void VKAPI_CALL vkGetImageMemoryRequirements(VkDevice, VkImage, VkMemoryRequirements* requirements)
{ *requirements = {64, 1, 1}; }
VKAPI_ATTR VkResult VKAPI_CALL vkBindImageMemory(VkDevice, VkImage, VkDeviceMemory, VkDeviceSize) { return bindResult; }
VKAPI_ATTR VkResult VKAPI_CALL vkCreateImageView(VkDevice, const VkImageViewCreateInfo* info, const VkAllocationCallbacks*, VkImageView* view)
{ lastViewType = info->viewType; if (viewResult == VK_SUCCESS) { ++views; *view = reinterpret_cast<VkImageView>(static_cast<uintptr_t>(views)); } return viewResult; }
VKAPI_ATTR void VKAPI_CALL vkDestroyImageView(VkDevice, VkImageView view, const VkAllocationCallbacks*) { if (view) --views; }

// Transfer paths are not exercised by these resource-lifetime tests.
VkImageAspectFlags GetDepthAspect(VkFormat) { return VK_IMAGE_ASPECT_DEPTH_BIT; }
void transitionImageLayout(VkCommandBuffer, VkImage, VkFormat, VkImageLayout, VkImageLayout, VkImageAspectFlags, uint32_t, uint32_t) {}
FVkSingleTimeCommandBuffer::FVkSingleTimeCommandBuffer(VkDevice, VkCommandPool) {}
FVkSingleTimeCommandBuffer::~FVkSingleTimeCommandBuffer() {}
void FVkSingleTimeCommandBuffer::TransitionImageLayout(VkImage, VkFormat, VkImageLayout, VkImageLayout, VkImageAspectFlags, uint32_t, uint32_t) {}
void FVkSingleTimeCommandBuffer::CopyBufferToImage(VkBuffer, VkImage, VkExtent3D, uint32_t, uint32_t) {}
void FVkSingleTimeCommandBuffer::GenerateMipMaps(VkPhysicalDevice, VkImage, VkFormat, int32_t, int32_t, uint32_t) {}
void FVkSingleTimeCommandBuffer::Submit(VkQueue) {}

class VulkanTexture : public testing::Test {
protected:
    FVkMemoryTracker tracker;
    FVkResourceContext context{reinterpret_cast<VkDevice>(1), VK_NULL_HANDLE, &tracker};
    FVkTextureDesc desc = FVkTextureDesc::Sampled({8, 8}, VK_FORMAT_R8G8B8A8_UNORM);
    void SetUp() override { images = views = 0; viewResult = bindResult = VK_SUCCESS; }
    void TearDown() override { EXPECT_EQ(images, 0); EXPECT_EQ(views, 0); }
};
TEST_F(VulkanTexture, CreateIncludesDefaultView) {
    FVkTexture texture;
    texture.Create(context, desc);
    EXPECT_NE(texture.GetImage(), VK_NULL_HANDLE);
    EXPECT_NE(texture.GetImageView(), VK_NULL_HANDLE);
    EXPECT_EQ(views, 1);
    EXPECT_EQ(lastViewType, VK_IMAGE_VIEW_TYPE_2D);
}
TEST_F(VulkanTexture, RecreateReplacesAllViewsAndResetsLayout) {
    FVkTexture texture;
    texture.Create(context, desc);
    texture.CreateView(VK_IMAGE_VIEW_TYPE_2D, 1);
    texture.TransitionTo(reinterpret_cast<VkCommandBuffer>(1), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    EXPECT_EQ(texture.GetLayout(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    texture.Recreate({16, 16, 1});
    EXPECT_NE(texture.GetImageView(), VK_NULL_HANDLE);
    EXPECT_EQ(views, 1);
    EXPECT_EQ(lastExtent.width, 16);
    EXPECT_EQ(texture.GetLayout(), VK_IMAGE_LAYOUT_UNDEFINED);
}
TEST_F(VulkanTexture, ViewFailureReleasesPartialImage) {
    FVkTexture texture;
    viewResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    EXPECT_THROW(texture.Create(context, desc), std::runtime_error);
    EXPECT_EQ(texture.GetImage(), VK_NULL_HANDLE);
    EXPECT_EQ(images, 0);
}
TEST_F(VulkanTexture, BindFailureReleasesPartialImage) {
    FVkTexture texture;
    bindResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    EXPECT_THROW(texture.Create(context, desc), std::runtime_error);
    EXPECT_EQ(images, 0);
}
