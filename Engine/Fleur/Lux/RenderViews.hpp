#pragma once

#include "Graphics.hpp"

namespace Fleur::Graphics
{
struct SFLImageView
{
    AssetID ID;
    const char* pData{};
    uint32_t w{};
    uint32_t h{};
    uint32_t layerCount{};
    uint32_t channels{};
};
struct SFLImageViewInfo
{
    SFLImageView* pData{};
    uint32_t count{};
};

struct FLPrimitiveDrawItem
{
    uint32_t indexStart;
    uint32_t indexCount;
    uint32_t vertexStart;

    Fleur::Graphics::FLMaterial material;
};

struct FLInstanceItem
{
    uint32_t instanceCount;
    uint32_t nodeTransformStartIdx;

    uint32_t primitiveCount;
};

// Aggregates everything needed to register one model with the renderer.
// Pointer+count pairs (not owning) — caller keeps data alive for the call.
struct SFLModelRegisterInfo
{
    AssetID model{};

    const SVertexData* vertices{};
    uint32_t vertexCount{};

    const uint32_t* indices{};
    uint32_t indexCount{};

    const glm::mat4* nodeTransforms{};
    uint32_t nodeTransformCount{};

    const FLPrimitiveDrawItem* primitives{};
    uint32_t primitiveCount{};

    const FLInstanceItem* instanceBatches{};
    uint32_t instanceBatchesCount{};
};

}  // namespace Fleur::Graphics
