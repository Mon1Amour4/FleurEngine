#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>

// Engine-side description of a VK_KHR_dynamic_rendering pass. The defaults are the ones
// almost every pass wants — clear on load, store on end — so a call site only spells out
// what it actually differs on.

struct FRenderingColorAttachmentDesc
{
    VkImageView imageView = VK_NULL_HANDLE;
    VkImageLayout imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    VkAttachmentStoreOp storeOp = VK_ATTACHMENT_STORE_OP_STORE;

    VkClearValue clearValue{.color = {{1.0f, 1.0f, 1.0f, 1.0f}}};

    VkResolveModeFlagBits resolveMode = VK_RESOLVE_MODE_NONE;
    VkImageView resolveImageView = VK_NULL_HANDLE;
    VkImageLayout resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
};

struct FRenderingDepthAttachmentDesc
{
    VkImageView imageView = VK_NULL_HANDLE;
    VkImageLayout imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    VkAttachmentStoreOp storeOp = VK_ATTACHMENT_STORE_OP_STORE;

    VkClearValue clearValue{.depthStencil = {.depth = 1.0f, .stencil = 0}};
};

struct FBeginRenderingDesc
{
    VkRect2D renderArea{};

    // Leave colorAttachmentCount at 0 for the single-attachment case; it is then inferred
    // from whether colorAttachment is set.
    uint32_t colorAttachmentCount = 0;
    const FRenderingColorAttachmentDesc* colorAttachment = nullptr;

    const FRenderingDepthAttachmentDesc* depthAttachment = nullptr;

    uint32_t layerCount = 1;
    uint32_t viewMask = 0;
};

// Translates the desc into VkRenderingInfoKHR and issues vkCmdBeginRendering. The caller
// still ends the pass itself, through FVkCommandBuffer::EndRendering.
void BeginRendering(VkCommandBuffer cmd, const FBeginRenderingDesc& desc);
