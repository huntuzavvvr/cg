#version 450
layout(location=0) in vec3 worldPosition;
layout(location=1) in vec3 worldNormal;
#if CG_LAB_LEVEL >= 3
layout(location=2) in vec2 textureUV;
layout(set=0,binding=1) uniform sampler2D albedoTexture;
#endif
#if CG_LAB_LEVEL == 4
layout(set=0,binding=2) uniform sampler2DShadow shadowTexture;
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
layout(location=0) out vec4 outColor;
void main() {
    vec3 n=normalize(worldNormal);
    vec3 l=-normalize(scene.lightDirection.xyz);
    vec3 v=normalize(scene.cameraPosition.xyz-worldPosition);
    float diffuse=max(dot(n,l),0.0);
    float highlight=0.0;
    if (diffuse>0.0 && length(l+v)>0.0001)
        highlight=pow(max(dot(n,normalize(l+v)),0.0),scene.specular.w);
    vec3 albedo=scene.albedo.rgb;
#if CG_LAB_LEVEL >= 3
    albedo*=texture(albedoTexture,textureUV).rgb;
#endif
    float visibility=1.0;
#if CG_LAB_LEVEL == 4
    vec4 lightClip=scene.lightViewProjection*vec4(worldPosition,1.0);
    vec3 projected=lightClip.xyz/lightClip.w;
    vec2 coordinates=projected.xy*0.5+0.5;
    if (projected.z>0.0 && projected.z<1.0 && all(greaterThanEqual(coordinates,vec2(0))) && all(lessThanEqual(coordinates,vec2(1))))
        visibility=texture(shadowTexture,vec3(coordinates,projected.z));
#endif
    vec3 ambient=scene.ambient.rgb*scene.ambient.w*albedo;
    vec3 direct=scene.lightColor.rgb*scene.lightDirection.w*(albedo*diffuse+scene.specular.rgb*highlight);
    outColor=vec4(ambient+visibility*direct,1.0);
}
