#include "icosahedron.hpp"
#include <algorithm>
#include <iostream>
#include <map>
#include <stdexcept>

void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
bool near(float a, float b) { return std::abs(a-b)<0.0001f; }

int main() {
    try {
        const auto positions=geometry::positions();
        std::map<std::pair<uint32_t,uint32_t>,unsigned> edges;
        float edgeLength=-1;
        for (const auto& face:geometry::faces) {
            const auto a=positions[face[0]], b=positions[face[1]], c=positions[face[2]];
            require(math::dot(math::cross(b-a,c-a),a+b+c)>0,"Face winding must point outward");
            for (int i=0;i<3;++i) {
                const auto edge=std::minmax(face[i],face[(i+1)%3]);
                ++edges[edge];
                const float length=math::length(positions[edge.first]-positions[edge.second]);
                if (edgeLength<0) edgeLength=length;
                require(near(length,edgeLength),"All icosahedron edges must be equal");
            }
        }
        require(edges.size()==30,"Icosahedron must have 30 edges");
        for (const auto& [edge,count]:edges) {
            (void)edge;
            require(count==2,"A closed surface must have exactly two faces per edge");
        }
        require(positions.size()+geometry::faces.size()==edges.size()+2,"Euler characteristic must be 2");
        for (auto p:positions) require(near(math::length(p),1),"Vertices must lie on the unit sphere");
        const auto mesh=geometry::makeIcosahedron();
        for (const auto& v:mesh.vertices) {
            require(near(math::length(v.normal),1),"Normals must be unit length");
            require(std::isfinite(v.uv.x) && v.uv.y>=0 && v.uv.y<=1,"UV coordinates must be finite and valid");
        }
        {
            const auto p=math::perspective(math::radians(50),1.5f,0.1f,100);
            auto n=math::transform(p,{0,0,-0.1f,1}), f=math::transform(p,{0,0,-100,1});
            require(near(n[2]/n[3],0) && near(f[2]/f[3],1),"Vulkan near/far depth must map to [0,1]");
            require(p(1,1)<0,"Projection must account for Vulkan viewport Y");
        }
        for (size_t i=0;i<mesh.vertices.size();i+=3) {
            const float low=std::min({mesh.vertices[i].uv.x,mesh.vertices[i+1].uv.x,mesh.vertices[i+2].uv.x});
            const float high=std::max({mesh.vertices[i].uv.x,mesh.vertices[i+1].uv.x,mesh.vertices[i+2].uv.x});
            require(high-low<=0.5001f,"Triangle UVs must not cross the spherical seam");
        }
        const auto ortho=math::orthographic(5,1,0.1f,30);
        const auto nearPoint=math::transform(ortho,{0,0,-0.1f,1});
        const auto farPoint=math::transform(ortho,{0,0,-30,1});
        require(near(nearPoint[2],0) && near(farPoint[2],1),"Shadow projection must use Vulkan depth");
        const auto view=math::lookAt({0,0,5},{0,0,0},{0,1,0});
        const auto origin=math::transform(view,{0,0,0,1});
        require(near(origin[2],-5),"View must place target in front of the camera");
        std::cout<<"PASS: regular icosahedron, face winding, camera, Vulkan perspective projection\n";
        return 0;
    } catch (const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
