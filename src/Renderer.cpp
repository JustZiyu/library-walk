#include "Renderer.h"
#include "Furnishings.h"
#include "ShaderProgram.h"
#include <fstream>
#include <stdexcept>
#include <string>
#include <iterator>
#include <memory>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include <stb_image.h>

namespace {
constexpr int shadowSize=4096, movingSize=1536;
// Afternoon, sunset and night. The night preset has no direct sunlight.
struct Lighting {
    Vec3 direction,direct,sky,window,room;
    float fixtures;
};
constexpr Lighting settings[]={
    {{-1,.525f,.407f}, {2.15f,1.96f,1.71f}, {.77f,.867f,.945f}, {.78f,.89f,1.f}, {.98f,1.f,1.05f}, .74f},
    {{-1,.245f,.268f}, {2.28f,1.14f,.46f}, {.981f,.776f,.608f}, {.475f,.423f,.426f}, {.72f,.675f,.63f}, 1.12f},
    {{-1,.38f,-.2f},   {0,0,0},             {.062f,.104f,.180f}, {.034f,.064f,.132f}, {.285f,.266f,.254f}, 1.55f}
};

std::string readSource(const char* path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error(std::string("Cannot open ") + path);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

GLuint loadProgram(const char* vertex, const char* fragment) {
    const auto vs = readSource(vertex);
    const auto fs = readSource(fragment);
    return ShaderProgram::build({vertex, vs.c_str()}, {fragment, fs.c_str()});
}

void matrix(GLuint program, const char* name, const Mat4& value) {
    glUniformMatrix4fv(glGetUniformLocation(program,name),1,GL_FALSE,value.m);
}

void vector3(GLuint program, const char* name, Vec3 v) {
    glUniform3f(glGetUniformLocation(program,name),v.x,v.y,v.z);
}

void bindMap(GLuint program, const char* name, int slot, GLuint texture) {
    glActiveTexture(GL_TEXTURE0+slot);
    glBindTexture(GL_TEXTURE_2D,texture);
    glUniform1i(glGetUniformLocation(program,name),slot);
}

// Center the diffuse maps around the base values used in surfaceColor.
void calibrateMaterial(stbi_uc* rgba,size_t count,Vec3 reference,float contrast){
    double sum[3]={};
    for(size_t p=0;p<count;++p)
        for(int c=0;c<3;++c)sum[c]+=rgba[4*p+c];
    const float ref[]={reference.x,reference.y,reference.z};
    stbi_uc curve[3][256];
    for(int c=0;c<3;++c){
        float mean=std::max(1.f,float(sum[c]/count));
        for(int i=0;i<256;++i){
            float value=255.f*ref[c]*(1.f+contrast*(i/mean-1.f));
            curve[c][i]=stbi_uc(std::clamp(value+.5f,0.f,255.f));
        }
    }
    for(size_t p=0;p<count;++p)
        for(int c=0;c<3;++c)rgba[4*p+c]=curve[c][rgba[4*p+c]];
}

void uploadMaterial(GLuint texture, const char* asset, int slot) {
    int width = 0, height = 0;
    using Image = std::unique_ptr<stbi_uc, decltype(&stbi_image_free)>;
    Image rgba(stbi_load(asset, &width, &height, nullptr, STBI_rgb_alpha), &stbi_image_free);
    if (!rgba) throw std::runtime_error(std::string("Could not decode ") + asset);

    // Apply the material response to the two Poly Haven CC0 maps in memory.
    const auto count = static_cast<size_t>(width) * height;
    switch (slot) {
        case 0: calibrateMaterial(rgba.get(), count, {.449f,.432f,.413f}, .91f); break;
        case 1: calibrateMaterial(rgba.get(), count, {.671f,.671f,.671f}, .72f); break;
    }
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.get());
    glGenerateMipmap(GL_TEXTURE_2D);
}

void checkFramebuffer() {
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Incomplete framebuffer");
}

void imageAttachment(GLuint texture, bool depth, int w, int h) {
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,depth ? GL_DEPTH_COMPONENT24 : GL_RGBA8,w,h,0,
                 depth ? GL_DEPTH_COMPONENT : GL_RGBA,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER,depth ? GL_DEPTH_ATTACHMENT : GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D,texture,0);
}
}

Renderer::Renderer(Library& scene) {
    program=loadProgram("shaders/scene.vert","shaders/scene.frag");
    depthProgram=loadProgram("shaders/shadow.vert","shaders/shadow.frag");
    postProgram=loadProgram("shaders/post.vert","shaders/post.frag");
    skyProgram=loadProgram("shaders/post.vert","shaders/sky.frag");
    rainProgram=loadProgram("shaders/rain.vert","shaders/rain.frag");

    // Static meshes stay in one VBO. Articulated parts only change their model transforms.
    std::vector<Vertex> vertices;
    auto collect = [&](int id, Mesh& mesh, std::vector<Batch>& batches) {
        if (mesh.vertices.empty()) return;
        // Compute local bounds per triangle batch before releasing CPU geometry.
        constexpr int step=3*8192;
        for(int start=0;start<int(mesh.vertices.size());start+=step){
            int count=std::min(step,int(mesh.vertices.size())-start);
            Vec3 lo=mesh.vertices[start].position,hi=lo;
            for(int j=start+1;j<start+count;j++){
                Vec3 p=mesh.vertices[j].position;
                lo={std::min(p.x,lo.x),std::min(p.y,lo.y),std::min(p.z,lo.z)};
                hi={std::max(p.x,hi.x),std::max(p.y,hi.y),std::max(p.z,hi.z)};
            }
            batches.push_back({id,int(vertices.size())+start,count,lo,hi});
        }
        vertices.insert(vertices.end(),mesh.vertices.begin(),mesh.vertices.end());
        std::vector<Vertex>().swap(mesh.vertices);
    };
    for (int i=0; i<int(scene.nodes.size()); ++i) {
        collect(i,scene.nodes[i].solid,i>=scene.walkers.firstNode?students:opaque);
        collect(i,scene.nodes[i].glass,transparent);
    }
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    glGenBuffers(1,&vbo);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STATIC_DRAW);
    auto attribute=[](GLuint location,int count,size_t offset) {
        glEnableVertexAttribArray(location);
        glVertexAttribPointer(location,count,GL_FLOAT,GL_FALSE,sizeof(Vertex),
                              reinterpret_cast<void*>(offset));
    };
    auto layout=[&](){
        attribute(0,3,offsetof(Vertex,position));
        attribute(1,3,offsetof(Vertex,normal));
        attribute(2,3,offsetof(Vertex,color));
        attribute(3,2,offsetof(Vertex,uv));
        attribute(4,1,offsetof(Vertex,material));
    };
    layout();
    // Rebuild only the page buffer when a sheet turns.
    glGenVertexArrays(1,&paperVao);
    glBindVertexArray(paperVao);
    glGenBuffers(1,&paperVbo);
    glBindBuffer(GL_ARRAY_BUFFER,paperVbo);
    layout();
    glBindVertexArray(vao);

    // Keep the slot order in sync with the sampler bindings in draw().
    const char* files[]={"assets/nut_Diffuse.jpg","assets/linen_Diffuse.jpg","assets/stone.png",
                         "assets/campus_leaves.png","assets/print.png","assets/paper.png","assets/notebook_ui.png",
                         "assets/study_pages.png","assets/wayfinding.png"};
    glGenTextures(mapCount,maps);
    static_assert(sizeof(files)/sizeof(files[0]) == mapCount);
    stbi_set_flip_vertically_on_load(true);
    for (int i=0; i<mapCount; ++i) uploadMaterial(maps[i],files[i],i);

    // Use the same desk layout for objects and their contact shadows.
    glUseProgram(program);
    using namespace Plan::Sample;
    glUniform3f(glGetUniformLocation(program,"bar"),barY,barZ,barHalf);
    glUniform4f(glGetUniformLocation(program,"sampleTop"),half,rear,corner,foot);
    glUniform4f(glGetUniformLocation(program,"layoutPods"),Plan::centerX,Plan::firstZ,Plan::spacing,float(Plan::rows-1));
    glUniform2f(glGetUniformLocation(program,"legSpacing"),Plan::footX,Plan::footZ);
    for(int id=0;id<2*Plan::rows;id++){
        auto location=[&](std::string name){
            return glGetUniformLocation(program,(name+"["+std::to_string(id)+"]").c_str());
        };
        auto placement=[&](const char* name,Vec3 p,float yaw){
            float a=radians(yaw);
            glUniform4f(location(name),p.x,p.z,std::cos(a),std::sin(a));
        };
        const auto& d=deskLayout(id);
        placement("bookPose",d.textbook,d.bookYaw);
        placement("padPose",d.notes,d.notesYaw);
        glUniform4f(location("computerCup"),d.computer.x,d.computer.z,d.bottle.x,d.bottle.z);
        glUniform4f(location("mousePen"),d.mousePos.x,d.mousePos.z,d.pencil.x,d.pencil.z);
        const auto& seat=scene.nodes.at(scene.readingChairs[id]);
        Vec3 axis=seat.world.direction({1,0,0});
        glUniform4f(location("chairPose"),seat.world.m[12],seat.world.m[14],axis.x,-axis.z);
    }

    // Shadow maps store depth only, with hardware depth comparisons.
    auto depthTarget=[&](GLuint& shadowFbo,GLuint& shadowMap,int size){
        glGenFramebuffers(1,&shadowFbo);
        glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo);
        glGenTextures(1,&shadowMap);
        imageAttachment(shadowMap,true,size,size);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        checkFramebuffer();
    };
    depthTarget(shadowFbo,shadowMap,shadowSize);
    depthTarget(movingFbo,movingMap,movingSize);
    glGenFramebuffers(1,&multisampleFbo);
    glGenFramebuffers(1,&resolvedFbo);
    glGenRenderbuffers(1,&colorBuffer);
    glGenRenderbuffers(1,&depthBuffer);
    glGenTextures(1,&colorImage);
    glGenTextures(1,&depthImage);
}

void Renderer::resize(int w, int h) {
    width=w;
    height=h;
    glBindFramebuffer(GL_FRAMEBUFFER,multisampleFbo);
    GLint samples=1;
    glGetIntegerv(GL_MAX_SAMPLES,&samples);
    samples=std::min(samples,4);
    glBindRenderbuffer(GL_RENDERBUFFER,colorBuffer);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER,samples,GL_RGBA8,w,h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,colorBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER,depthBuffer);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER,samples,GL_DEPTH_COMPONENT24,w,h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depthBuffer);
    checkFramebuffer();
    glBindFramebuffer(GL_FRAMEBUFFER,resolvedFbo);
    imageAttachment(colorImage,false,w,h);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    imageAttachment(depthImage,true,w,h);
    checkFramebuffer();
}

// Cull only when all eight corners lie outside the same clip plane.
bool Renderer::Batch::outsideView(const Mat4& mvp) const {
    bool left=true,right=true,below=true,above=true,nearSide=true,farSide=true;
    for(float x:{low.x,high.x})for(float y:{low.y,high.y})for(float z:{low.z,high.z}){
        Vec3 p=mvp.point({x,y,z});
        float w=mvp.m[3]*x+mvp.m[7]*y+mvp.m[11]*z+mvp.m[15]+.0001f;
        left &= p.x < -w; right &= p.x > w;
        below &= p.y < -w; above &= p.y > w;
        nearSide &= p.z < -w; farSide &= p.z > w;
    }
    return left||right||below||above||nearSide||farSide;
}

void Renderer::submit(const Library& scene, GLuint shader, const std::vector<Batch>& batches,
                      const Mat4* viewProjection) {
    for (const Batch& batch : batches) {
        const auto& world=scene.nodes[batch.node].world;
        if(viewProjection && batch.outsideView((*viewProjection)*world))continue;
        matrix(shader,"model",world);
        glDrawArrays(GL_TRIANGLES,batch.first,batch.count);
    }
}

void Renderer::draw(const Library& scene, const Camera& camera, int w, int h) {
    if (w!=width || h!=height) resize(w,h);
    glEnable(GL_DEPTH_TEST);
    glBindVertexArray(vao);

    auto light=settings[scene.period];
    // Clouds dim the daylight independently of the indoor fixtures.
    float cloud=scene.cloud, rain=scene.rain;
    light.direct=light.direct*((1.f-.94f*cloud)*(1.f-rain));
    Vec3 gray=scene.period==0 ? Vec3{.775f,.816f,.842f} :
              scene.period==1 ? Vec3{.554f,.560f,.606f} : Vec3{.089f,.121f,.175f};
    light.sky=light.sky*(1.f-cloud)+gray*(cloud*(1.f-.26f*rain));
    light.window=light.window*(1.f-cloud)+gray*((scene.period==2?.61f:.96f)*cloud*(1.f-.40f*rain));
    light.room=light.room*(1.f-(scene.period==2?.04f:.17f)*cloud-.055f*rain);
    light.fixtures+=.16f*cloud;
    auto weatherUniforms=[&](GLuint shader){
        glUniform1i(glGetUniformLocation(shader,"period"),scene.period);
        glUniform3f(glGetUniformLocation(shader,"weather"),cloud,rain,scene.weatherTime);
    };
    // Render an orthographic depth pass from the sun, then compare depths in the camera pass.
    bool changed=scene.period!=lastPeriod;
    if(changed){
        Vec3 target{0,3.8f,.3f};
        sunlight=ortho(15.7f,11.3f,1,71)*lookAt(target+unit(light.direction)*36.f,target);
        lastPeriod=scene.period;
    }
    // Invalidate the static shadow map only when geometry or lighting changes.
    if (scene.period!=2 && (changed || scene.doorAngle!=lastDoor || scene.armAngle!=lastArm)) {
        glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo);
        glViewport(0,0,shadowSize,shadowSize);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(depthProgram);
        matrix(depthProgram,"sunlight",sunlight);
        bindMap(depthProgram,"leaves",3,maps[3]);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.7f,3.f);
        submit(scene,depthProgram,opaque);
        glDisable(GL_POLYGON_OFFSET_FILL);
        lastDoor=scene.doorAngle;
        lastArm=scene.armAngle;
    }

    // Pedestrians cast shadows into a smaller map that updates every frame.
    if(scene.period!=2 && rain<1.f){
        glBindFramebuffer(GL_FRAMEBUFFER,movingFbo);
        glViewport(0,0,movingSize,movingSize);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(depthProgram);
        matrix(depthProgram,"sunlight",sunlight);
        bindMap(depthProgram,"leaves",3,maps[3]);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.7f,3.f);
        submit(scene,depthProgram,students,&sunlight);
        glDisable(GL_POLYGON_OFFSET_FILL);
    }

    glBindFramebuffer(GL_FRAMEBUFFER,multisampleFbo);
    glViewport(0,0,w,h);
    glClearColor(light.sky.x,light.sky.y,light.sky.z,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glUseProgram(program);
    // The overhead view needs an alternative up vector when facing straight down.
    Mat4 view=camera.pitch==-90.f ? lookAt(camera.eye,camera.eye-up,{0,0,-1})
                                  : lookAt(camera.eye,camera.eye+camera.forward());
    Mat4 projection=perspective(camera.fov,float(w)/h,.045f,95.f);
    projection.m[9]=camera.shift;
    matrix(program,"view",view);
    matrix(program,"projection",projection);
    matrix(program,"sunlight",sunlight);
    vector3(program,"eye",camera.eye);
    vector3(program,"sun",unit(light.direction));
    vector3(program,"sunColor",light.direct);
    vector3(program,"horizon",light.sky);
    vector3(program,"windowFill",light.window);
    vector3(program,"roomFill",light.room);
    glUniform1f(glGetUniformLocation(program,"fixtures"),light.fixtures);
    weatherUniforms(program);
    glUniform1i(glGetUniformLocation(program,"lampOn"),scene.lampOn);
    glUniform1f(glGetUniformLocation(program,"lampIntensity"),scene.lampIntensity);
    // The middle spotlight follows the articulated lamp at A02.
    glUniform3fv(glGetUniformLocation(program,"lamps"),3,&scene.lights[0].x);
    glUniform3fv(glGetUniformLocation(program,"lampDirections"),3,&scene.lightDirections[0].x);
    const char* names[]={"oak","linen","stone","leaves","printed","pages"};
    for (int i=0; i<6; ++i) bindMap(program,names[i],i,maps[i]);
    bindMap(program,"sunDepth",6,shadowMap);
    bindMap(program,"movingDepth",11,movingMap);
    bindMap(program,"computerUI",8,maps[6]);
    bindMap(program,"studyPages",9,maps[7]);
    bindMap(program,"signs",10,maps[8]);
    glUniform1i(glGetUniformLocation(program,"displayOn"),scene.screenOn);
    // Alpha-to-coverage smooths the edges of glyphs and foliage.
    glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    const Mat4 viewProjection=projection*view;
    submit(scene,program,opaque,&viewProjection);
    submit(scene,program,students,&viewProjection);
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);

    const auto& pages=scene.reading.pages.vertices;
    glBindVertexArray(paperVao);
    if(paperRevision!=scene.reading.revision){
        glBindBuffer(GL_ARRAY_BUFFER,paperVbo);
        glBufferData(GL_ARRAY_BUFFER,pages.size()*sizeof(Vertex),pages.data(),GL_DYNAMIC_DRAW);
        paperRevision=scene.reading.revision;
    }
    matrix(program,"model",Mat4{});
    glEnable(GL_CULL_FACE);
    glDrawArrays(GL_TRIANGLES,0,GLsizei(pages.size()));
    glDisable(GL_CULL_FACE);
    glBindVertexArray(vao);

    // Sky fills the uncovered pixels. Geometry occludes the outdoor rain.
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LEQUAL);
    glDepthRange(1.,1.);
    glUseProgram(skyProgram);
    weatherUniforms(skyProgram);
    matrix(skyProgram,"view",view);
    glUniform3f(glGetUniformLocation(skyProgram,"lens"),projection.m[0],projection.m[5],camera.shift);
    vector3(skyProgram,"horizon",light.sky);
    glDrawArrays(GL_TRIANGLES,0,3);
    glDepthRange(0.,1.);
    glDepthFunc(GL_LESS);
    if(rain>0.f){
        glUseProgram(rainProgram);
        weatherUniforms(rainProgram);
        matrix(rainProgram,"vp",viewProjection);
        vector3(rainProgram,"eye",camera.eye);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDrawArrays(GL_TRIANGLES,0,6*19000);
        glDisable(GL_BLEND);
    }
    glDepthMask(GL_TRUE);
    glUseProgram(program);

    // Resolve opaque colors to a separate attachment before sampling them for refraction.
    Vec3 c{Plan::roomX,1.66f,Plan::boothZ};
    if(rain>0.f || dot(c-camera.eye,camera.forward())> -2.72f){
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,resolvedFbo);
        glBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,multisampleFbo);
    }
    bindMap(program,"behindGlass",7,colorImage);
    // Transparent geometry tests depth without writing it.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    submit(scene,program,transparent);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // Resolve color and depth before the screen-space contact pass.
    glBindFramebuffer(GL_READ_FRAMEBUFFER,multisampleFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,resolvedFbo);
    glBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT,GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(postProgram);
    bindMap(postProgram,"colorImage",0,colorImage);
    bindMap(postProgram,"depthImage",1,depthImage);
    glUniform4f(glGetUniformLocation(postProgram,"proj"),projection.m[0],projection.m[5],
                projection.m[10],projection.m[14]);
    glUniform1f(glGetUniformLocation(postProgram,"shift"),camera.shift);

    glDrawArrays(GL_TRIANGLES,0,3);
}

Renderer::~Renderer() {
    glDeleteBuffers(1,&paperVbo);
    glDeleteVertexArrays(1,&paperVao);
    glDeleteProgram(rainProgram);
    glDeleteProgram(skyProgram);
    glDeleteTextures(1,&movingMap);
    glDeleteFramebuffers(1,&movingFbo);
    glDeleteBuffers(1,&vbo);
    glDeleteVertexArrays(1,&vao);
    glDeleteTextures(mapCount,maps);
    glDeleteTextures(1,&shadowMap);
    glDeleteTextures(1,&colorImage);
    glDeleteTextures(1,&depthImage);
    glDeleteFramebuffers(1,&shadowFbo);
    glDeleteFramebuffers(1,&multisampleFbo);
    glDeleteFramebuffers(1,&resolvedFbo);
    glDeleteRenderbuffers(1,&colorBuffer);
    glDeleteRenderbuffers(1,&depthBuffer);
    glDeleteProgram(program);
    glDeleteProgram(depthProgram);
    glDeleteProgram(postProgram);
}
