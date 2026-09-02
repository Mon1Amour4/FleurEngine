#pragma once

#include <Fleur/Math/Math.hpp>
#include <cstddef>
#include <vector>

#include "glm/glm.hpp"
#include "shared/constants.h"

namespace Fleur::Graphics
{
using AssetID = uint32_t;

// The shared struct bodies are written in GLSL vocabulary, so teach this namespace what
// those names mean before pulling them in. Fleur::Math already carries the lower-case
// spellings. Including inside the namespace is what keeps vec4 and mat4 out of the global
// one — Graphics.hpp reaches almost every translation unit.
using Fleur::Math::mat4;
using Fleur::Math::vec3;
using Fleur::Math::vec4;
using uint = uint32_t;

#include "shared/types.h"

class BoundingBox
{
public:
    BoundingBox() = default;
    ~BoundingBox() = default;

    void UpdateBoundingBox(Fleur::Vec3 newMin, Fleur::Vec3 newMax)
    {
        min = Fleur::Math::min(min, newMin);
        max = Fleur::Math::max(max, newMax);

        center.x = (min.x + max.x) * 0.5;
        center.y = (min.y + max.y) * 0.5;
        center.z = (min.z + max.z) * 0.5;
    }

    inline Fleur::Vec3 GetMin() const
    {
        return min;
    }
    inline Fleur::Vec3 GetMax() const
    {
        return max;
    }
    inline Fleur::Vec3 GetCenter() const
    {
        return center;
    }

private:
    Fleur::Vec3 min{std::numeric_limits<float>::infinity()};
    Fleur::Vec3 max{-std::numeric_limits<float>::infinity()};
    Fleur::Vec3 center{0.f};
};

enum class FLAlphaMode
{
    FL_OPAQUE,
    FL_MASK,
    FL_BLEND
};

enum class LightSampling : uint32_t
{
    Default = FL_LIGHT_SAMPLING_DEFAULT,
    PCF_3x3 = FL_LIGHT_SAMPLING_PCF_3X3,
    PCF_5x5 = FL_LIGHT_SAMPLING_PCF_5X5,
    NoiseTexture = FL_LIGHT_SAMPLING_NOISE_TEXTURE,
};

// Engine-side material (source of truth, from glTF). Textures referenced by
// AssetID; each backend derives its own GPU material (resolved indices) from this.
struct FLMaterial
{
    Fleur::Vec4 baseColorFactor{1.f};

    AssetID albedo{NULL_MATERIAL_IDX};
    AssetID normal{NULL_MATERIAL_IDX};
    AssetID specular{NULL_MATERIAL_IDX};

    FLAlphaMode mode{FLAlphaMode::FL_OPAQUE};
    float alphaCutoff{0.f};
};
enum class EGraphicsAPI
{
    OpenGL = 0,
    Vulkan = 1,
};

#pragma pack(push, 1)
struct SVertexData
{
    Fleur::Vec3 Position;
    Fleur::Vec2 TexCoord;
    Fleur::Vec3 Normal;
    Fleur::Vec4 Tangent;

    SVertexData(Fleur::Vec3 pos = Fleur::Vec3(0.0f), Fleur::Vec2 text_coord = Fleur::Vec2(0.0f), Fleur::Vec3 normal = Fleur::Vec3(0.0f),
                Fleur::Vec4 tangent = Fleur::Vec4(1.0f, 0.0f, 0.0f, 1.0f))
        : Position(pos)
        , TexCoord(text_coord)
        , Normal(normal)
        , Tangent(tangent)
    {
    }
};
#pragma pack(pop)

static_assert(sizeof(SVertexData) == 48, "SVertexData must match the Vulkan model vertex stride");
static_assert(offsetof(SVertexData, Position) == 0);
static_assert(offsetof(SVertexData, TexCoord) == 12);
static_assert(offsetof(SVertexData, Normal) == 20);
static_assert(offsetof(SVertexData, Tangent) == 32);

struct SFLCameraData
{
    Fleur::Mat4 view;
    Fleur::Mat4 proj;
    Fleur::Vec3 cameraDir;
    Fleur::Vec3 cameraPos;
    float nearPlane;
    float farPlane;
};

struct DirectionalLightRenderData
{
    Fleur::Vec4 dirIntens{Fleur::Vec4(1, 0, 0, 1)};
    Fleur::Vec4 color{Fleur::Vec4(1, 1, 1, 1)};
    Fleur::Vec4 pos{Fleur::Vec4(0, 0, 0, 0)};
};

struct RenderFrameData
{
    SFLCameraData camera;
    DirectionalLightRenderData directionalLight;
    bool pointLightsDirty{false};
    std::vector<SFLPointLight> pointLights;
};

struct SFLSSBODescriptorBuffer
{
    Fleur::Mat4 modelTransform;
    Fleur::Mat4 nodeTransforms[FL_MAX_NODE_TRANSFORMS];
};

enum ERenderStage : uint8_t
{
    STATIC_GEOMETRY,
    DYNAMIC_DRAW,
    GIZMO
};

}  // namespace Fleur::Graphics
