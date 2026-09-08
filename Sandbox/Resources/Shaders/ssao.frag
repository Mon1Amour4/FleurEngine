#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#include "shared/types.h"

// IN
layout(location = 0) in vec2 TexCoords;

// OUT
layout(location = 0) out float outAO;

// RESOURCES
layout(push_constant) uniform SSAOPushConstants
{
    SFLSSAOPushConstant draw;
};

layout(set = FL_SET_SCENE, binding = 0) uniform SceneData
{
    SFLSceneDataUBO scene;
};

layout(set = FL_SET_PASS_LOCAL, binding = 0) uniform sampler2D gPosition;
layout(set = FL_SET_PASS_LOCAL, binding = 1) uniform sampler2D gNormal;
layout(std430, set = FL_SET_PASS_LOCAL, binding = 2) readonly buffer SSAOKernel
{
    vec4 samples[SSAO_KERNEL_MAX_VECS];
};

// View-space distances, in scene units. Keep the existing push-constant ABI.
const float radius = 1.0;
const float bias = 0.025;

void main()
{
    outAO = 1.0;
    uint count = min(draw.kernelCount, uint(SSAO_KERNEL_MAX_VECS));
    ivec2 size = textureSize(gPosition, 0);
    ivec2 pixel = clamp(ivec2(TexCoords * vec2(size)), ivec2(0), size - 1);
    vec4 worldPosition = texelFetch(gPosition, pixel, 0);
    vec3 worldNormal = texelFetch(gNormal, pixel, 0).xyz;
    // Geometry writes position.w = 1; the G-buffer clear leaves it at zero.
    if (count == 0u || worldPosition.w < 0.5 || dot(worldNormal, worldNormal) < 1e-8)
        return;

    vec3 fragPos = (scene.view * vec4(worldPosition.xyz, 1.0)).xyz;
    vec3 N = normalize(mat3(scene.view) * worldNormal);
    vec3 helper = abs(N.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 T = normalize(cross(helper, N));
    vec3 B = cross(N, T);
    mat3 TBN = mat3(T, B, N);

    float occlusion = 0.0;
    for (uint i = 0u; i < count; ++i)
    {
        vec3 samplePos = fragPos + TBN * samples[i].xyz * radius;
        vec4 clip = scene.proj * vec4(samplePos, 1.0);
        if (clip.w <= 0.0)
            continue;
        vec3 ndc = clip.xyz / clip.w;
        // Vulkan NDC depth is already [0, 1]. The viewport has positive height.
        vec2 uv = ndc.xy * 0.5 + 0.5;
        if (ndc.z < 0.0 || ndc.z > 1.0 || any(lessThan(uv, vec2(0.0))) || any(greaterThanEqual(uv, vec2(1.0))))
            continue;

        // Point reads avoid inventing positions by filtering across silhouettes.
        vec4 surface = texelFetch(gPosition, ivec2(uv * vec2(size)), 0);
        if (surface.w < 0.5)
            continue;
        vec3 surfacePos = (scene.view * vec4(surface.xyz, 1.0)).xyz;
        float distanceToSurface = length(surfacePos - fragPos);
        float weight = 1.0 - smoothstep(0.0, radius, distanceToSurface);
        // Visible points have negative view Z: greater Z is closer to the camera.
        occlusion += (surfacePos.z >= samplePos.z + bias ? 1.0 : 0.0) * weight;
    }
    // Missing screen data contributes no occlusion; edges can therefore brighten.
    outAO = clamp(1.0 - occlusion / float(count), 0.0, 1.0);
}
