#pragma once

#include <Fleur/Math/Math.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace Fleur::ShadowMath
{
// Practical split scheme: blends a uniform and a logarithmic distribution by `lambda`.
template <std::size_t N>
struct CascadeSplits
{
    std::array<float, N> splits;
    static constexpr float step = 1.0f / N;

    CascadeSplits()
        : splits{}
    {
        Update(0.1f, 1000.0f, 1.0f, N);
    }

    void Update(float nearPlane, float farPlane, float lambda, std::size_t activeCount)
    {
        const float safeNear = std::max(nearPlane, 0.001f);
        const float safeFar = std::max(farPlane, safeNear + 0.001f);
        activeCount = std::clamp(activeCount, std::size_t{1}, N);
        splits.fill(1.0f);

        // Keep the first cascade useful for more than the tiny region
        // immediately in front of the camera. With a logarithmic split
        // and a far plane of 1000, the first split would otherwise be
        // below one world unit.
        constexpr float minimumFirstCascadeFar = 10.0f;
        const float firstCascadeFar = std::min(safeFar, std::max(safeNear, minimumFirstCascadeFar));

        for (std::size_t i = 0; i < activeCount; ++i)
        {
            float split = firstCascadeFar;
            if (activeCount == 1)
                split = safeFar;
            if (activeCount > 1)
            {
                if (i > 0)
                {
                    const float p = static_cast<float>(i) / static_cast<float>(activeCount - 1);
                    const float logarithmic = firstCascadeFar * std::pow(safeFar / firstCascadeFar, p);
                    const float uniform = firstCascadeFar + (safeFar - firstCascadeFar) * p;
                    split = uniform * (1.0f - lambda) + logarithmic * lambda;
                }
            }
            splits[i] = (split - safeNear) / (safeFar - safeNear);
        }
    }
};

// The eight corners of the view frustum, in world space.
inline std::vector<Fleur::Vec4> GetFrustumCornersWorldSpace(const Fleur::Mat4& proj, const Fleur::Mat4& view)
{
    const auto inv = Fleur::Math::inverse(proj * view);

    std::vector<Fleur::Vec4> frustumCorners;
    for (unsigned int x = 0; x < 2; ++x)
    {
        for (unsigned int y = 0; y < 2; ++y)
        {
            for (unsigned int z = 0; z < 2; ++z)
            {
                const Fleur::Vec4 pt = inv * Fleur::Vec4(2.0f * x - 1.0f, 2.0f * y - 1.0f, z, 1.0f);
                frustumCorners.push_back(pt / pt.w);
            }
        }
    }

    return frustumCorners;
}

// Slices the frustum between two normalised depths, keeping the corner ordering intact.
inline std::array<Fleur::Vec4, 8> SplitFrustum(const std::vector<Fleur::Vec4>& corners, float splitNear, float splitFar)
{
    std::array<Fleur::Vec4, 8> result{};

    const int nearIndices[4] = {0, 2, 4, 6};
    const int farIndices[4] = {1, 3, 5, 7};

    for (int i = 0; i < 4; ++i)
    {
        const auto& nearCorner = corners[nearIndices[i]];
        const auto& farCorner = corners[farIndices[i]];

        result[nearIndices[i]] = nearCorner + (farCorner - nearCorner) * splitNear;

        result[farIndices[i]] = nearCorner + (farCorner - nearCorner) * splitFar;
    }

    return result;
}

struct CascadeOverlap
{
    float start{};
    float end{};
};

template <std::size_t Count>
inline CascadeOverlap GetCascadeOverlap(const std::array<float, Count>& splits, std::size_t cascadeIndex, float startFraction, float)
{
    if (Count == 0 || cascadeIndex == 0 || cascadeIndex >= Count)
        return {};

    // The last cascade has no following split to overlap with.
    if (cascadeIndex + 1 >= Count)
        return {splits[cascadeIndex], splits[cascadeIndex]};

    const float previousSplit = splits[cascadeIndex - 1];
    const float currentSplit = splits[cascadeIndex];
    const float fraction = std::clamp(startFraction, 0.0f, 1.0f);
    const float start = previousSplit + (currentSplit - previousSplit) * fraction;
    return {start, currentSplit};
}

inline float SnapToTexel(float coordinate, float texelSize)
{
    if (!(texelSize > 0.0f) || !std::isfinite(coordinate))
        return coordinate;
    return std::round(coordinate / texelSize) * texelSize;
}

} // namespace Fleur::ShadowMath
