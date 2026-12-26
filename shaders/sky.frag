#version 330 core
// Intersect the view ray with the cloud layer and advect the samples with the wind.
in vec2 uv;
out vec4 color;
uniform mat4 view;
uniform vec3 lens, weather, horizon;
uniform int period;
float noise21(vec2 a) {
    vec3 p=fract(a.xyx*vec3(.1031,.1030,.0973));
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
float valueNoise(vec2 p){
    vec2 i=floor(p), f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(noise21(i),noise21(i+vec2(1,0)),f.x),
               mix(noise21(i+vec2(0,1)),noise21(i+vec2(1)),f.x),f.y);
}
void main(){
    vec3 ray=transpose(mat3(view))*normalize(vec3((uv*2.-1.+vec2(0,lens.z))/lens.xy,-1.));
    float altitude=smoothstep(-.02,.52,ray.y);
    vec3 clearSky=period==0?mix(vec3(.944,.949,.937),vec3(.536,.722,.874),altitude):
                  period==1?mix(vec3(1.,.805,.6),vec3(.457,.535,.704),altitude):
                            mix(vec3(.142,.185,.257),vec3(.025,.051,.123),altitude);
    vec3 sky=mix(horizon,clearSky,.88);
    if(weather.x>0.){
        vec2 p=ray.xz/(max(ray.y,0.)+.135)*1.85+vec2(.034,-.012)*weather.z;
        float density=0., a=.5;
        for(int i=0;i<5;i++){
            density+=a*valueNoise(p);
            p=mat2(1.7,-1.13,1.13,1.7)*p+vec2(8.42,5.19);
            a*=.5;
        }
        vec3 cloud=horizon*(1.17-.24*altitude+(.48-density)*.40);
        sky=mix(sky,cloud,weather.x);
    }
    color=vec4(sky,1.);
}
