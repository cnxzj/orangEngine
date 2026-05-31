#version 450
layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

// ---------- GBuffer 输入 ----------
layout(binding = 0) uniform sampler2D positionSampler;   // 世界空间位置
layout(binding = 1) uniform sampler2D normalSampler;     // 世界空间法线
layout(binding = 2) uniform sampler2D albedoSampler;     // 反照率
layout(binding = 3) uniform sampler2D materialSampler;   // r=粗糙度, g=金属度, b=AO

// ---------- 光源数据 ----------
layout(binding = 4) uniform LightUBO {
    vec4 direction;   // 指向光源的向量
    vec4 color;       // RGB颜色, A强度
    vec4 cameraPos;   // 相机世界位置
} light;

const float PI = 3.14159265359;

// ---------- Cook-Torrance BRDF 函数 ----------
float D_GGX(float NdotH, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float denom = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * denom * denom);
}

float G_SchlickGGX(float NdotV, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

float G_Smith(float NdotV, float NdotL, float roughness) {
    return G_SchlickGGX(NdotV, roughness) * G_SchlickGGX(NdotL, roughness);
}

vec3 F_Schlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main() {
    // 采样 GBuffer
    vec3 worldPos = texture(positionSampler, inUV).rgb;
    vec3 N = normalize(texture(normalSampler, inUV).rgb * 2.0 - 1.0);
    vec3 albedo = texture(albedoSampler, inUV).rgb;
    vec3 material = texture(materialSampler, inUV).rgb;
    float roughness = material.r;   // 粗糙度
    float metallic = material.g;                // 金属度
    float ao = material.b;                      // AO

    if (length(worldPos) < 0.001) {
        outColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    vec3 L = normalize(light.direction.xyz);
    vec3 V = normalize(light.cameraPos.xyz - worldPos);
    vec3 H = normalize(V + L);

    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);
    float NdotH = max(dot(N, H), 0.0);

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    float D = D_GGX(NdotH, roughness);
    float G = G_Smith(NdotV, NdotL, roughness);
    vec3 F = F_Schlick(max(dot(H, V), 0.0), F0);

    vec3 specular = (D * G * F) / (4.0 * max(NdotV, 0.001) * max(NdotL, 0.001));
    vec3 kD = (1.0 - F) * (1.0 - metallic);
    vec3 diffuse = kD * albedo / PI;

    vec3 Lo = (diffuse + specular) * light.color.rgb * NdotL * light.color.a;
    vec3 ambient = vec3(0.05) * albedo * ao;

    outColor = vec4(Lo + ambient, 1.0);
}