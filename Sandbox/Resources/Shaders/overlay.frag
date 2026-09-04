#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#extension GL_EXT_nonuniform_qualifier : enable

layout(location = 0) in vec2 uv;

layout(location = 0) out vec4 outColor;

layout(set = FL_SET_GLOBAL_TEXTURES, binding = FL_BINDING_GLOBAL_TEXTURES) uniform sampler2D texSampler[FL_MAX_TEXTURES];
layout(set = FL_SET_DIRECTIONAL_SHADOW, binding = 0) uniform sampler2DArray shadowMapSampler;

layout(push_constant) uniform PushConsts
{
    ivec4 params;
    vec4 color;
} pc;

void main()
{
    if (pc.params.y == 1 && pc.params.x >= 0)
    {
        outColor = texture(texSampler[pc.params.x], uv);
    }
    else if (pc.params.y == 2 && pc.params.x >= 0)
    {
        float depth = texture(shadowMapSampler, vec3(uv, float(pc.params.z))).r;
        outColor = vec4(depth, depth, depth, 1.0);
    }
    else
    {
        outColor = pc.color;
    }
}
