#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#include "shared/types.h"
// IN
layout(location = 0) in vec2 texCoord;
layout(location = 1) in vec3 worldSpaceNormal;
layout(location = 2) in vec3 worldSpacePosition;
layout(location = 3) in vec3 toEye;
layout(location = 4) in vec4 worldSpaceTangent;

// OUT
layout (location = 0) out vec4 gPosition;
layout (location = 1) out vec4 gNormal;
layout (location = 2) out vec4 gAlbedoSpec;

layout(push_constant) uniform DrawPushConstants
{
    SFLDrawPushConstants draw;
};

layout(set = 0, binding = 0) uniform SceneData
{
    SFLSceneDataUBO scene;
};

// RESOURCES
layout(set = 1, binding = 0) uniform sampler2D diffuse;
layout(set = 1, binding = 1) uniform sampler2D specular;

void main()
{    
    // store the fragment position vector in the first gbuffer texture
    gPosition = vec4(worldSpacePosition, 1.0);
    // also store the per-fragment normals into the gbuffer
    gNormal = vec4(normalize(worldSpaceNormal), 1.0);
    // and the diffuse per-fragment color
    gAlbedoSpec.rgb = texture(diffuse, texCoord).rgb * draw.baseColorFactor.rgb;
    // store specular intensity in gAlbedoSpec's alpha component
    gAlbedoSpec.a = texture(specular, texCoord).r * draw.baseColorFactor.a + scene.view[0][0] * 0.0;
} 
