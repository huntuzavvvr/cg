#version 450

layout(location=0) in vec3 inPosition;
layout(location=1) in vec3 inNormal;

layout(set=0,binding=0) uniform ObjectData {
    mat4 mvp;
} object;

layout(location=0) out vec3 normal;

void main() {
    gl_Position=object.mvp*vec4(inPosition,1.0);
    normal=inNormal;
}
