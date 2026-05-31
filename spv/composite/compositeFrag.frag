#version 450
layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

// 合成输入
layout(binding = 0) uniform sampler2D directLightSampler;   // 直接光照
layout(binding = 1) uniform sampler2D indirectLightSampler;  // 间接光照
layout(binding = 2) uniform sampler2D emissiveSampler;       // 自发光

void main() {
    // 1. 采样所有光照分量
    vec3 direct = texture(directLightSampler, inUV).rgb;
    vec3 indirect = texture(indirectLightSampler, inUV).rgb;
    vec3 emissive = texture(emissiveSampler, inUV).rgb;

    // 2. 间接光照强度微调（可根据需要调整此系数，1.0为原始强度）
    float indirectIntensity = 0.3; // 降低间接光强度，增加立体感
    indirect *= indirectIntensity;

    // 3. 合成HDR颜色（直接相加，不做任何曝光处理）
    vec3 hdrColor = direct + indirect + emissive;

    outColor = vec4(hdrColor, 1.0);
}