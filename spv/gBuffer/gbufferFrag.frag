#version 450

layout(location = 0) in vec3 fragWorldPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragTexCoord;

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outAlbedo;
layout(location = 3) out vec4 outMaterial;
layout(location = 4) out vec4 outEmissive;   // 自发光输出

// 纹理采样器
layout(binding = 1) uniform sampler2D albedoTex;
layout(binding = 3) uniform sampler2D metalRoughTex;
layout(binding = 4) uniform sampler2D aoTex;
layout(binding = 5) uniform sampler2D emissiveTex;

void main() {
    // 1. 世界空间位置
    outPosition = vec4(fragWorldPos, 1.0);

    // 2. 反照率
    outAlbedo = texture(albedoTex, fragTexCoord);

    // 3. 材质纹理（金属/粗糙度/AO）
    vec3 metalRough = texture(metalRoughTex, fragTexCoord).rgb;
    float roughness = metalRough.g;  // G 通道 = 粗糙度
    float metallic = metalRough.b;   // B 通道 = 金属度
    float ao = texture(aoTex, fragTexCoord).r;

    // 4. 自发光纹理采样
    vec2 adjustedUV = fragTexCoord;
    adjustedUV.y = 1.0 - adjustedUV.y;  // 翻转Y轴
    vec3 emissive = texture(emissiveTex, adjustedUV).rgb;
    outEmissive = vec4(emissive * 3.0, 1.0);

    // 5. 法线：直接使用顶点法线
    vec3 worldNormal = normalize(fragNormal);
    outNormal = vec4(worldNormal * 0.5 + 0.5, 1.0);

    // 6. 材质属性输出
    outMaterial = vec4(roughness, metallic, ao, 1.0);
}