#pragma once
#include "Library.h"
#include <glad/gl.h>

struct Camera {
    static constexpr float defaultFov=55.f;
    Vec3 eye;
    float yaw=0, pitch=0, shift=0; // Vertical lens shift keeps the entrance uprights parallel.
    float fov=defaultFov;
    Vec3 forward() const;
    void preset(int number);
};

class Renderer {
public:
    explicit Renderer(Library& library);
    ~Renderer();
    void draw(const Library& library, const Camera& camera, int width, int height);

private:
    struct Batch {
        int node, first, count;
        Vec3 low, high;
        bool outsideView(const Mat4& mvp) const;
    };
    std::vector<Batch> opaque, transparent;
    GLuint vao=0, vbo=0;
    GLuint paperVao=0, paperVbo=0;
    unsigned paperRevision=~0u;
    GLuint skyProgram=0, rainProgram=0;
    GLuint movingFbo=0, movingMap=0;
    std::vector<Batch> students;
    GLuint program=0, depthProgram=0, postProgram=0;
    static constexpr int mapCount=9;
    GLuint maps[mapCount]={};
    GLuint shadowFbo=0, shadowMap=0;
    GLuint multisampleFbo=0, colorBuffer=0, depthBuffer=0;
    GLuint resolvedFbo=0, colorImage=0, depthImage=0;
    int width=0, height=0;
    Mat4 sunlight;
    int lastPeriod=-1;
    float lastDoor=-1, lastArm=-100;

    void resize(int w, int h);
    void submit(const Library& scene, GLuint shader, const std::vector<Batch>& batches,
                const Mat4* viewProjection=nullptr);
};
