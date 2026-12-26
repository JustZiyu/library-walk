#pragma once
#include <algorithm>
#include <cmath>

constexpr float pi = 3.14159265359f;
constexpr float radians(float degrees) { return degrees * (pi / 180.f); }

struct Vec2 { float x, y; };
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(Vec3 b) const { return {x+b.x, y+b.y, z+b.z}; }
    Vec3 operator-(Vec3 b) const { return {x-b.x, y-b.y, z-b.z}; }
    Vec3 operator*(float s) const { return {x*s, y*s, z*s}; }
};
inline float dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
inline float length(Vec3 v) { return std::sqrt(dot(v,v)); }
inline Vec3 unit(Vec3 v) { return v * (1.f / std::max(1e-8f, length(v))); }
constexpr Vec3 up{0,1,0};

// Matrices are column-major. A * B applies B first to a column vector.
struct Mat4 {
    float m[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};

    Mat4 operator*(const Mat4& b) const {
        Mat4 result;
        for (int col=0; col<4; ++col) {
            for (int row=0; row<4; ++row) {
                float sum = 0;
                for (int k=0; k<4; ++k)
                    sum += m[k*4+row] * b.m[col*4+k];
                result.m[col*4+row] = sum;
            }
        }
        return result;
    }
    // Directions use w = 0, so translation only affects points.
    Vec3 direction(Vec3 v) const {
        return {m[0]*v.x + m[4]*v.y + m[8]*v.z,
                m[1]*v.x + m[5]*v.y + m[9]*v.z,
                m[2]*v.x + m[6]*v.y + m[10]*v.z};
    }
    Vec3 point(Vec3 v) const { return direction(v)+Vec3{m[12],m[13],m[14]}; }
};

inline Mat4 translate(Vec3 t) {
    Mat4 a;
    a.m[12] = t.x;
    a.m[13] = t.y;
    a.m[14] = t.z;
    return a;
}
inline Mat4 rotateY(float degrees) {
    float c = std::cos(radians(degrees)), s = std::sin(radians(degrees));
    return {{c,0,-s,0, 0,1,0,0, s,0,c,0, 0,0,0,1}};
}
inline Mat4 rotateZ(float degrees) {
    float c = std::cos(radians(degrees)), s = std::sin(radians(degrees));
    return {{c,s,0,0, -s,c,0,0, 0,0,1,0, 0,0,0,1}};
}
inline Mat4 rotateX(float degrees) {
    float c = std::cos(radians(degrees)), s = std::sin(radians(degrees));
    return {{1,0,0,0, 0,c,s,0, 0,-s,c,0, 0,0,0,1}};
}

// Build an orthonormal camera basis and translate the eye to the origin.
inline Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 referenceUp=up) {
    Vec3 back = unit(eye-target);
    Vec3 right = unit(cross(referenceUp,back));
    Vec3 top = cross(back,right);
    return {{right.x,top.x,back.x,0, right.y,top.y,back.y,0, right.z,top.z,back.z,0,
             -dot(right,eye),-dot(top,eye),-dot(back,eye),1}};
}
inline Mat4 perspective(float fov, float aspect, float nearZ, float farZ) {
    // The vertical field of view is measured in degrees.
    float f = 1.f/std::tan(radians(fov)*.5f);
    float d = nearZ-farZ;
    return {{f/aspect,0,0,0, 0,f,0,0, 0,0,(farZ+nearZ)/d,-1, 0,0,2*nearZ*farZ/d,0}};
}
inline Mat4 ortho(float halfWidth, float halfHeight, float nearZ, float farZ) {
    // Sunlight uses an orthographic projection to keep parallel rays parallel.
    float d = nearZ-farZ;
    return {{1/halfWidth,0,0,0, 0,1/halfHeight,0,0, 0,0,2/d,0, 0,0,(farZ+nearZ)/d,1}};
}
