#version 450
#extension GL_GOOGLE_include_directive : enable
#include "shared/constants.h"
#include "shared/types.h"
// IN
layout(location = 0) in vec2 texCoord;
layout(location = 1) in vec3 worldSpaceNormal;
layout(location = 2) in vec3 worldSpacePosition;

// OUT
layout (location = 0) out vec4 gPosition;
layout (location = 1) out vec4 gNormal;
layout (location = 2) out vec4 gAlbedoSpec;

// RESOURCES
layout(push_constant) uniform DrawPushConstants
{
    SFLDrawPushConstants draw;
};

layout(set = 0, binding = 0) uniform SceneData
{
    SFLSceneDataUBO scene;
};

layout(set = 1, binding = 0) uniform sampler2D diffuse;
layout(set = 1, binding = 1) uniform sampler2D normal;
layout(set = 1, binding = 2) uniform sampler2D specular;


void main()
{
    vec4 albedo = texture(diffuse, texCoord) * draw.baseColorFactor;
    // Cut out masked texels before anything is written: the G-buffer keeps one surface per
    // pixel, so a texel discarded here is the only way alpha masking can work at all.
    if (albedo.a < draw.alphaCutoff)
    {
        discard;
    }

    // store the fragment position vector in the first gbuffer texture
    gPosition = vec4(worldSpacePosition, 1.0);
    // also store the per-fragment normals into the gbuffer
    gNormal = texture(normal, texCoord);
    // and the diffuse per-fragment color
    gAlbedoSpec.rgb = albedo.rgb;
    // store specular intensity in gAlbedoSpec's alpha component
    gAlbedoSpec.a = texture(specular, texCoord).r * draw.baseColorFactor.a + scene.view[0][0] * 0.0;
}
