#ifndef FLEUR_SHARED_CONSTANTS_H
#define FLEUR_SHARED_CONSTANTS_H

// Included by both C++ and GLSL. Two preprocessors paste the same text, so nothing here
// may use syntax that is specific to either language — plain #define only.
//
// GLSL side needs the include directive enabled:
//     #extension GL_GOOGLE_include_directive : enable
//     #include "shared/constants.h"
// compile.bat passes -I for Engine/Fleur/Lux so the path matches the C++ one.

// Capacity of the per-frame node transform storage buffer. The vertex shaders index it
// with a push constant, so an engine-side change silently reads out of range without this.
#define FL_MAX_NODE_TRANSFORMS 1023

// Directional shadow cascades. Bounds the light-space matrix array in the shadow UBO.
#define FL_MAX_CASCADE_COUNT 16

// Cascade splits are packed four to a vec4, so this is how many vec4s the UBO carries.
#define FL_CASCADE_SPLIT_VEC4S ((FL_MAX_CASCADE_COUNT + 3) / 4)

// Size of the bindless sampled-image array.
#define FL_MAX_TEXTURES 4096

// Upper bound on point lights, and therefore on their shadow cubemaps.
#define FL_MAX_POINT_LIGHTS 100

// Faces of a cubemap. Also the layer count of a point-light shadow map.
#define FL_CUBEMAP_FACES 6

// Shadow filtering mode, passed to the shaders through push constants.
// Mirrored by Fleur::Graphics::LightSampling on the C++ side.
#define FL_LIGHT_SAMPLING_DEFAULT 0
#define FL_LIGHT_SAMPLING_PCF_3X3 1
#define FL_LIGHT_SAMPLING_PCF_5X5 2
#define FL_LIGHT_SAMPLING_NOISE_TEXTURE 3

#define NULL_MATERIAL_IDX 0xFFFFFFFF

#endif
