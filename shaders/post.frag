#version 330 core
in vec2 uv;
uniform sampler2D colorImage, depthImage;
uniform vec4 proj;
uniform float shift;
out vec4 color;

// Reconstruct view-space positions and reject distant occluders.
vec3 pointAt(vec2 tc) {
    float z = proj.w / (texture(depthImage,tc).r*2.0-1.0+proj.z);
    return vec3((tc*2.0-1.0+vec2(0,shift))/proj.xy,-1.0)*z;
}

vec3 tangent(vec3 p, vec2 offset) {
    vec3 a = pointAt(uv+offset)-p;
    vec3 b = p-pointAt(uv-offset);
    return abs(a.z) < abs(b.z) ? a : b;
}

// Estimate local occlusion from camera depth independently of the sunlight pass.
float ambientOcclusion() {
    vec3 p = pointAt(uv);
    if (p.z < -27.0) return 1.0;
    vec2 pixel = 1.0/vec2(textureSize(depthImage,0));
    vec3 normal = normalize(cross(tangent(p,vec2(pixel.x,0)),tangent(p,vec2(0,pixel.y))));
    float radius = min(0.43,-0.047*p.z);
    vec2 spread = proj.xy*radius/(-2.0*p.z);
    float occlusion = 0.0;
    // Rotate the sample pattern per pixel to reduce banding.
    float phase=6.283185*fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    vec2 dir=vec2(cos(phase),sin(phase));
    for (int i=0; i<16; ++i) {
        float t = (float(i)+1.0)/16.0;
        vec2 shift = round(dir*spread*(0.05+t*t)/pixel)*pixel;
        vec3 delta = pointAt(uv+shift)-p;
        float dist = max(length(delta),0.0001);
        occlusion += max(dot(normal,delta)/dist-0.09,0.0)*(1.0-smoothstep(0.0,radius,dist));
        dir = mat2(-0.73737,0.67549,-0.67549,-0.73737)*dir;
    }
    return max(0.55,1.0-occlusion*0.112);
}

void main() {
    vec3 c = texture(colorImage,uv).rgb;
    float shade = texture(depthImage,uv).r==1. ? 1. : ambientOcclusion();
    float corner = dot(uv-0.5,uv-0.5);
    color = vec4(c*shade*(1.015-0.115*corner),1.0);
}
