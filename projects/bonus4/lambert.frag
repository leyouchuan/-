#version 330 core

in vec3 fPosition;
in vec3 fNormal;

out vec4 color;

struct Material {
    vec3 ka;
    vec3 kd;
};

struct AmbientLight {
    vec3 color;
    float intensity;
};

struct DirectionalLight {
    vec3 direction;
    float intensity;
    vec3 color;
};

struct PointLight {
    vec3 position;
    float intensity;
    vec3 color;
    float kc;
    float kl;
    float kq;
};

uniform mat4 view;
uniform vec3 viewPosition;

uniform Material material;

uniform AmbientLight ambientLight;
uniform DirectionalLight directionalLight;
uniform PointLight pointLight;

uniform mat4 directionalLightSpaceMatrix;
uniform int directionalFilterRadius;
uniform sampler2D depthTexture;

uniform float pointLightZfar;
uniform bool enableOmnidirectionalPCF;
uniform samplerCube depthCubeTexture;

uniform mat4 directionalLightSpaceMatrices[16];
uniform float cascadeZfars[16];
uniform float cascadeBiasModifiers[16];
uniform int cascadeCount;
uniform sampler2DArray depthTextureArray;

vec3 calcAmbientLight() {
    return ambientLight.color * ambientLight.intensity * material.ka;
}

vec3 calcDirectionalLight(vec3 normal) {
    vec3 lightDir = normalize(-directionalLight.direction);
    vec3 diffuse = directionalLight.color * max(dot(lightDir, normal), 0.0) * material.kd;
    return directionalLight.intensity * diffuse ;
}

vec3 calcPointLight(vec3 normal) {
    vec3 lightDir = normalize(pointLight.position - fPosition);
    vec3 diffuse = pointLight.color * max(dot(lightDir, normal), 0.0) * material.kd;
    float distance = length(pointLight.position - fPosition);
    float attenuation = 1.0 / (pointLight.kc + pointLight.kl * distance + pointLight.kq * distance * distance);
    return pointLight.intensity * attenuation * diffuse;
}


float sampleShadow2D_PCF(sampler2D shadowMap, vec3 projCoords, int filterRadius, float bias) {
    // projCoords: xy texture coords in [0,1], z = depth in [0,1]
    if (projCoords.x < 0.0 || projCoords.x > 1.0 || projCoords.y < 0.0 || projCoords.y > 1.0)
        return 1.0;
    if (projCoords.z > 1.0)
        return 1.0;

    ivec2 ts = textureSize(shadowMap, 0);
    float texelX = 1.0 / float(ts.x);
    float texelY = 1.0 / float(ts.y);

    float vis = 0.0;
    int samples = 0;
    for (int y = -filterRadius; y <= filterRadius; ++y) {
        for (int x = -filterRadius; x <= filterRadius; ++x) {
            vec2 ofs = vec2(float(x) * texelX, float(y) * texelY);
            float d = texture(shadowMap, projCoords.xy + ofs).r;
            if (projCoords.z - bias <= d) vis += 1.0;
            samples++;
        }
    }
    return vis / float(samples);
}

float sampleShadow2DArray_PCF(sampler2DArray shadowMapArray, vec3 projCoords, int layer, int filterRadius, float bias) {
    if (projCoords.x < 0.0 || projCoords.x > 1.0 || projCoords.y < 0.0 || projCoords.y > 1.0)
        return 1.0;
    if (projCoords.z > 1.0)
        return 1.0;

    ivec2 ts = textureSize(shadowMapArray, 0).xy;
    float texelX = 1.0 / float(ts.x);
    float texelY = 1.0 / float(ts.y);

    float vis = 0.0;
    int samples = 0;
    for (int y = -filterRadius; y <= filterRadius; ++y) {
        for (int x = -filterRadius; x <= filterRadius; ++x) {
            vec2 ofs = vec2(float(x) * texelX, float(y) * texelY);
            float d = texture(shadowMapArray, vec3(projCoords.xy + ofs, float(layer))).r;
            if (projCoords.z - bias <= d) vis += 1.0;
            samples++;
        }
    }
    return vis / float(samples);
}

/* 新增：从世界空间位置选择级联层（基于 view-space depth） */
int selectCascadeLayer(vec4 worldPos) {
    // 假设 cascadeZfars 以从近到远的正值（以 view-space 绝对深度或距离作为分割）
    vec4 vpos = view * worldPos; // view-space
    float depth = abs(vpos.z); // 取绝对深度
    int layer = 0;
    for (int i = 0; i < cascadeCount; ++i) {
        if (depth <= cascadeZfars[i]) {
            layer = i;
            break;
        }
        if (i == cascadeCount - 1) layer = i;
    }
    return layer;
}

/* 新增：方向光级联阴影计算（返回 visibility: 1=lit, 0=shadow） */
float calcDirectionalShadow_Cascades(vec4 worldPos, vec3 normal) {
    if (cascadeCount <= 0) {
        // 没有级联则返回 1（不投影）
        return 1.0;
    }
    int layer = selectCascadeLayer(worldPos);

    mat4 lightSpace = directionalLightSpaceMatrices[layer];
    vec4 ls = lightSpace * worldPos;
    vec3 proj = ls.xyz / ls.w;
    proj = proj * 0.5 + 0.5;

    // bias: 与法线朝向相关，并可被每层的修饰因子调整
    float nDotL = max(dot(normal, normalize(-directionalLight.direction)), 0.0);
    float bias = max(0.005 * (1.0 - nDotL), 0.001) * cascadeBiasModifiers[layer];

    int filterRadius = directionalFilterRadius;
    return sampleShadow2DArray_PCF(depthTextureArray, proj, layer, filterRadius, bias);
}

/* 新增：单张方向光阴影贴图（回退用） */
float calcDirectionalShadow_Single(vec4 worldPos, vec3 normal) {
    vec4 ls = directionalLightSpaceMatrix * worldPos;
    vec3 proj = ls.xyz / ls.w;
    proj = proj * 0.5 + 0.5;

    float nDotL = max(dot(normal, normalize(-directionalLight.direction)), 0.0);
    float bias = max(0.005 * (1.0 - nDotL), 0.001);

    return sampleShadow2D_PCF(depthTexture, proj, directionalFilterRadius, bias);
}

/* 新增：点光全向阴影（从 depth cube 读取），支持简单 PCF */
float calcPointShadow_Cubemap(vec3 fragPos) {
    vec3 LtoF = fragPos - pointLight.position;
    float curDist = length(LtoF);
    vec3 dir = normalize(LtoF);

    // depthCubeTexture 存储的是线性距离 / pointLightZfar（0..1），因此乘以 zfar 得到真实距离
    float closest = texture(depthCubeTexture, dir).r * pointLightZfar;
    float bias = 0.05; // 可调整

    if (!enableOmnidirectionalPCF) {
        return (curDist - bias <= closest) ? 1.0 : 0.0;
    }

    // PCF: 使用若干偏移方向在 cubemap 上采样以软化
    float visibility = 0.0;
    int samples = 6;
    float sampleRadius = 0.1 * (1.0 + curDist / pointLightZfar);

    vec3 offsets[6];
    offsets[0] = dir + vec3( sampleRadius,  sampleRadius,  sampleRadius);
    offsets[1] = dir + vec3( sampleRadius, -sampleRadius,  sampleRadius);
    offsets[2] = dir + vec3(-sampleRadius,  sampleRadius,  sampleRadius);
    offsets[3] = dir + vec3(-sampleRadius, -sampleRadius,  sampleRadius);
    offsets[4] = dir + vec3( 0.0,           sampleRadius, -sampleRadius);
    offsets[5] = dir + vec3( sampleRadius,  0.0,         -sampleRadius);

    for (int i = 0; i < samples; ++i) {
        float s = texture(depthCubeTexture, normalize(offsets[i])).r * pointLightZfar;
        if (curDist - bias <= s) visibility += 1.0;
    }
    return visibility / float(samples);
}


// TODO: modify the following code to support shadow masking
// + shadow mapping for the directional light
// + omnidirectional shadow mapping for the point light
// + cascade shadow mapping for the directional light
void main() {
    vec3 normal = normalize(fNormal);
    //环境光
    vec3 ambient = calcAmbientLight();
    //漫反射
    vec3 directionalDiffuse = calcDirectionalLight(normal);
    vec3 pointDiffuse = calcPointLight(normal);
    vec3 diffuse = calcDirectionalLight(normal) + calcPointLight(normal);

    //计算阴影1：
    float dirShadow = 1.0;
    if (cascadeCount > 0) {
        dirShadow = calcDirectionalShadow_Cascades(vec4(fPosition, 1.0), normal);
    } else {
        dirShadow = calcDirectionalShadow_Single(vec4(fPosition, 1.0), normal);
    }
    //计算阴影2：
    float pointShadow = calcPointShadow_Cubemap(fPosition);
    //应用
    vec3 finalDiffuse = directionalDiffuse * dirShadow + pointDiffuse * pointShadow;

    color = vec4(ambient + finalDiffuse, 1.0);
}