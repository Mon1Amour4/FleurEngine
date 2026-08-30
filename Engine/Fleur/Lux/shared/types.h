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

struct SFLPointLight
{
    vec3 pos;
    float radius;

    vec3 color;
    float intensity;
};

struct SFLSceneDataUBO
{
    mat4 view;
    mat4 proj;
    vec4 cameraPos;
    vec4 directionalLightColor;
    vec4 directionalLightDirectionAndIntensity;
};

#endif
