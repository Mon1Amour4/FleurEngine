# Deferred Lighting Pass Design

## Goal

Add the shader resources for a separate Vulkan deferred Lighting Pass. The existing `deferredFragment.frag` remains the first-stage G-Buffer writer.

## Shader-only milestone

`deferredLightingVertex.vert` draws a fullscreen triangle using `gl_VertexIndex` and emits screen UVs. `deferredLightingFragment.frag` reads G-Buffer position, normal, and albedo/specular textures, then evaluates ambient, directional diffuse, and directional Blinn-Phong specular lighting from the existing scene UBO.

The shader-only milestone supplies a fullscreen triangle vertex shader and a directional-light fragment shader. Vulkan pipeline creation, descriptor allocation, swapchain rendering, point lights, and shadow-map sampling remain subsequent integration work.
