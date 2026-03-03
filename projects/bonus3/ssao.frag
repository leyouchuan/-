#version 330 core
layout(location = 0) out float ssaoResult;

const int nSamples = 64;
const float radius = 0.5f;

uniform int screenWidth;
uniform int screenHeight;
uniform sampler2D gPosition;
uniform sampler2D gNormal;
uniform sampler2D noiseMap;
uniform vec3 sampleVecs[64];
uniform mat4 projection;

in vec2 screenTexCoord;


void main()
{
    vec3 fragPos = texture(gPosition, screenTexCoord).rgb;
    vec3 normal = normalize(texture(gNormal, screenTexCoord).rgb);
    if (length(normal) < 0.001 || length(fragPos) < 0.001) {
        ssaoResult = 1.0;
        return;
    }

    vec2 noiseScale = vec2(float(screenWidth) / 4.0, float(screenHeight) / 4.0);
    vec3 randomVec = normalize(texture(noiseMap, screenTexCoord * noiseScale).xyz);

    vec3 tangent = normalize(randomVec - normal * dot(randomVec, normal));
    vec3 bitangent = cross(normal, tangent);
    mat3 TBN = mat3(tangent, bitangent, normal);

    float occlusion = 0.0;
    for (int i = 0; i < nSamples; ++i) {
        vec3 samplePos = TBN * sampleVecs[i];
        samplePos = fragPos + samplePos * radius;

        //投影
        vec4 offset = projection * vec4(samplePos, 1.0);
        offset.xyz /= offset.w;
        vec2 sampleTexCoord = offset.xy * 0.5 + 0.5;

        if (sampleTexCoord.x < 0.0 || sampleTexCoord.x > 1.0 || sampleTexCoord.y < 0.0 || sampleTexCoord.y > 1.0) {
            continue;
        }

        float sampleDepth = texture(gPosition, sampleTexCoord).z;
        float rangeCheck = smoothstep(0.0, 1.0, radius / abs(fragPos.z - sampleDepth));

        // 如果有遮挡，则增加occlusion
        if (sampleDepth >= samplePos.z +0.025) {
            occlusion += 1.0 * rangeCheck;
        } else {
        }
    }
    occlusion = 1.0 - (occlusion / float(nSamples));
    ssaoResult = clamp(occlusion, 0.0, 1.0);
    //ssaoResult=1.0f;
}