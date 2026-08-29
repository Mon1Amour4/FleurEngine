#include "FVkTexture.h"

#include <cassert>
#include <utility>

#include "FVkBuffer.h"
#include "FVkCommand.h"
#include "VkHelper.h"

FVkTexture::~FVkTexture()
{
    Destroy();
}

FVkTexture::FVkTexture(FVkTexture&& other) noexcept
{
    moveFrom(std::move(other));
}

FVkTexture& FVkTexture::operator=(FVkTexture&& other) noexcept
{
    if (this != &other)
    {
        Destroy();
        moveFrom(std::move(other));
    }

    return *this;
}

void FVkTexture::Destroy()
{
    if (m_Context.device != VK_NULL_HANDLE)
    {
        for (VkImageView view : m_ExtraViews) vkDestroyImageView(m_Context.device, view, nullptr);
        vkDestroyImageView(m_Context.device, m_ImageView, nullptr);
        vkDestroyImage(m_Context.device, m_Image, nullptr);
        assert(m_Context.memoryTracker != nullptr);
        m_Context.memoryTracker->Free(m_Memory);
    }

    m_ExtraViews.clear();
    m_Context = {};
    m_Desc = {};
    m_Image = VK_NULL_HANDLE;
    m_ImageView = VK_NULL_HANDLE;
    m_Memory = VK_NULL_HANDLE;
    m_Layout = VK_IMAGE_LAYOUT_UNDEFINED;
}

void FVkTexture::TransitionTo(VkCommandBuffer cmd, VkImageLayout newLayout)
{
    assert(m_Image != VK_NULL_HANDLE);

    transitionImageLayout(cmd, m_Image, m_Desc.format, m_Layout, newLayout, m_Desc.aspect, m_Desc.mipLevels, m_Desc.layerCount);
    m_Layout = newLayout;
}

FVkTextureDesc FVkTextureDesc::Sampled(VkExtent2D extent, VkFormat format, uint32_t mipLevels, uint32_t layerCount)
{
    FVkTextureDesc desc{};
    desc.extent = VkExtent3D{extent.width, extent.height, 1};
    desc.format = format;
    desc.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    desc.mipLevels = mipLevels == 0 ? 1 : mipLevels;
    desc.layerCount = layerCount;
    desc.category = FVkAllocationCategory::Texture;
    // Mip generation blits level N-1 into level N, so the image is a transfer source too.
    desc.usage = desc.mipLevels > 1 ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT
                                    : VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    if (layerCount == 6)
        desc.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;

    return desc;
}

FVkTextureDesc FVkTextureDesc::ColorTarget(VkExtent2D extent, VkFormat format, VkSampleCountFlagBits samples, bool sampled)
{
    FVkTextureDesc desc{};
    desc.extent = VkExtent3D{extent.width, extent.height, 1};
    desc.format = format;
    desc.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    desc.samples = samples;
    desc.category = FVkAllocationCategory::RenderTarget;
    desc.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (sampled ? VK_IMAGE_USAGE_SAMPLED_BIT : 0);

    return desc;
}

FVkTextureDesc FVkTextureDesc::TransientColorTarget(VkExtent2D extent, VkFormat format, VkSampleCountFlagBits samples)
{
    FVkTextureDesc desc{};
    desc.extent = VkExtent3D{extent.width, extent.height, 1};
    desc.format = format;
    desc.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    desc.samples = samples;
    desc.category = FVkAllocationCategory::RenderTarget;
    desc.usage = VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    return desc;
}

FVkTextureDesc FVkTextureDesc::DepthTarget(VkExtent2D extent, VkFormat format, VkSampleCountFlagBits samples, bool sampled, uint32_t layerCount)
{
    FVkTextureDesc desc{};
    desc.extent = VkExtent3D{extent.width, extent.height, 1};
    desc.format = format;
    desc.aspect = GetDepthAspect(format);
    desc.samples = samples;
    desc.layerCount = layerCount;
    desc.category = FVkAllocationCategory::RenderTarget;
    desc.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | (sampled ? VK_IMAGE_USAGE_SAMPLED_BIT : 0);

    return desc;
}

FVkTextureDesc FVkTextureDesc::Volume(VkExtent3D extent, VkFormat format)
{
    FVkTextureDesc desc{};
    desc.extent = extent;
    desc.format = format;
    desc.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    desc.imageType = VK_IMAGE_TYPE_3D;
    desc.category = FVkAllocationCategory::Texture;
    desc.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;

    return desc;
}

VkImage FVkTexture::Create(const FVkTextureContext& context, const FVkTextureDesc& desc)
{
    assert(context.device != VK_NULL_HANDLE);
    assert(context.memoryTracker != nullptr);
    assert(desc.format != VK_FORMAT_UNDEFINED);
    assert(desc.usage != 0);

    Destroy();

    m_Context = context;
    m_Desc = desc;
    m_Layout = VK_IMAGE_LAYOUT_UNDEFINED;

    VkImageCreateInfo createInfo{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .flags = desc.flags,
        .imageType = desc.imageType,
        .format = desc.format,
        .extent = desc.extent,
        .mipLevels = desc.mipLevels,
        .arrayLayers = desc.layerCount,
        .samples = desc.samples,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = desc.usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };

    VK_CHECK(vkCreateImage(m_Context.device, &createInfo, nullptr, &m_Image));

    VkMemoryRequirements memRequirements;
    vkGetImageMemoryRequirements(m_Context.device, m_Image, &memRequirements);

    m_Memory = m_Context.memoryTracker->Allocate(memRequirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, desc.category);
    if (m_Memory == VK_NULL_HANDLE)
    {
        vkDestroyImage(m_Context.device, m_Image, nullptr);
        m_Image = VK_NULL_HANDLE;
        return VK_NULL_HANDLE;
    }

    const VkResult bindResult = vkBindImageMemory(m_Context.device, m_Image, m_Memory, 0);
    if (bindResult != VK_SUCCESS)
    {
        m_Context.memoryTracker->Free(m_Memory);
        m_Memory = VK_NULL_HANDLE;
        vkDestroyImage(m_Context.device, m_Image, nullptr);
        m_Image = VK_NULL_HANDLE;
        VK_CHECK(bindResult);
    }

    return m_Image;
}

VkImage FVkTexture::Recreate(VkExtent3D extent)
{
    // Create destroys first, which clears both of these, so take copies before it runs.
    const FVkTextureContext context = m_Context;
    FVkTextureDesc desc = m_Desc;
    desc.extent = extent;

    return Create(context, desc);
}

VkImageView FVkTexture::CreateImageView()
{
    VkImageViewType viewType = VK_IMAGE_VIEW_TYPE_2D;
    if (m_Desc.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT)
        viewType = VK_IMAGE_VIEW_TYPE_CUBE;
    else if (m_Desc.imageType == VK_IMAGE_TYPE_3D)
        viewType = VK_IMAGE_VIEW_TYPE_3D;
    else if (m_Desc.layerCount > 1)
        viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY;

    // Replacing the primary view rather than leaking the previous one.
    if (m_ImageView != VK_NULL_HANDLE)
    {
        vkDestroyImageView(m_Context.device, m_ImageView, nullptr);
        m_ImageView = VK_NULL_HANDLE;
    }

    m_ImageView = makeView(viewType, m_Desc.layerCount);
    return m_ImageView;
}

VkImageView FVkTexture::CreateView(VkImageViewType viewType, uint32_t layerCount)
{
    return m_ExtraViews.emplace_back(makeView(viewType, layerCount));
}

VkImageView FVkTexture::makeView(VkImageViewType viewType, uint32_t layerCount) const
{
    assert(m_Image != VK_NULL_HANDLE);

    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = m_Image;
    viewInfo.viewType = viewType;
    viewInfo.format = m_Desc.format;
    viewInfo.subresourceRange.aspectMask = m_Desc.aspect;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = m_Desc.mipLevels;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = layerCount;

    VkImageView view = VK_NULL_HANDLE;
    VK_CHECK(vkCreateImageView(m_Context.device, &viewInfo, nullptr, &view));

    return view;
}

void FVkTexture::moveFrom(FVkTexture&& other) noexcept
{
    m_Context = other.m_Context;
    m_Desc = other.m_Desc;
    m_Image = other.m_Image;
    m_ImageView = other.m_ImageView;
    m_ExtraViews = std::move(other.m_ExtraViews);
    m_Memory = other.m_Memory;
    m_Layout = other.m_Layout;

    other.m_ExtraViews.clear();
    other.m_Context = {};
    other.m_Desc = {};
    other.m_Image = VK_NULL_HANDLE;
    other.m_ImageView = VK_NULL_HANDLE;
    other.m_Memory = VK_NULL_HANDLE;
    other.m_Layout = VK_IMAGE_LAYOUT_UNDEFINED;
}

void TransitionTextureNow(const FVkUploadContext& context, FVkTexture& texture, VkImageLayout layout)
{
    assert(texture.GetImage() != VK_NULL_HANDLE);
    assert(context.commandPool != VK_NULL_HANDLE);
    assert(context.queue != VK_NULL_HANDLE);

    const FVkTextureDesc& desc = texture.GetDesc();
    {
        FVkSingleTimeCommandBuffer cmd(context.resources.device, context.commandPool);
        cmd.TransitionImageLayout(texture.GetImage(), desc.format, texture.GetLayout(), layout, desc.aspect, desc.mipLevels, desc.layerCount);
        cmd.Submit(context.queue);
    }

    texture.SetLayout(layout);
}

bool UploadTexture(const FVkUploadContext& context, FVkTexture& texture, const FVkTextureDesc& desc, const void* data, VkDeviceSize dataSize)
{
    assert(data != nullptr);
    assert(dataSize > 0);
    assert(desc.layerCount > 0);
    assert(dataSize % desc.layerCount == 0 && "upload data does not divide evenly into layers");
    assert(context.commandPool != VK_NULL_HANDLE);
    assert(context.queue != VK_NULL_HANDLE);

    const VkImage image = texture.Create(context.resources, desc);
    if (image == VK_NULL_HANDLE)
        return false;

    // The desc the image was built from is the only thing that decides the layer stride,
    // so the copy cannot disagree with the image about how many layers there are.
    const VkDeviceSize layerSize = dataSize / desc.layerCount;

    FVkBuffer stagingBuffer{};
    stagingBuffer.Init(context.resources.device, context.resources.physicalDevice, *context.resources.memoryTracker, FVkAllocationCategory::Staging,
                       VK_BUFFER_USAGE_TRANSFER_SRC_BIT, dataSize, layerSize);
    stagingBuffer.MemCopy(data, dataSize);

    {
        FVkSingleTimeCommandBuffer cmd(context.resources.device, context.commandPool);
        cmd.TransitionImageLayout(image, desc.format, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, desc.aspect, desc.mipLevels,
                                  desc.layerCount);
        cmd.CopyBufferToImage(stagingBuffer.GetBuffer(), image, desc.extent, static_cast<uint32_t>(layerSize), desc.layerCount);

        if (desc.mipLevels > 1)
        {
            // Blits down the chain and leaves every level in SHADER_READ_ONLY_OPTIMAL.
            cmd.GenerateMipMaps(context.resources.physicalDevice, image, desc.format, desc.extent.width, desc.extent.height, desc.mipLevels);
        }
        else
        {
            cmd.TransitionImageLayout(image, desc.format, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, desc.aspect,
                                      desc.mipLevels, desc.layerCount);
        }

        cmd.Submit(context.queue);
    }

    // Both branches above end in SHADER_READ_ONLY_OPTIMAL, but they got there through a
    // one-shot command buffer the texture never saw, so tell it where it ended up.
    texture.SetLayout(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    texture.CreateImageView();
    return true;
}
