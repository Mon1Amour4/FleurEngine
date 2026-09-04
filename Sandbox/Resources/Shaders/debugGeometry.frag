#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#extension GL_EXT_nonuniform_qualifier : enable

layout(location = 0) in vec2 uv;

layout(location = 0) out vec4 outColor;

layout(set = FL_SET_GLOBAL_TEXTURES, binding = FL_BINDING_GLOBAL_TEXTURES) uniform sampler2D texSampler[FL_MAX_TEXTURES];

layout(push_constant) uniform PushConsts
{
    mat4 viewProj;
    ivec4 params;
    vec4 color;
} pc;

void main()
{
    if (pc.params.y == 1 && pc.params.x >= 0)
    {
        outColor = texture(texSampler[pc.params.x], uv);
    }
    else if (pc.params.y == 2)
    {
        float depth = texture(texSampler[pc.params.x], uv).r;
        outColor = vec4(depth, depth, depth, 1.0);
    }
    else
    {
        outColor = pc.color;
    }
}
