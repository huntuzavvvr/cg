#pragma once

#include <array>
#include <cmath>

namespace math {

constexpr float pi = 3.14159265358979323846f;
constexpr float radians(float degrees) { return degrees * pi / 180.0f; }

struct Vec2 { float x{}, y{}; };

struct Vec3 { float x{}, y{}, z{}; };
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x*s, a.y*s, a.z*s}; }
inline float dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
inline float length(Vec3 v) { return std::sqrt(dot(v,v)); }
inline Vec3 normalize(Vec3 v) { return v * (1.0f / length(v)); }


struct alignas(16) Mat4 {
    std::array<float,16> data{};
    float& operator()(int row, int column) { return data[column*4+row]; }
    float operator()(int row, int column) const { return data[column*4+row]; }
};
inline Mat4 identity() {
    Mat4 m;
    for (int i=0;i<4;++i) m(i,i)=1.0f;
    return m;
}
inline Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 m;
    for (int c=0;c<4;++c)
        for (int r=0;r<4;++r)
            for (int k=0;k<4;++k) m(r,c)+=a(r,k)*b(k,c);
    return m;
}
inline std::array<float,4> transform(const Mat4& m, std::array<float,4> p) {
    std::array<float,4> result{};
    for (int r=0;r<4;++r)
        for (int c=0;c<4;++c) result[r]+=m(r,c)*p[c];
    return result;
}
inline Mat4 translation(Vec3 p) {
    auto m=identity(); m(0,3)=p.x; m(1,3)=p.y; m(2,3)=p.z; return m;
}
inline Mat4 scaling(Vec3 p) {
    auto m=identity(); m(0,0)=p.x; m(1,1)=p.y; m(2,2)=p.z; return m;
}
inline Mat4 orthographic(float extent,float aspect,float nearZ,float farZ) {
    auto m=identity(); m(0,0)=1/(extent*aspect); m(1,1)=-1/extent;
    m(2,2)=1/(nearZ-farZ); m(2,3)=nearZ/(nearZ-farZ); return m;
}
inline Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 up) {
    const Vec3 f=normalize(target-eye), s=normalize(cross(f,up)), u=cross(s,f);
    auto m=identity();
    m(0,0)=s.x; m(0,1)=s.y; m(0,2)=s.z; m(0,3)=-dot(s,eye);
    m(1,0)=u.x; m(1,1)=u.y; m(1,2)=u.z; m(1,3)=-dot(u,eye);
    m(2,0)=-f.x; m(2,1)=-f.y; m(2,2)=-f.z; m(2,3)=dot(f,eye);
    return m;
}

inline Mat4 perspective(float fovRadians, float aspect, float nearZ, float farZ) {
    Mat4 m; const float t=std::tan(fovRadians*0.5f);
    m(0,0)=1.0f/(aspect*t); m(1,1)=-1.0f/t;
    m(2,2)=farZ/(nearZ-farZ); m(2,3)=farZ*nearZ/(nearZ-farZ); m(3,2)=-1.0f;
    return m;
}
}
