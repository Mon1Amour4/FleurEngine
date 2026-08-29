#include "FVkDynamicRendering.h"

#include <vector>

void BeginRendering(VkCommandBuffer cmd, const FBeginRenderingDesc& desc)
{
    const uint32_t colorAttachmentCount = desc.colorAttachmentCount != 0 ? desc.colorAttachmentCount : (desc.colorAttachment ? 1u : 0u);
    std::vector<VkRenderingAttachmentInfoKHR> colorAttachmentInfos(colorAttachmentCount);
    VkRenderingAttachmentInfoKHR depthAttachmentInfo{};

    const VkRenderingAttachmentInfoKHR* pColorAttachments = colorAttachmentInfos.data();
    const VkRenderingAttachmentInfoKHR* pDepthAttachment = nullptr;

    for (uint32_t i = 0; i < colorAttachmentCount; ++i)
    {
        const FRenderingColorAttachmentDesc& colorDesc = desc.colorAttachment[i];
        VkRenderingAttachmentInfoKHR& colorInfo = colorAttachmentInfos[i];
        colorInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR;
        colorInfo.imageView = colorDesc.imageView;
        colorInfo.imageLayout = colorDesc.imageLayout;
        colorInfo.resolveMode = colorDesc.resolveMode;
        colorInfo.resolveImageView = colorDesc.resolveImageView;
        colorInfo.resolveImageLayout = colorDesc.resolveImageLayout;
        colorInfo.loadOp = colorDesc.loadOp;
        colorInfo.storeOp = colorDesc.storeOp;
        colorInfo.clearValue = colorDesc.clearValue;
    }

    if (desc.depthAttachment)
    {
        depthAttachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR;
        depthAttachmentInfo.pNext = nullptr;
        depthAttachmentInfo.imageView = desc.depthAttachment->imageView;
        depthAttachmentInfo.imageLayout = desc.depthAttachment->imageLayout;
        depthAttachmentInfo.resolveMode = VK_RESOLVE_MODE_NONE;
        depthAttachmentInfo.resolveImageView = VK_NULL_HANDLE;
        depthAttachmentInfo.resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        depthAttachmentInfo.loadOp = desc.depthAttachment->loadOp;
        depthAttachmentInfo.storeOp = desc.depthAttachment->storeOp;
        depthAttachmentInfo.clearValue = desc.depthAttachment->clearValue;

        pDepthAttachment = &depthAttachmentInfo;
    }

    VkRenderingInfoKHR renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO_KHR;
    renderingInfo.pNext = nullptr;
    renderingInfo.flags = 0;
    renderingInfo.renderArea = desc.renderArea;
    renderingInfo.layerCount = desc.layerCount;
    renderingInfo.viewMask = desc.viewMask;
    renderingInfo.colorAttachmentCount = colorAttachmentCount;
    renderingInfo.pColorAttachments = pColorAttachments;
    renderingInfo.pDepthAttachment = pDepthAttachment;
    renderingInfo.pStencilAttachment = nullptr;

    vkCmdBeginRendering(cmd, &renderingInfo);
}
