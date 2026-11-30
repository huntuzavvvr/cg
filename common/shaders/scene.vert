#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
#if CG_LAB_LEVEL >= 3
layout(location=2) in vec2 uv;
#endif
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
layout(location=0) out vec3 worldPosition;
layout(location=1) out vec3 worldNormal;
#if CG_LAB_LEVEL >= 3
layout(location=2) out vec2 textureUV;
#endif
void main() {
    vec4 world=scene.model*vec4(position,1.0);
    worldPosition=world.xyz;
    worldNormal=transpose(inverse(mat3(scene.model)))*normal;
    gl_Position=scene.viewProjection*world;
#if CG_LAB_LEVEL >= 3
    textureUV=uv;
#endif
}
