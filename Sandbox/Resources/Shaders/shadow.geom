#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"

layout(triangles, invocations = FL_MAX_CASCADE_COUNT) in;
layout(triangle_strip, max_vertices = 3) out;

layout(std140, set = FL_SET_PASS_LOCAL, binding = 0) uniform DirectionalShadowMatrices
{
    mat4 lightSpaceMatrices[FL_MAX_CASCADE_COUNT];
    uint cascadeCount;
    vec4 cascadeSplits[FL_CASCADE_SPLIT_VEC4S];
} shadow;

layout(location = 0) in vec4 inWorldPosition[];

void main()
{
    if (gl_InvocationID >= int(shadow.cascadeCount))
        return;

    for (int vertex = 0; vertex < 3; ++vertex)
    {
        gl_Position = shadow.lightSpaceMatrices[gl_InvocationID] * inWorldPosition[vertex];
        gl_Layer = gl_InvocationID;
        EmitVertex();
    }

    EndPrimitive();
}
