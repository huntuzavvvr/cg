#version 450

layout(location=0) in vec3 normal;
layout(location=0) out vec4 outColor;

void main() {
    const vec3 lightDirection=normalize(vec3(0.4,0.8,0.7));
    float illumination=0.3+0.7*max(dot(normalize(normal),lightDirection),0.0);
    const vec3 color=vec3(0.18,0.62,0.86);
    outColor=vec4(color*illumination,1.0);
}
