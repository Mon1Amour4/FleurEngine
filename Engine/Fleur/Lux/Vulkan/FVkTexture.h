#pragma once

#include <vulkan/vulkan.h>

#include <vector>

#include "FVkMemoryTracker.h"

// Device handles a texture needs in order to allocate. Non-owning: the caller keeps
// the device and the tracker alive for as long as the texture exists.
struct FVkTextureContext
{
    VkDevice device{VK_NULL_HANDLE};
    VkPhysicalDevice physicalDevice{VK_NULL_HANDLE};
    FVkMemoryTracker* memoryTracker{nullptr};
};

// Everything vkCreateImage needs, in engine terms. Build one with a named constructor
// below, then adjust the single field where a call site genuinely differs — the
// difference stays visible at the call site instead of hiding in a wall of assignments.
struct FVkTextureDesc
{
    VkExtent3D extent{0, 0, 1};
    VkFormat format{VK_FORMAT_UNDEFINED};
    VkImageAspectFlags aspect{VK_IMAGE_ASPECT_COLOR_BIT};
    VkImageUsageFlags usage{0};
    VkImageType imageType{VK_IMAGE_TYPE_2D};
    VkImageCreateFlags flags{0};
    uint32_t mipLevels{1};
    uint32_t layerCount{1};
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
    FVkAllocationCategory category{FVkAllocationCategory::Texture};

    // Sampled image filled from CPU data. layerCount == 6 makes it cube-compatible;
    // mipLevels > 1 adds TRANSFER_SRC, which the blit-based mip generation needs.
    static FVkTextureDesc Sampled(VkExtent2D extent, VkFormat format, uint32_t mipLevels = 1, uint32_t layerCount = 1);

    // Colour attachment that a later pass samples — the G-buffer targets.
    static FVkTextureDesc ColorTarget(VkExtent2D extent, VkFormat format, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT, bool sampled = true);

    // Colour attachment that never leaves the pass: no SAMPLED, tagged transient so the
    // driver may back it lazily. Used for the MSAA target.
    static FVkTextureDesc TransientColorTarget(VkExtent2D extent, VkFormat format, VkSampleCountFlagBits samples);

    // Depth attachment. layerCount > 1 gives a depth array (shadow cascades); a cube needs
    // VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT set on `flags` by the caller, because a 6-layer
    // array is not necessarily a cube. Aspect follows the format, so it picks up stencil
    // when the chosen depth format carries one — override `aspect` for a depth-only view.
    static FVkTextureDesc DepthTarget(VkExtent2D extent, VkFormat format, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT, bool sampled = false,
                                      uint32_t layerCount = 1);

    // 3D lookup volume filled from CPU data.
    static FVkTextureDesc Volume(VkExtent3D extent, VkFormat format);
};

class FVkTexture;

// The one-shot transfer plumbing an upload needs on top of FVkTextureContext. Kept as a
// separate struct because render targets never upload and should not have to carry a queue.
struct FVkUploadContext
{
    FVkTextureContext resources{};
    VkCommandPool commandPool{VK_NULL_HANDLE};
    VkQueue queue{VK_NULL_HANDLE};
};

// Creates `texture` from `desc`, pushes `dataSize` bytes through a staging buffer, generates
// mips when desc.mipLevels > 1, and creates the default view. Layers are fed from consecutive
// dataSize / desc.layerCount slices, so `desc` is the only thing that decides the layer count.
// Returns false if the image allocation failed; leaves the image in SHADER_READ_ONLY_OPTIMAL.
bool UploadTexture(const FVkUploadContext& context, FVkTexture& texture, const FVkTextureDesc& desc, const void* data, VkDeviceSize dataSize);

// Moves an already-created image into `layout` through a one-shot submit. For the moment
// right after Create, when there is no frame command buffer to record the barrier into.
void TransitionTextureNow(const FVkUploadContext& context, FVkTexture& texture, VkImageLayout layout);

class FVkTexture
{
public:
    FVkTexture() = default;
    ~FVkTexture();

    FVkTexture(const FVkTexture&) = delete;
    FVkTexture& operator=(const FVkTexture&) = delete;
    FVkTexture(FVkTexture&& other) noexcept;
    FVkTexture& operator=(FVkTexture&& other) noexcept;

    // Creates the image and binds device-local memory to it. Returns VK_NULL_HANDLE if
    // the allocation failed. Does not create a view — call CreateImageView after.
    VkImage Create(const FVkTextureContext& context, const FVkTextureDesc& desc);

    // Rebuilds the image at a new extent, carrying over everything else from the desc it
    // was created with. Like Create it leaves no view behind and resets the tracked layout
    // to UNDEFINED, so the caller recreates the view exactly as it did the first time.
    // Only valid on a texture that was created and not explicitly destroyed.
    VkImage Recreate(VkExtent3D extent);

    inline const FVkTextureDesc& GetDesc() const
    {
        return m_Desc;
    }

    // A view is a lens onto the image, not a property of it. This is the default lens,
    // derived from the desc: cube when cube-compatible, 3D for a volume, 2D array when it
    // has more than one layer, plain 2D otherwise. GetImageView returns this one.
    VkImageView CreateImageView();

    // Another lens onto the same image, for a use the default one cannot serve — reading
    // a cube as a 2D array to render into it layer by layer, say. Owned here and destroyed
    // with the image, so a view can never outlive what it looks at.
    VkImageView CreateView(VkImageViewType viewType, uint32_t layerCount);

    void Destroy();

    // Layout the image is in as far as the recorded command stream is concerned. Create
    // leaves it UNDEFINED, matching the initialLayout it asks for.
    inline VkImageLayout GetLayout() const
    {
        return m_Layout;
    }

    // Records a barrier from the tracked layout to `newLayout` and updates the tracking.
    // Transitioning to the layout the image is already in is a no-op — transitionImageLayout
    // drops those — so this is not a way to ask for a bare memory dependency.
    void TransitionTo(VkCommandBuffer cmd, VkImageLayout newLayout);

    // For transitions this object did not record — a one-shot upload, or a pass that
    // moved the image through some other path.
    inline void SetLayout(VkImageLayout layout)
    {
        m_Layout = layout;
    }

    inline VkImageView GetImageView() const
    {
        return m_ImageView;
    }
    inline VkImage GetImage() const
    {
        return m_Image;
    }
    inline VkFormat GetFormat() const
    {
        return m_Desc.format;
    }

private:
    // What the image was built from. Kept whole so Recreate does not have to be told
    // again, and so barriers and views derive their aspect, mip and layer counts from the
    // same place the image did.
    FVkTextureContext m_Context{};
    FVkTextureDesc m_Desc{};

    VkImage m_Image{VK_NULL_HANDLE};
    VkImageView m_ImageView{VK_NULL_HANDLE};
    std::vector<VkImageView> m_ExtraViews;
    VkDeviceMemory m_Memory{VK_NULL_HANDLE};
    VkImageLayout m_Layout{VK_IMAGE_LAYOUT_UNDEFINED};

    VkImageView makeView(VkImageViewType viewType, uint32_t layerCount) const;
    void moveFrom(FVkTexture&& other) noexcept;
};
