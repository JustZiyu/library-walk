#include "HelpOverlay.h"
#include "ShaderProgram.h"
#include <stb_image.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
constexpr const char* vertexSource=R"GLSL(#version 330 core
out vec2 uv;
void main() {
    vec2 p=vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position=vec4(p*2.0-1.0,0.0,1.0);
    uv=p;
}
)GLSL";

constexpr const char* fragmentSource=R"GLSL(#version 330 core
in vec2 uv;
out vec4 color;
uniform sampler2D controls;
uniform vec2 panelSize;
uniform int tip;
uniform float opacity;
uniform float hintLod;
uniform vec3 heading;
uniform vec3 action;

// Labels use top-left atlas coordinates. Texture loading flips the image vertically.
vec3 readLabel(vec3 box, float x, float y) {
    vec2 p=vec2(box.x+x,856.-box.y+y);
    // Use an explicit mip level inside the nonuniform branch.
    return textureLod(controls,p/vec2(1280.,856.),hintLod).rgb;
}

void main() {
    if(tip>=0){
        // Compose one hint from a heading and action, separated by a narrow rule.
        float width=heading.z+action.z+84.;
        vec2 p=(uv-vec2(.5,.064))*vec2(width,60.)/panelSize;
        vec2 d=abs(p)-vec2(width*.5-13.,17.);
        float dist=length(max(d,vec2(0)))+min(max(d.x,d.y),0.)-13.;
        if(dist>1.) discard;
        float x=p.x+width*.5-22.;
        float second=x-heading.z-40.;
        vec3 rgb=vec3(16.,57.,54.)/255.;
        if(abs(p.y)<16.5){
            if(x>=0. && x<heading.z) rgb=readLabel(heading,x,p.y);
            else if(second>=0. && second<action.z) rgb=readLabel(action,second,p.y);
            else if(abs(second+20.)<1. && abs(p.y)<12.) rgb=vec3(.62,.75,.70);
        }
        color=vec4(rgb,opacity*(1.-smoothstep(-1.,1.,dist)));
        return;
    }
    // The full guide is letterboxed against a translucent backdrop.
    vec2 p=(uv-.5)/panelSize+.5;
    vec4 panel=vec4(0.0);
    if(all(greaterThanEqual(p,vec2(0.0))) && all(lessThanEqual(p,vec2(1.0))))
        panel=texture(controls,p);
    const float shade=.55;
    float alpha=panel.a+(1.0-panel.a)*shade;
    color=vec4(panel.rgb*panel.a/alpha,alpha);
}
)GLSL";

}

HelpOverlay::HelpOverlay() {
    stbi_set_flip_vertically_on_load(true);
    std::unique_ptr<stbi_uc,decltype(&stbi_image_free)> pixels(
        stbi_load("assets/help_panel.png",&panelWidth,&panelHeight,nullptr,4),stbi_image_free);
    if (!pixels) throw std::runtime_error("Missing or invalid texture: assets/help_panel.png");

    program=ShaderProgram::build({"Guide vertex", vertexSource}, {"Guide fragment", fragmentSource});
    panelSize=glGetUniformLocation(program,"panelSize");
    glGenVertexArrays(1,&vao);
    glGenTextures(1,&texture);
    GLint boundTexture=0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&boundTexture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,panelWidth,panelHeight,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.get());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D,boundTexture);
}

HelpOverlay::~HelpOverlay() {
    glDeleteTextures(1,&texture);
    glDeleteVertexArrays(1,&vao);
    glDeleteProgram(program);
}

void HelpOverlay::draw(int width, int height,int tip,float opacity) const {
    if(width<=0 || height<=0) return;
    // Label boxes use the original 1280 by 856 design coordinates.
    struct Label { float x,y,w; };
    struct Hint { Label heading,action; };
    static constexpr Hint hints[]={
        {{ 44,738, 54},{122,738,167}},
        {{ 44,777, 54},{122,777,167}},
        {{ 44,816, 54},{122,816,167}},
        {{409,738,100},{535,738,190}},
        {{409,777,100},{535,777,258}},
        {{968,738,175},{535,816,200}},
        {{968,777,152},{535,816,200}},
        {{968,816,175},{535,816,200}}
    };
    if(tip>=int(sizeof(hints)/sizeof(hints[0]))) return;
    const bool showHint=tip>=0;
    const Hint& text=hints[showHint?tip:0];
    const float w=showHint ? text.heading.w+text.action.w+84.f : float(panelWidth);
    const float h=showHint ? 60.f : float(panelHeight);
    const float scale=showHint ? std::min(width*.91f/w,height*.072f/h)
                               : std::min(width*.94f/w,height*.92f/h);
    GLint oldProgram=0, oldVao=0, oldUnit=0, oldTexture=0;
    GLint oldSrc=0, oldDst=0, oldAlphaSrc=0, oldAlphaDst=0;
    GLboolean blend=glIsEnabled(GL_BLEND);
    glGetIntegerv(GL_CURRENT_PROGRAM,&oldProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVao);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&oldUnit);
    glGetIntegerv(GL_BLEND_SRC_RGB,&oldSrc);
    glGetIntegerv(GL_BLEND_DST_RGB,&oldDst);
    glGetIntegerv(GL_BLEND_SRC_ALPHA,&oldAlphaSrc);
    glGetIntegerv(GL_BLEND_DST_ALPHA,&oldAlphaDst);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&oldTexture);

    glUseProgram(program);
    glBindVertexArray(vao);
    glBindTexture(GL_TEXTURE_2D,texture);
    glUniform1i(glGetUniformLocation(program,"tip"),tip);
    glUniform1f(glGetUniformLocation(program,"opacity"),opacity);
    glUniform2f(panelSize,w*scale/width,h*scale/height);
    if(showHint){
        glUniform1f(glGetUniformLocation(program,"hintLod"),std::log2(panelHeight/(856.f*scale)));
        glUniform3f(glGetUniformLocation(program,"heading"),text.heading.x,text.heading.y,text.heading.w);
        glUniform3f(glGetUniformLocation(program,"action"),text.action.x,text.action.y,text.action.w);
    }
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    glDrawArrays(GL_TRIANGLES,0,3);

    glBlendFuncSeparate(oldSrc,oldDst,oldAlphaSrc,oldAlphaDst);
    if (!blend) glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D,oldTexture);
    glActiveTexture(oldUnit);
    glBindVertexArray(oldVao);
    glUseProgram(oldProgram);
}
