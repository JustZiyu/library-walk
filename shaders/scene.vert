#version 330 core
// The attribute locations match the vertex layout in Renderer.cpp.
layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec3 vColor;
layout(location=3) in vec2 vTexture;
layout(location=4) in float vMaterial;

uniform mat4 model, view, projection, sunlight;
out vec3 position, normal, tint, shadowCoord;
out vec2 texCoord;
flat out int kind;

void main() {
    // Transform into world space before computing the two projections.
    vec4 world = model * vec4(vPosition,1.0);
    position = world.xyz;
    // The inverse transpose keeps normals perpendicular under nonuniform scaling.
    normal = transpose(inverse(mat3(model))) * vNormal;
    tint = vColor;
    // UVs interpolate across a triangle while the material index stays flat.
    texCoord = vTexture;
    kind = int(vMaterial);
    // Map orthographic light coordinates to texture coordinates and comparison depth.
    shadowCoord = (sunlight * world).xyz * 0.5 + 0.5;
    gl_Position = projection * view * world;
}
