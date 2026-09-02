#pragma once

#include <vulkan/vulkan.h>

#include <Fleur/Math/Math.hpp>
#include <cstdint>

#include "../Graphics.hpp"
#include "FVkCommand.h"

// Backend-side view of a material: the engine-side FLMaterial carries AssetIDs, this one
// carries the indices the shader actually samples with (-1 meaning "no texture").
struct SGPUMaterial
{
    Fleur::Vec4 baseColorFactor{1};

    // Texture Idx
    uint32_t albedo{NULL_MATERIAL_IDX};
    uint32_t normal{NULL_MATERIAL_IDX};
    uint32_t specular{NULL_MATERIAL_IDX};

    float metallic{1};
    float roughness{1};
    float alphaCutoff{0};
};

struct InstancesBatch
{
    uint32_t instancesCount{};
    uint32_t instanceStartIdx{};

    uint32_t globalNodeStartIdx{};
    uint32_t nodeTransformCount{};
};

struct InstanceDrawInfo
{
    uint32_t drawCount;
    uint32_t globalNodeTransformStartIdx;

    uint32_t primitiveCount;
    uint32_t globalPrimitiveStartIdx;
};

struct PrimitiveDrawInfo
{
    Fleur::Graphics::FLAlphaMode bucket{Fleur::Graphics::FLAlphaMode::FL_OPAQUE};

    uint64_t indexCount{0};
    uint64_t vertexCount{0};

    uint64_t indexOffset{0};
    uint64_t vertexOffset{0};

    SGPUMaterial material;

    // The material set is shared by every instance of this primitive.  Its
    // image views are retained so a completed asynchronous texture load can
    // refresh the descriptor exactly once.
    VkDescriptorSet gBufferMaterialDescriptorSet{VK_NULL_HANDLE};
    VkImageView gBufferDiffuseImageView{VK_NULL_HANDLE};
    VkImageView gBufferNormalImageView{VK_NULL_HANDLE};
    VkImageView gBufferSpecularImageView{VK_NULL_HANDLE};

    Fleur::Vec3 boundingBoxCenter{};

    void FromMaterial(const Fleur::Graphics::FLMaterial& mat)
    {
        material.albedo = mat.albedo;
        material.normal = mat.normal;
        material.specular = mat.specular;

        material.alphaCutoff = mat.alphaCutoff;
        material.baseColorFactor = mat.baseColorFactor;
    }
};

// One entry of the per-frame draw list, rebuilt every frame from the Draw() calls.
struct FLFrameDrawItem
{
    uint32_t primitiveIdx{};

    uint32_t instanceCount{};

    uint32_t modelTransformIdx{};
    uint32_t nodeTransformsStartIdx{};

    Fleur::Vec3 boundingBoxCenter{};
};

inline SFLDrawPushConstants MakeDrawPushConstants(const PrimitiveDrawInfo& info)
{
    SFLDrawPushConstants constants{};
    constants.albedoTextureIndex = info.material.albedo;
    constants.normalTextureIndex = info.material.normal;
    constants.specularTextureIndex = info.material.specular;
    constants.baseColorFactor = {info.material.baseColorFactor.r, info.material.baseColorFactor.g, info.material.baseColorFactor.b,
                                 info.material.baseColorFactor.a};
    constants.alphaCutoff = info.material.alphaCutoff;

    return constants;
}
