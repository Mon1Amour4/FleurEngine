#pragma once

#include <Fleur/Math/Math.hpp>
#include <limits>

namespace Fleur::Graphics
{

class BoundingBox
{
public:
    BoundingBox() = default;
    ~BoundingBox() = default;

    void Expand(Fleur::Vec3 newMin, Fleur::Vec3 newMax)
    {
        min = Fleur::Math::min(min, newMin);
        max = Fleur::Math::max(max, newMax);

        center.x = (min.x + max.x) * 0.5;
        center.y = (min.y + max.y) * 0.5;
        center.z = (min.z + max.z) * 0.5;
    }

    // Replaces the bounds outright, dropping whatever the box held before.
    void Reset(Fleur::Vec3 newMin, Fleur::Vec3 newMax)
    {
        min = Fleur::Math::min(newMin, newMax);
        max = Fleur::Math::max(newMin, newMax);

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

}  // namespace Fleur::Graphics
