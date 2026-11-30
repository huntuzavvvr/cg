#version 450
layout(location=0) in vec3 position;
layout(set=0,binding=0) uniform Scene {
    mat4 viewProjection;
    mat4 model;
    mat4 lightViewProjection;
    vec4 cameraPosition;
    vec4 lightDirection;
    vec4 lightColor;
    vec4 ambient;
    vec4 albedo;
    vec4 specular;
} scene;
void main() {
    gl_Position=scene.lightViewProjection*scene.model*vec4(position,1.0);
}
