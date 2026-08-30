#include "FVkShadowCascades.h"

#include <algorithm>
#include <cmath>
#include <limits>

void FVkShadowCascades::SetSceneBounds(const Fleur::Graphics::BoundingBox& bounds)
{
    m_SceneBounds = bounds;
    m_HasSceneBounds = true;
    ResetStabilisation();
}

void FVkShadowCascades::SetCascadeCount(uint32_t count)
{
    m_CascadeCount = std::clamp(count, 1u, static_cast<uint32_t>(kMaxCascadeCount));
}

void FVkShadowCascades::ResetStabilisation()
{
    m_StableHalfWidths.fill(0.0f);
    m_StableHalfHeights.fill(0.0f);
}

void FVkShadowCascades::Update(const Fleur::Graphics::SFLCameraData& camera, const Fleur::Vec3& lightDirection)
{
    if (!m_HasLastLightDirection || Fleur::Math::abs(lightDirection.x - m_LastLightDirection.x) > 0.0001f ||
        Fleur::Math::abs(lightDirection.y - m_LastLightDirection.y) > 0.0001f || Fleur::Math::abs(lightDirection.z - m_LastLightDirection.z) > 0.0001f)
    {
        m_LastLightDirection = lightDirection;
        m_HasLastLightDirection = true;
        ResetStabilisation();
    }

    const Fleur::Vec3 sceneMin = m_SceneBounds.GetMin();
    const Fleur::Vec3 sceneMax = m_SceneBounds.GetMax();
    const bool validSceneBounds = m_HasSceneBounds && std::isfinite(sceneMin.x) && std::isfinite(sceneMin.y) && std::isfinite(sceneMin.z) &&
                                  std::isfinite(sceneMax.x) && std::isfinite(sceneMax.y) && std::isfinite(sceneMax.z) && sceneMin.x < sceneMax.x &&
                                  sceneMin.y < sceneMax.y && sceneMin.z < sceneMax.z;

    std::array<Fleur::Vec4, 8> sceneCorners{};
    if (validSceneBounds)
    {
        sceneCorners = {Fleur::Vec4(sceneMin.x, sceneMin.y, sceneMin.z, 1.0f), Fleur::Vec4(sceneMax.x, sceneMin.y, sceneMin.z, 1.0f),
                        Fleur::Vec4(sceneMax.x, sceneMax.y, sceneMin.z, 1.0f), Fleur::Vec4(sceneMin.x, sceneMax.y, sceneMin.z, 1.0f),
                        Fleur::Vec4(sceneMin.x, sceneMin.y, sceneMax.z, 1.0f), Fleur::Vec4(sceneMax.x, sceneMin.y, sceneMax.z, 1.0f),
                        Fleur::Vec4(sceneMax.x, sceneMax.y, sceneMax.z, 1.0f), Fleur::Vec4(sceneMin.x, sceneMax.y, sceneMax.z, 1.0f)};
    }
    else
    {
        const Fleur::Vec3 cameraPosition = Fleur::Vec3(Fleur::Math::inverse(camera.view)[3]);
        const float halfSize = std::max(m_FrustumSettings.halfSize, 1.0f);
        const float shadowDistance = std::max(m_FrustumSettings.farExtension, camera.farPlane);
        const Fleur::Vec3 baseMin = cameraPosition - Fleur::Vec3(halfSize);
        const Fleur::Vec3 baseMax = cameraPosition + Fleur::Vec3(halfSize);
        const Fleur::Vec3 lightExtrusion = lightDirection * shadowDistance;
        const Fleur::Vec3 extrudedMin = baseMin + lightExtrusion;
        const Fleur::Vec3 extrudedMax = baseMax + lightExtrusion;
        const Fleur::Vec3 casterMin(std::min(baseMin.x, extrudedMin.x), std::min(baseMin.y, extrudedMin.y), std::min(baseMin.z, extrudedMin.z));
        const Fleur::Vec3 casterMax(std::max(baseMax.x, extrudedMax.x), std::max(baseMax.y, extrudedMax.y), std::max(baseMax.z, extrudedMax.z));
        sceneCorners = {Fleur::Vec4(casterMin.x, casterMin.y, casterMin.z, 1.0f), Fleur::Vec4(casterMax.x, casterMin.y, casterMin.z, 1.0f),
                        Fleur::Vec4(casterMax.x, casterMax.y, casterMin.z, 1.0f), Fleur::Vec4(casterMin.x, casterMax.y, casterMin.z, 1.0f),
                        Fleur::Vec4(casterMin.x, casterMin.y, casterMax.z, 1.0f), Fleur::Vec4(casterMax.x, casterMin.y, casterMax.z, 1.0f),
                        Fleur::Vec4(casterMax.x, casterMax.y, casterMax.z, 1.0f), Fleur::Vec4(casterMin.x, casterMax.y, casterMax.z, 1.0f)};
    }

    m_Splits.Update(camera.nearPlane, camera.farPlane, 1.0f, m_CascadeCount);

    const auto cameraFrustumInWorld = Fleur::ShadowMath::GetFrustumCornersWorldSpace(camera.proj, camera.view);
    float previousSplit = 0.0f;
    for (size_t i = 0; i < m_CascadeCount; ++i)
    {
        const float currentSplit = m_Splits.splits[i];
        const auto cascadeCorners = Fleur::ShadowMath::SplitFrustum(cameraFrustumInWorld, previousSplit, currentSplit);
        m_Frustums[i] = BuildFrustum(cascadeCorners, lightDirection, &sceneCorners, i);
        previousSplit = currentSplit;
    }
}

FVkShadowCascades::Frustum FVkShadowCascades::BuildFrustum(const std::array<Fleur::Vec4, 8>& corners, const Fleur::Vec3& lightDirection,
                                                           const std::array<Fleur::Vec4, 8>* casterCorners, size_t cascadeIndex)
{
    Frustum result{};

    Fleur::Vec3 up(0.0f, 1.0f, 0.0f);
    if (Fleur::Math::abs(Fleur::Math::dot(lightDirection, up)) > 0.99f)
        up = Fleur::Vec3(1.0f, 0.0f, 0.0f);

    for (const Fleur::Vec4& corner : corners) result.center += Fleur::Vec3(corner);
    result.center /= static_cast<float>(corners.size());

    for (const Fleur::Vec4& corner : corners)
    {
        result.radius = std::max(result.radius, Fleur::Math::length(Fleur::Vec3(corner) - result.center));
    }

    // Keep the light-space basis fixed while the camera moves. Building the
    // view around result.center makes the entire shadow grid follow the camera
    // and defeats texel snapping. The anchor is a stable world-space point;
    // only the orthographic center below follows the cascade bounds.
    const Fleur::Vec3 lightAnchor = m_FrustumSettings.center;
    float lightDistance = std::max(100.0f, m_FrustumSettings.farExtension + m_FrustumSettings.halfSize);
    if (m_HasSceneBounds)
    {
        const Fleur::Vec3 sceneExtent = m_SceneBounds.GetMax() - m_SceneBounds.GetMin();
        lightDistance = std::max(lightDistance, Fleur::Math::length(sceneExtent) + 10.0f);
    }
    const Fleur::Vec3 lightPos = lightAnchor - lightDirection * lightDistance;
    const Fleur::Mat4 lightView = Fleur::Math::lookAt(lightPos, lightAnchor, up);

    float minX = std::numeric_limits<float>::infinity();
    float maxX = -std::numeric_limits<float>::infinity();
    float minY = std::numeric_limits<float>::infinity();
    float maxY = -std::numeric_limits<float>::infinity();
    float minZ = std::numeric_limits<float>::infinity();
    float maxZ = -std::numeric_limits<float>::infinity();

    const auto accumulateLightSpaceBounds = [&](const auto& points)
    {
        for (const Fleur::Vec4& corner : points)
        {
            const Fleur::Vec3 lightSpaceCorner = Fleur::Vec3(lightView * corner);
            minX = std::min(minX, lightSpaceCorner.x);
            maxX = std::max(maxX, lightSpaceCorner.x);
            minY = std::min(minY, lightSpaceCorner.y);
            maxY = std::max(maxY, lightSpaceCorner.y);
            minZ = std::min(minZ, lightSpaceCorner.z);
            maxZ = std::max(maxZ, lightSpaceCorner.z);
        }
    };
    accumulateLightSpaceBounds(corners);
    if (casterCorners)
        accumulateLightSpaceBounds(*casterCorners);

    if (!std::isfinite(minX) || !std::isfinite(maxX) || !std::isfinite(minY) || !std::isfinite(maxY) || !std::isfinite(minZ) || !std::isfinite(maxZ))
    {
        return result;
    }

    const float cascadeNear = std::max(0.01f, -maxZ);
    const float cascadeFar = std::max(cascadeNear + 0.1f, -minZ);
    constexpr float depthPadding = 2.0f;
    const float shadowNear = std::max(0.01f, cascadeNear - depthPadding);
    const float shadowFar = std::max(shadowNear + 0.1f, cascadeFar + depthPadding);

    float halfWidth = std::max((maxX - minX) * 0.5f, 0.01f);
    float halfHeight = std::max((maxY - minY) * 0.5f, 0.01f);
    if (cascadeIndex < m_CascadeCount)
    {
        m_StableHalfWidths[cascadeIndex] = std::max(m_StableHalfWidths[cascadeIndex], halfWidth);
        m_StableHalfHeights[cascadeIndex] = std::max(m_StableHalfHeights[cascadeIndex], halfHeight);
        halfWidth = m_StableHalfWidths[cascadeIndex];
        halfHeight = m_StableHalfHeights[cascadeIndex];
    }
    // One texel of guard band prevents nearest-texel center snapping from
    // moving an original bound just outside the orthographic projection.
    halfWidth += (2.0f * halfWidth) / static_cast<float>(kDirectionalShadowMapResolution);
    halfHeight += (2.0f * halfHeight) / static_cast<float>(kDirectionalShadowMapResolution);
    const float texelSizeX = (2.0f * halfWidth) / static_cast<float>(kDirectionalShadowMapResolution);
    const float texelSizeY = (2.0f * halfHeight) / static_cast<float>(kDirectionalShadowMapResolution);
    const float centerX = Fleur::ShadowMath::SnapToTexel((minX + maxX) * 0.5f, texelSizeX);
    const float centerY = Fleur::ShadowMath::SnapToTexel((minY + maxY) * 0.5f, texelSizeY);

    Fleur::Mat4 lightProjection =
        Fleur::Math::orthoRH_ZO(centerX - halfWidth, centerX + halfWidth, centerY - halfHeight, centerY + halfHeight, shadowNear, shadowFar);
    // Flip the complete NDC Y row for Vulkan. The translation term must be
    // flipped together with the scale when the ortho box is not centered at 0.
    lightProjection[1][1] *= -1;
    lightProjection[3][1] *= -1;
    result.lightSpaceMatrix = lightProjection * lightView;
    return result;
}
