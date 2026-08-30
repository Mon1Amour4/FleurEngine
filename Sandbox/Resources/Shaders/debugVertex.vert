#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"

layout(push_constant) uniform PushConsts
{
    mat4 viewProj;
} pc;


layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec4 inColor;

layout(location = 0) out vec4 vColor;

void main()
{
    gl_Position = pc.viewProj * vec4(inPosition, 1.0);
    gl_PointSize = 8.0;  // point topology only; ignored for lines
    vColor = inColor;
}
