#version 450

layout(location = 0) in vec2 texCoords;
layout(location = 0) out vec4 finalColor;

layout(set = 0, binding = 0) uniform SceneData
{
    mat4 view;
    mat4 proj;
    vec4 cameraPos;
    vec4 directionalLightColor;
    vec4 directionalLightDirectionAndIntensity;
} scene;

layout(set = 1, binding = 0) uniform sampler2D gPosition;
layout(set = 1, binding = 1) uniform sampler2D gNormal;
layout(set = 1, binding = 2) uniform sampler2D gAlbedoSpec;

void main()
{
    const vec3 fragPos = texture(gPosition, texCoords).xyz;
    const vec3 normal = normalize(texture(gNormal, texCoords).xyz);
    const vec4 albedoSpec = texture(gAlbedoSpec, texCoords);

    const vec3 viewDirection = normalize(scene.cameraPos.xyz - fragPos);
    const vec3 lightDirection = normalize(-scene.directionalLightDirectionAndIntensity.xyz);
    const float lightIntensity = scene.directionalLightDirectionAndIntensity.w;
    const float normalLight = max(dot(normal, lightDirection), 0.0);

    float specular = 0.0;
    if (normalLight > 0.0)
    {
        const vec3 halfDirection = normalize(lightDirection + viewDirection);
        specular = pow(max(dot(normal, halfDirection), 0.0), 200.0) * albedoSpec.a;
    }

    const vec3 radiance = scene.directionalLightColor.rgb * lightIntensity;
    const vec3 ambient = albedoSpec.rgb * 0.05;
    const vec3 diffuse = albedoSpec.rgb * normalLight * radiance;
    const vec3 specularColor = vec3(specular) * radiance;

    finalColor = vec4(ambient + diffuse + specularColor, 1.0);
}
