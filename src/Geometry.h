#pragma once
#include "Math.h"
#include <vector>

// These IDs match the material branches in scene.frag.
enum Material { Paint, Oak, Linen, Metal, Floor, Leaves, Glow, Glass, Label, Turf, Veneer, Spine,
                Reeded, Print, Monitor, Desktop, LaptopScreen, KeyLegend, StudyPaper, StudyScreen, Wayfinding, Contact };

struct Surface {
    Vec3 color;
    Material kind;
    constexpr Surface(unsigned rgb, Material type=Paint) :
        color{(rgb>>16)/255.f, ((rgb>>8)&255)/255.f, (rgb&255)/255.f}, kind(type) {}
};

// This layout must agree with the attribute bindings in Renderer.cpp.
struct Vertex {
    Vec3 position, normal, color;
    Vec2 uv;
    float material;
};

struct Mesh {
    std::vector<Vertex> vertices;

    void slab(Vec3 center, Vec3 size, float corner, float bevel, Surface s);
    void pad(Vec3 center, Vec3 size, float radius, Surface s, bool piping=true);
    void lathe(Vec3 base, std::initializer_list<Vec2> profile, Surface s,int n=32);
    // Soft rectangular or elliptical contact shadows lie just above the supporting surface.
    void contact(Vec3 p,float w,float d,float yaw=0,bool round=false);
    void transform(size_t start, const Mat4& pose);

    void triangle(Vec3 a, Vec3 b, Vec3 c, Surface s);
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Surface s,
              Vec2 uv0={0,0}, Vec2 uv1={1,1});
    void box(Vec3 center, Vec3 size, Surface s);
    void rounded(Vec3 center, Vec3 size, float radius, Surface s);
    void rod(Vec3 bottom, Vec3 top, float r0, float r1, Surface s, int segments=16);

    // The two axes encode the label size and their cross product determines its normal.
    void label(Vec3 center, Vec3 across, Vec3 vertical, int index, unsigned rgb=0xffffff);
};
