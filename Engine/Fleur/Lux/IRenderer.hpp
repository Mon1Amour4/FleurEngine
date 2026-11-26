#pragma once

#include <Fleur/Log.h>

#include <string_view>

#include "../WindowPrimitives.hpp"
#include "BoundingBox.hpp"
#include "Graphics.hpp"
#include "RenderViews.hpp"
#include "Shader.h"
#include "glm/glm.hpp"

namespace Fleur::Graphics
{

#pragma region Structs&Enums

struct SFLBackendSettings
{
    // Owned by value: the renderer keeps a copy so it can recreate a backend after the caller's locals are gone.
    bool enableValidation;
    void* pNativeHandle;
    Fleur::SRect framebufferSize;
    SFLImageView fallback;
    uint32_t maxPointLights;
    uint32_t cascadeCount;
    Fleur::Graphics::LightSampling directionalLight;
    Fleur::Graphics::LightSampling pointLight;
    std::shared_ptr<spdlog::logger> logger;

    bool enableSSAO;
    int32_t ssaoKernelCount;
};

enum class EFLPassKind
{
    Opaque,
    Deferred,
    DeferredLighting,
    Shadow,
    SSAO
};

enum class EFLShadowPassKind
{
    Directional,
    PointLight
};

struct SFLShaderBytecode
{
    const char* shaderCode{nullptr};
    uint32_t sizeBytes{0};
};
struct SFLShaderStages
{
    std::string_view vertex;
    std::string_view fragment;
    std::string_view geometry;
};

struct SFLDebugDrawShaders
{
    SFLShaderStages primitives;
    SFLShaderStages geometry;
};

#pragma endregion

struct IRenderer
{
    virtual ~IRenderer() = default;

    virtual void UploadTextures(Fleur::Graphics::SFLImageViewInfo* pInfo) = 0;

    virtual void StartResize() = 0;
    virtual void EndResize(Fleur::SRect& rect) = 0;
    virtual void SetShaderRegistry(const Fleur::Graphics::ShaderRegistry& shaders) = 0;
    virtual void SetShadowSceneBounds(const Fleur::Graphics::BoundingBox& bounds) = 0;
    virtual void SetShadowSettings(uint32_t cascadeCount, Fleur::Graphics::LightSampling directionalLight, Fleur::Graphics::LightSampling pointLight) = 0;
    // TEMP_DEBUG_F4_NORMAL_MAP: temporary normal-map debug toggle.
    virtual void SetNormalMappingEnabled(bool enabled) = 0;

    virtual void CreateSkybox(AssetID id, SFLShaderStages shaderStages) = 0;
    virtual void SetSkybox(AssetID id) = 0;
    virtual void CreateFloor(AssetID texture, SFLShaderStages shaderStages, float height = 0.0f) = 0;
    virtual void SetFloor(AssetID texture, float height) = 0;

    virtual void CreatePass(EFLPassKind kind, SFLShaderStages shaderStages) = 0;
    virtual void CreateShadowPass(EFLShadowPassKind kind, SFLShaderStages shaderStages) = 0;
    virtual void ConfigureDebugDraw(const SFLDebugDrawShaders& shaders) = 0;
    virtual void ConfigureOverlay(SFLShaderStages shaderStages) = 0;

    // --- frame API (immediate, per-AssetID) ---
    virtual void RegisterModel(const SFLModelRegisterInfo& info) = 0;
    virtual void UnregisterModel(AssetID model) = 0;
    virtual void RemoveTexture(AssetID texture) = 0;

    // True starts a frame: Draw calls must be followed by EndFrame.
    // False skips rendering: call neither Draw nor EndFrame for this iteration.
    [[nodiscard]] virtual bool BeginFrame(const Fleur::Graphics::RenderFrameData& frameData) = 0;
    virtual void Draw(AssetID model, const Fleur::Mat4& transform) = 0;
    virtual void EndFrame() = 0;

    // Debug geometry — primitives only. Composites (AABB/Sphere/...) decompose into
    // these on the frontend, so backends never duplicate the composite math.
    virtual void DrawLine(Fleur::Vec3 a, Fleur::Vec3 b, Fleur::Vec3 color, bool depthTest = true) = 0;
    virtual void DrawPoint(Fleur::Vec3 p, Fleur::Vec3 color, float size = 4.0f, bool depthTest = true) = 0;
    virtual void DrawQuad(Fleur::Vec3 a, Fleur::Vec3 b, Fleur::Vec3 c, Fleur::Vec3 d, Fleur::Vec4 color, bool depthTest = true) = 0;
    virtual void DrawQuad(Fleur::Vec3 a, Fleur::Vec3 b, Fleur::Vec3 c, Fleur::Vec3 d, uint32_t texture, bool depthTest = true) = 0;
    virtual void DrawBillboard(Fleur::Vec3 center, Fleur::Vec2 size, uint32_t texture, bool depthTest = true) = 0;
    virtual void DrawOverlayQuad(Fleur::Vec2 a, Fleur::Vec2 b, Fleur::Vec2 c, Fleur::Vec2 d, Fleur::Vec4 color) = 0;
    virtual void DrawOverlayQuad(Fleur::Vec2 a, Fleur::Vec2 b, Fleur::Vec2 c, Fleur::Vec2 d, uint32_t texture) = 0;
    virtual void DrawOverlayTriangle(Fleur::Vec2 a, Fleur::Vec2 b, Fleur::Vec2 c, Fleur::Vec4 color) = 0;
    virtual void DrawOverlayTriangle(Fleur::Vec2 a, Fleur::Vec2 b, Fleur::Vec2 c, uint32_t texture) = 0;
    virtual void DrawShadowMapOverlay(Fleur::Vec2 min, Fleur::Vec2 max, int32_t layer) = 0;

    virtual void UpdatePointLight(const SFLPointLight* light, uint32_t lightCount) = 0;
};

}  // namespace Fleur::Graphics
