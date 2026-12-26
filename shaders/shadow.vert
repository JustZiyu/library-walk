#version 330 core
layout(location=0) in vec3 vPosition;
layout(location=3) in vec2 vTexture;
layout(location=4) in float vMaterial;
uniform mat4 model, sunlight;
out vec2 uv;
flat out int kind;

void main() {
    uv = vTexture;
    kind = int(vMaterial);
    gl_Position = sunlight * model * vec4(vPosition,1.0);
}
