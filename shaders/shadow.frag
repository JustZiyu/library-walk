#version 330 core
in vec2 uv;
flat in int kind;
uniform sampler2D leaves;

void main() {
    // Only write depth. Discard gaps in the foliage mask and decals on solid surfaces.
    if (kind == 8 || (kind == 5 && texture(leaves,uv).a < 0.5)) discard;
}
