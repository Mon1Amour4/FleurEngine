#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#include "shared/types.h"

layout(location = 0) out vec2 texCoords;

layout(set = FL_SET_SCENE, binding = 0) uniform SceneData
{
    SFLSceneDataUBO scene;
};

void main()
{
    const vec2 positions[3] = vec2[](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
    const vec2 uvs[3] = vec2[](vec2(0.0, 0.0), vec2(2.0, 0.0), vec2(0.0, 2.0));
    // Keep set 0 compatible with the existing per-frame SceneData descriptor,
    // which is visible to both vertex and fragment stages.
    float sceneLayoutCompatibility = scene.view[0][0] * 0.0;
    gl_Position = vec4(positions[gl_VertexIndex], sceneLayoutCompatibility, 1.0);
    texCoords = uvs[gl_VertexIndex];
}
