#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <Fleur/Math/Math.hpp>

#include "../BoundingBox.hpp"
#include "../Graphics.hpp"
#include "DirectionalShadowMath.hpp"
#include "shared/constants.h"

// Resolution of the directional shadow map. Lives here because the cascade math snaps to its
// texel grid; the texture that gets allocated at this size is built from the same constant.
inline constexpr uint32_t kDirectionalShadowMapResolution = 2048;

// Splits the camera frustum into cascades and produces a light-space matrix for each.
//
// No Vulkan: this is the geometry behind the directional shadow pass, kept apart from the
// renderer so that what feeds it is visible — a camera, a light direction and the scene
// bounds, nothing else.
class FVkShadowCascades
{
public:
    static constexpr size_t kMaxCascadeCount = FL_MAX_CASCADE_COUNT;

    struct Frustum
    {
        Fleur::Mat4 lightSpaceMatrix{};

        Fleur::Vec3 center{0.0f};
        float radius{0.0f};
    };

    // Fallback volume used when the scene bounds are unknown or degenerate.
    struct FrustumSettings
    {
        Fleur::Vec3 center{0.0f, 0.0f, 0.0f};
        float halfSize{50.0f};
        float nearDistanceFactor{0.3f};
        float farExtension{100.0f};
    };

    // Recomputes every cascade. Call once per frame, before the shadow pass records.
    void Update(const Fleur::Graphics::SFLCameraData& camera, const Fleur::Vec3& lightDirection);

    void SetSceneBounds(const Fleur::Graphics::BoundingBox& bounds);
    void SetCascadeCount(uint32_t count);

    uint32_t GetCascadeCount() const
    {
        return m_CascadeCount;
    }

    const Frustum& GetCascade(size_t index) const
    {
        return m_Frustums[index];
    }

    // Normalised split distance of cascade `index`, in [0, 1] along the camera depth range.
    float GetSplit(size_t index) const
    {
        return m_Splits.splits[index];
    }

private:
    // `cascadeIndex` past the cascade count means "do not stabilise", which is what the
    // caller wants for a one-off frustum.
    Frustum BuildFrustum(const std::array<Fleur::Vec4, 8>& corners, const Fleur::Vec3& lightDirection, const std::array<Fleur::Vec4, 8>* casterCorners,
                         size_t cascadeIndex);

    // Cascade extents only ever grow within a light direction, so a rotating camera does not
    // make the shadow texels crawl. Reset when the light moves or the bounds change.
    void ResetStabilisation();

    FrustumSettings m_FrustumSettings;

    Fleur::Graphics::BoundingBox m_SceneBounds{};
    bool m_HasSceneBounds{false};

    Fleur::Vec3 m_LastLightDirection{0.0f};
    bool m_HasLastLightDirection{false};

    uint32_t m_CascadeCount{5};

    Fleur::ShadowMath::CascadeSplits<kMaxCascadeCount> m_Splits;

    std::array<Frustum, kMaxCascadeCount> m_Frustums{};
    std::array<float, kMaxCascadeCount> m_StableHalfWidths{};
    std::array<float, kMaxCascadeCount> m_StableHalfHeights{};
};
