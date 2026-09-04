#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"

layout(push_constant) uniform PushConsts
{
    uint modelIdx;
    uint nodeIdx;
} pc;

layout(std430, set = FL_SET_NODE_TRANSFORMS, binding = 0) readonly buffer SsboBuf
{
    mat4 transforms[FL_MAX_NODE_TRANSFORMS];
} ssbo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec3 inNormal;

void main()
{
    vec4 worldPosition = ssbo.transforms[pc.modelIdx] * ssbo.transforms[pc.nodeIdx + gl_InstanceIndex] * vec4(inPosition, 1.0);
    gl_Position = worldPosition;
    // Keep the model vertex layout identical to the opaque pass.
}
