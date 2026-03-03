#version 330 core
layout(location = 0) out vec4 fragColor;

in vec2 screenTexCoord;

struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;
    float kc;
    float kl;
    float kq;
};

uniform PointLight light;

uniform sampler2D gPosition;
uniform sampler2D gNormal;
uniform sampler2D gAlbedo;
uniform sampler2D ssaoResult;

void main() {
    vec3 position = texture(gPosition, screenTexCoord).xyz;
    vec3 normal = texture(gNormal, screenTexCoord).xyz;
    vec3 albedo = texture(gAlbedo, screenTexCoord).rgb;
    float occlusion = texture(ssaoResult, screenTexCoord).x;

    // TODO: perform lambert shading
    //fragColor = vec4(normal, 1.0f);
    float normalLength = length(normal);

    normal = normalize(normal);
    
    //环境光
    vec3 ambient = vec3(0.3) * albedo * occlusion;
    
    //漫反射
    vec3 lightDir = normalize(light.position - position);
    float diff = max(dot(normal, lightDir), 0.0);
    
    //衰减
    float dist = length(light.position - position);
    float attenuation = 1.0 / (light.kc + light.kl * dist + light.kq * dist * dist);
    
    vec3 diffuse = light.color * light.intensity * diff * albedo * attenuation;
    
    vec3 result = ambient + diffuse;
    fragColor = vec4(result, 1.0);
    //fragColor = vec4(normal, 1.0f);
}