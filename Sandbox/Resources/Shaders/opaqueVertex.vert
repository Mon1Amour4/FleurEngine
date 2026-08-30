#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#include "shared/types.h"

layout(set = 0, binding = 0) uniform SceneData {
    SFLSceneDataUBO scene;
};

layout(std430, set = 2, binding = 0) readonly buffer TransformBuffer
{
    mat4 transforms[FL_MAX_NODE_TRANSFORMS];
} transformBuffer;

layout(push_constant) uniform DrawPushConstants
{
    vec4 baseColorFactor;

    // x = node transform start index
    // y = model transform index
    // z = unused
    // w = point light count
    uvec4 drawIndices;

    // x = alpha cutoff
    // y = directional shadow sampling mode
    // z = point light shadow sampling mode
    // w = normal mapping enabled (temporary F4 debug toggle)
    vec4 materialParams;

    // x = albedo texture index
    // y = normal map texture index
    // zw = unused
    uvec4 textureIndices;
} draw;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec3 inNormal;
layout(location = 3) in vec4 inTangent;

layout(location = 0) out vec2 fragTexCoord;
layout(location = 1) out vec3 oWdNormal;
layout(location = 2) out vec3 oWdVertex;
layout(location = 3) out vec3 oCameraForward;
layout(location = 4) out vec4 oWdTangent;

void main() 
{    
    mat4 model = transformBuffer.transforms[draw.drawIndices.y];
    mat4 node  = transformBuffer.transforms[draw.drawIndices.x + gl_InstanceIndex];
    mat4 world = model * node;

    vec4 worldPos = world * vec4(inPosition, 1.0);

    gl_Position = scene.proj * scene.view * worldPos;

    fragTexCoord = inTexCoord;
    oWdVertex = worldPos.xyz;
    oCameraForward = scene.cameraPos.xyz - worldPos.xyz;

    mat3 worldLinear = mat3(world);
    mat3 worldNormal = transpose(inverse(worldLinear));
    oWdNormal = normalize(worldNormal * inNormal);

    // Tangents are directions, so they use the ordinary linear transform.
    // A mirrored transform reverses the TBN orientation and must flip handedness.
    float determinantSign = determinant(worldLinear) < 0.0 ? -1.0 : 1.0;
    oWdTangent = vec4(worldLinear * inTangent.xyz, inTangent.w * determinantSign);
}
