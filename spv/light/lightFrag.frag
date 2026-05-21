#version 450

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

// ---------- GBuffer 输入 ----------
layout(binding = 0) uniform sampler2D positionSampler;   // 世界空间位置 (R16G16B16A16_SFLOAT)
layout(binding = 1) uniform sampler2D normalSampler;     // 世界空间法线 (R16G16B16A16_SFLOAT)
layout(binding = 2) uniform sampler2D albedoSampler;     // 反照率 (R8G8B8A8_SRGB)
layout(binding = 3) uniform sampler2D materialSampler;   // 材质: R=粗糙度, G=金属度, B=AO (R8G8B8A8_UNORM)

// ---------- 光源数据 ----------
layout(binding = 4) uniform LightUBO {
    vec4 direction;       // 方向光的方向 (world space, normalized)
    vec4 color;           // 颜色和强度
    vec4 cameraPos;       // 相机世界空间位置
} light;

const float PI = 3.14159265359;

// 法线分布函数 (Trowbridge-Reitz GGX)
float D_GGX(float NdotH, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float denom = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * denom * denom);
}

// 几何函数 (Schlick-GGX)
float G_SchlickGGX(float NdotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

float G_Smith(float NdotV, float NdotL, float roughness) {
    return G_SchlickGGX(NdotV, roughness) * G_SchlickGGX(NdotL, roughness);
}

// 菲涅尔方程 (Fresnel-Schlick)
vec3 F_Schlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main() {
    // 采样 GBuffer
    vec3 worldPos = texture(positionSampler, inUV).rgb;
    vec3 N = normalize(texture(normalSampler, inUV).rgb * 2.0 - 1.0); // 从[0,1]解压
    vec3 albedo = texture(albedoSampler, inUV).rgb;
    vec3 material = texture(materialSampler, inUV).rgb;
    float roughness = material.r;
    float metallic = material.g;
    // float ao = material.b; // 后续可乘到最终颜色上

    // 视线方向
    vec3 V = normalize(light.cameraPos.xyz - worldPos);

    // 光源方向
    vec3 L = normalize(-light.direction.xyz);
    vec3 H = normalize(V + L);

    // 计算辐射度
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);
    float NdotH = max(dot(N, H), 0.0);

    // 菲涅尔反射率 F0 (金属用反照率，电介质用0.04)
    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    // Cook-Torrance BRDF
    float D = D_GGX(NdotH, roughness);
    float G = G_Smith(NdotV, NdotL, roughness);
    vec3 F = F_Schlick(max(dot(H, V), 0.0), F0);

    vec3 numerator = D * G * F;
    float denominator = 4.0 * max(NdotV, 0.001) * max(NdotL, 0.001);
    vec3 specular = numerator / max(denominator, 0.001);

    // 漫反射部分 (金属没有漫反射)
    vec3 kD = (1.0 - F) * (1.0 - metallic);
    vec3 diffuse = kD * albedo / PI;

    // 最终的反射辐射率
    vec3 Lo = (diffuse + specular) * light.color.rgb * NdotL;

    // 暂时不加环境光，先看到直接光照效果
    outColor = vec4(Lo, 1.0);
}