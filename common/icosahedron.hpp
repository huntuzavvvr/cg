#pragma once

#include "math.hpp"
#include <array>
#include <cstdint>
#include <algorithm>

namespace geometry {

struct Vertex {
    math::Vec3 position;
    math::Vec3 normal;
    math::Vec2 uv;
};

inline std::array<math::Vec3,12> positions() {
    const float phi=(1.0f+std::sqrt(5.0f))*0.5f;
    std::array<math::Vec3,12> p{{
        {-1,phi,0}, {1,phi,0}, {-1,-phi,0}, {1,-phi,0},
        {0,-1,phi}, {0,1,phi}, {0,-1,-phi}, {0,1,-phi},
        {phi,0,-1}, {phi,0,1}, {-phi,0,-1}, {-phi,0,1}
    }};
    for (auto& v:p) v=math::normalize(v);
    return p;
}

inline constexpr std::array<std::array<uint32_t,3>,20> faces{{
    {0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},
    {1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},
    {3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},
    {4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1}
}};

struct Mesh {
    std::array<Vertex,60> vertices;
    std::array<uint32_t,60> indices;
};

inline Mesh makeIcosahedron() {
    Mesh mesh{};
    const auto p=positions();
    for (size_t f=0;f<faces.size();++f) {
        const auto& face=faces[f];
        const auto normal=math::normalize(math::cross(p[face[1]]-p[face[0]], p[face[2]]-p[face[0]]));


        std::array<math::Vec2,3> uv{};
        for (size_t c=0;c<3;++c) {
            const auto v=p[face[c]];
            uv[c]={std::atan2(v.z,v.x)/(2*math::pi)+0.5f,std::acos(std::clamp(v.y,-1.0f,1.0f))/math::pi};
        }
        auto best=uv;
        float bestSpan=2;
        for (const auto anchor:uv) {
            auto candidate=uv;
            for (auto& coordinate:candidate) coordinate.x-=std::round(coordinate.x-anchor.x);
            const float low=std::min({candidate[0].x,candidate[1].x,candidate[2].x});
            const float high=std::max({candidate[0].x,candidate[1].x,candidate[2].x});
            if (high-low<bestSpan) {
                bestSpan=high-low;
                if (low<0) for (auto& coordinate:candidate) coordinate.x+=1;
                best=candidate;
            }
        }
        uv=best;
        for (size_t c=0;c<3;++c) {
            const auto v=p[face[c]];
            const size_t i=f*3+c;
            mesh.vertices[i]={v,normal,uv[c]};
            mesh.indices[i]=static_cast<uint32_t>(i);
        }
    }
    return mesh;
}

}
