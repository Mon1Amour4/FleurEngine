#pragma once

template <typename T, typename U>
constexpr bool GetPureTypeAndCompare()
{
    return std::is_same_v<T, std::remove_cv_t<std::remove_reference_t<U>>>;
}

namespace Fleur::Graphics
{
class Shader;
class Material;
class Texture;


}  // namespace Fleur::Graphics
