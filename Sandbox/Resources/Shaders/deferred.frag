#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#include "shared/types.h"
// IN
layout(location = 0) in vec2 texCoord;
layout(location = 1) in vec3 worldSpaceNormal;
layout(location = 2) in vec3 worldSpacePosition;
layout(location = 4) in vec4 worldSpaceTangent;

// OUT
layout (location = 0) out vec4 gPosition;
layout (location = 1) out vec4 gNormal;
layout (location = 2) out vec4 gAlbedoSpec;

// RESOURCES
layout(push_constant) uniform DrawPushConstants
{
    SFLDrawPushConstants draw;
};

layout(set = FL_SET_SCENE, binding = 0) uniform SceneData
{
    SFLSceneDataUBO scene;
};

layout(set = FL_SET_GLOBAL_TEXTURES, binding = FL_BINDING_GLOBAL_TEXTURES) uniform sampler2D textures[FL_MAX_TEXTURES];

void main()
{
    vec4 albedo = texture(textures[draw.albedoTextureIndex], texCoord) * draw.baseColorFactor;
    // Cut out masked texels before anything is written: the G-buffer keeps one surface per
    // pixel, so a texel discarded here is the only way alpha masking can work at all.
    if (albedo.a < draw.alphaCutoff)
    {
        discard;
    }

    // store the fragment position vector in the first gbuffer texture
    gPosition = vec4(worldSpacePosition, 1.0);

    // The lighting pass reads this straight out of the attachment, so what lands here has to
    // be a world-space normal — the same thing the forward path computes before shading.
    // A raw normal-map sample is tangent space and 0..1 encoded; writing it unconverted
    // gives lighting garbage that still looks vaguely like a normal.
    vec3 geometricNormal = normalize(worldSpaceNormal);
    vec3 normal = geometricNormal;

    // normalTextureIndex is UINT_MAX when the material has no normal map. Keep the sentinel
    // out of the sampler array indexing.
    if (draw.normalMappingEnabled > 0.5 && draw.normalTextureIndex != 0xffffffffu)
    {
        vec3 tangentNormal = normalize(texture(textures[draw.normalTextureIndex], texCoord).rgb * 2.0 - 1.0);

        vec3 N = geometricNormal;
        vec3 T = normalize(worldSpaceTangent.xyz);
        T = normalize(T - N * dot(N, T));
        vec3 B = normalize(cross(N, T)) * worldSpaceTangent.w;
        normal = normalize(mat3(T, B, N) * tangentNormal);
    }

    // R16G16B16A16_SFLOAT, so the signed vector is stored as is — no *0.5+0.5 encoding.
    gNormal = vec4(normal, 0.0);

    // and the diffuse per-fragment color
    gAlbedoSpec.rgb = albedo.rgb;
    // store specular intensity in gAlbedoSpec's alpha component
    float specular = draw.specularTextureIndex != 0xffffffffu ? texture(textures[draw.specularTextureIndex], texCoord).r : 1.0;
    gAlbedoSpec.a = specular * draw.baseColorFactor.a + scene.view[0][0] * 0.0;
}
