#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#include "shared/types.h"

layout(set = FL_SET_SCENE, binding = 0) uniform SceneData {
    SFLSceneDataUBO scene;
};

layout(std430, set = FL_SET_NODE_TRANSFORMS, binding = 0) readonly buffer TransformBuffer
{
    mat4 transforms[FL_MAX_NODE_TRANSFORMS];
} transformBuffer;

layout(push_constant) uniform DrawPushConstants
{
    SFLDrawPushConstants draw;
};

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec3 inNormal;
layout(location = 3) in vec4 inTangent;

layout(location = 0) out vec2 texCoord;
layout(location = 1) out vec3 worldSpaceNormal;
layout(location = 2) out vec3 worldSpacePosition;
layout(location = 3) out vec3 toEye;
layout(location = 4) out vec4 worldSpaceTangent;

void main() 
{    
    mat4 model = transformBuffer.transforms[draw.modelTransformIndex];
    mat4 node  = transformBuffer.transforms[draw.nodeTransformStart + gl_InstanceIndex];
    mat4 world = model * node;

    vec4 worldPos = world * vec4(inPosition, 1.0);

    gl_Position = scene.proj * scene.view * worldPos;

    texCoord = inTexCoord;
    worldSpacePosition = worldPos.xyz;
    // Surface to eye, left unnormalized so the interpolation stays linear.
    toEye = scene.cameraPos.xyz - worldPos.xyz;

    mat3 worldLinear = mat3(world);
    mat3 normalMatrix = transpose(inverse(worldLinear));
    worldSpaceNormal = normalize(normalMatrix * inNormal);

    // Tangents are directions, so they use the ordinary linear transform.
    // A mirrored transform reverses the TBN orientation and must flip handedness.
    float determinantSign = determinant(worldLinear) < 0.0 ? -1.0 : 1.0;
    worldSpaceTangent = vec4(worldLinear * inTangent.xyz, inTangent.w * determinantSign);
}
