#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#include "shared/types.h"
#extension GL_EXT_nonuniform_qualifier : enable

layout(location = 0) in vec2 texCoords;
layout(location = 0) out vec4 finalColor;

layout(set = FL_SET_SCENE, binding = 0) uniform SceneData
{
    SFLSceneDataUBO scene;
};

// Read by this pass only, so they live in the pass-local set. Binding order matches the
// writes in updateGBufferLightingDescriptorSet.
layout(set = FL_SET_PASS_LOCAL, binding = 0) uniform sampler2D gPosition;
layout(set = FL_SET_PASS_LOCAL, binding = 1) uniform sampler2D gNormal;
layout(set = FL_SET_PASS_LOCAL, binding = 2) uniform sampler2D gAlbedoSpec;
layout(set = FL_SET_PASS_LOCAL, binding = 3) uniform sampler2D ssao;

const int maxPointLights = FL_MAX_POINT_LIGHTS;

layout(std430, set = FL_SET_POINT_LIGHTS, binding = 0) readonly buffer PointLightBuff { SFLPointLight lights[maxPointLights]; } pointLights;
layout(set = FL_SET_DIRECTIONAL_SHADOW, binding = 0) uniform sampler2DArray shadowMapSampler;
layout(std140, set = FL_SET_DIRECTIONAL_SHADOW, binding = 1) uniform DirectionalShadowMatrices { mat4 lightSpaceMatrices[FL_MAX_CASCADE_COUNT]; uint cascadeCount; vec4 cascadeSplits[FL_CASCADE_SPLIT_VEC4S]; } shadow;
layout(set = FL_SET_POINT_LIGHT_SHADOWS, binding = 0) uniform samplerCube pointLightShadowMaps[maxPointLights];

layout(push_constant) uniform LightingPushConstants
{
    uint pointLightCount;
} lighting;

float specularTerm(vec3 N, vec3 L, vec3 V, float strength)
{
    vec3 H = normalize(L + V);
    return pow(max(dot(N, H), 0.0), 200.0) * strength;
}

float directionalVisibility(vec3 P, float nDotL)
{
    float cameraDepth = -(scene.view * vec4(P, 1.0)).z;
    int cascade = 0;
    for (int i = 0; i < int(shadow.cascadeCount); ++i)
    {
        cascade = i;
        if (cameraDepth <= shadow.cascadeSplits[i / 4][i % 4])
            break;
    }
    vec4 lightSpace = shadow.lightSpaceMatrices[cascade] * vec4(P, 1.0);
    vec3 coord = lightSpace.xyz / lightSpace.w;
    coord.xy = coord.xy * 0.5 + 0.5;
    if (coord.z < 0.0 || coord.z > 1.0 || any(lessThan(coord.xy, vec2(0.0))) || any(greaterThan(coord.xy, vec2(1.0))))
        return 1.0;
    float bias = max(0.0005, 0.005 * (1.0 - nDotL));
    // Explicit LOD keeps sampling defined inside per-pixel early-out branches.
    float depth = textureLod(shadowMapSampler, vec3(coord.xy, cascade), 0.0).r;
    return float(depth + bias >= coord.z);
}

float pointVisibility(int index, vec3 toLight, vec3 L, float radius)
{
    float storedDepth = textureLod(pointLightShadowMaps[nonuniformEXT(index)], -L, 0.0).r;
    const float nearPlane = 0.1;
    float closestDepth = (nearPlane * radius) / (radius - storedDepth * (radius - nearPlane));
    vec3 delta = abs(toLight);
    float currentDepth = max(max(delta.x, delta.y), delta.z);
    return float(currentDepth - 0.05 <= closestDepth);
}

void main()
{
    const float ambientIntensity = 0.05;
    const float occlusionFactor = 0.5;
    float ambientOcclusion = texture(ssao, texCoords).r;
    vec3 P = texture(gPosition, texCoords).xyz;
    vec3 N = normalize(texture(gNormal, texCoords).xyz);
    vec4 albedoSpec = texture(gAlbedoSpec, texCoords);
    vec3 V = normalize(scene.cameraPos.xyz - P);

    vec3 ambient = albedoSpec.rgb * ambientIntensity * (ambientOcclusion * occlusionFactor);
    vec3 color = ambient;
    vec3 L = normalize(-scene.directionalLightDirectionAndIntensity.xyz);
    float nDotL = max(dot(N, L), 0.0);
    if (nDotL > 0.0)
    {
        vec3 directionalLight = scene.directionalLightColor.rgb * scene.directionalLightDirectionAndIntensity.w;
        float visibility = directionalVisibility(P, nDotL);
        float specular = specularTerm(N, L, V, albedoSpec.a);
        color += (albedoSpec.rgb * nDotL + vec3(specular)) * directionalLight * visibility;
    }

    uint count = min(lighting.pointLightCount, uint(maxPointLights));
    for (uint i = 0u; i < count; ++i)
    {
        SFLPointLight light = pointLights.lights[i];
        if (light.radius <= 0.0 || light.intensity == 0.0)
            continue;
        vec3 toLight = light.pos - P;
        float distanceToLight = length(toLight);
        if (distanceToLight >= light.radius || distanceToLight == 0.0)
            continue;
        vec3 pointL = toLight / distanceToLight;
        float pointNdotL = max(dot(N, pointL), 0.0);
        if (pointNdotL <= 0.0)
            continue;

        float visibility = pointVisibility(int(i), toLight, pointL, light.radius);
        if (visibility == 0.0)
            continue;
        float specular = specularTerm(N, pointL, V, albedoSpec.a);
        float attenuation = 1.0 - distanceToLight / light.radius;
        color += (albedoSpec.rgb * pointNdotL + vec3(specular)) * light.color * light.intensity * attenuation * visibility;
    }
    finalColor = vec4(color, 1.0);
}
