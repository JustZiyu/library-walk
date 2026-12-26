#version 330 core
in vec2 st;
in float opacity;
out vec4 color;
uniform int period;
void main(){
    float thin=(1.-abs(st.x))*(1.-st.y*.88)*smoothstep(0.,.11,st.y);
    color=vec4(period==2?vec3(.61,.74,.85):vec3(.89,.94,.98),opacity*thin);
}
