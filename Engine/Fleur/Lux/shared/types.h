#ifndef FLEUR_SHARED_TYPES_H
#define FLEUR_SHARED_TYPES_H

// Struct bodies shared by C++ and GLSL, written in GLSL vocabulary. The C++ side supplies
// vec3/vec4/mat4 as aliases just before including this, from inside a namespace so the
// aliases do not leak — see Graphics.hpp. Nothing here may be language-specific: no
// includes, no layout qualifiers, no methods, no namespaces.
//
// Sharing the text does NOT share the memory layout. std140 and C++ pack differently.
// These agree because every member is either 16 bytes wide or a vec3 immediately followed
// by a float that fills the hole. A bare vec3, or a lone float between vec4s, would put
// the two sides at different offsets with nothing to report it.

struct TangentSpace
{
    vec3 aNormal;
    vec3 aTangent;
    vec3 aBitangent;
};

struct SFLPointLight
{
    vec3 pos;
    float radius;

    vec3 color;
    float intensity;
};

// Push constants for one draw. Laid out as four-byte scalars rather than packed into
// vec4 components: std430 puts them at exactly the same offsets, so this is byte for byte
// what a vec4/uvec4/vec4/uvec4 block was, only every value now says what it is.
// The unused slots are kept so the layout does not move; they mark the free space.
struct SFLDrawPushConstants
{
    vec4 baseColorFactor;

    uint nodeTransformStart;
    uint modelTransformIndex;
    uint unused0;
    uint pointLightCount;

    float alphaCutoff;
    float directionalShadowSampling;
    float pointLightShadowSampling;
    float normalMappingEnabled;

    uint albedoTextureIndex;
    uint normalTextureIndex;
    uint specularTextureIndex;
    uint unused2;
};

struct SFLSceneDataUBO
{
    mat4 view;
    mat4 proj;
    vec4 cameraPos;
    vec4 directionalLightColor;
    vec4 directionalLightDirectionAndIntensity;
};

struct SFLSSAOPushConstant
{
    uint kernelCount;
};

#endif
