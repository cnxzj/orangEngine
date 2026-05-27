#version 450

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

layout(binding = 0) uniform sampler2D directLightSampler;
layout(binding = 1) uniform sampler2D indirectLightSampler;

void main() {
    vec3 directLight = texture(directLightSampler, inUV).rgb;
    vec3 indirectLight = texture(indirectLightSampler, inUV).rgb;
    outColor = vec4(directLight + indirectLight, 1.0);
}