#version 330 core
// Generate each streak as two triangles with a repeatable starting position.
uniform mat4 vp;
uniform vec3 eye, weather;
out vec2 st;
out float opacity;
float hash(float n){
    uint v=uint(n)*1664525u+1013904223u;
    v=(v^(v>>16u))*2246822519u;
    v=(v^(v>>13u))*3266489917u;
    return float(v^(v>>16u))/4294967296.;
}
void main(){
    const vec2 quad[6]=vec2[6](vec2(-1,0),vec2(1,0),vec2(1,1),vec2(-1,0),vec2(1,1),vec2(-1,1));
    st=quad[gl_VertexID%6];
    float id=float(gl_VertexID/6)*7.;
    float t=weather.z;
    float x=-8.84-24.*pow(hash(id+1.),1.46);
    float y=fract(hash(id+2.)-t*(.48+.38*hash(id+3.)))*13.4;
    float z=mod(hash(id+4.)*52.+t*1.10,52.)-25.;
    vec3 center=vec3(x,y,z);
    float dist=length(center-eye);
    vec3 side=normalize(cross(eye-center,vec3(0,1,0)));
    float len=.076+.133*hash(id+5.);
    vec3 p=center+side*(st.x*(.004+dist*.00044))+vec3(0.,1.,-.14)*(st.y*len);
    opacity=(.13+.40*hash(id+6.))*(1.-smoothstep(6.,29.,dist))*weather.y;
    gl_Position=vp*vec4(p,1.);
}
