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

// ---------------------------------------------------------------------------------------
// Descriptor set ABI
//
// One meaning, one index, engine-wide. A shader that does not need a reserved set simply
// leaves it empty rather than reusing the index for something else — descriptor sets are
// bound by number, so two passes disagreeing about what set N means is a bug that only
// shows up as a layout-incompatibility VUID at bind time, far from the shader that caused it.
//
//   set  meaning                                owner              written
//   ---  -------------------------------------  -----------------  ---------------
//   0    per-frame scene / camera UBO           frame              once per frame
//   1    global textures, sampler2D[4096]       FVkGlobalTextures  on texture upload
//   2    node transforms SSBO                   frame              once per frame
//   3    point lights SSBO                      renderer           once per frame
//   4    directional shadow: array + matrices   frame              once per frame
//   5    shadow offset (noise) texture          renderer           once
//   6    point light shadow cubemaps            PointLightShadowMap once
//   7    pass-local                             the pass itself    pass's own rule
//
// Set 7 is deliberately not shared: it is whatever the pass in question needs and nobody
// else sees — G-buffer inputs in the lighting pass, light matrices in the shadow geometry
// stages. Anything used by two passes belongs in 0..6 with an entry above, not in 7.
// ---------------------------------------------------------------------------------------
#define FL_SET_SCENE 0
#define FL_SET_GLOBAL_TEXTURES 1
#define FL_SET_NODE_TRANSFORMS 2
#define FL_SET_POINT_LIGHTS 3
#define FL_SET_DIRECTIONAL_SHADOW 4
#define FL_SET_SHADOW_OFFSET 5
#define FL_SET_POINT_LIGHT_SHADOWS 6
#define FL_SET_PASS_LOCAL 7

// The bindless array is the only binding of its set, and the set is reserved for it.
#define FL_BINDING_GLOBAL_TEXTURES 0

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

// Maximum SSAO Kernel vectors
#define SSAO_KERNEL_MAX_VECS 128

#endif
