#version 460
#extension GL_EXT_ray_tracing : require

struct Payload {
    vec3 albedo;
    vec3 color;
};

layout(location = 0) rayPayloadInEXT Payload payload;

void main() {
    // 未命中时，返回当前像素反照率的 30%，模拟微弱的环境反射
    payload.color = payload.albedo * 0.3;
}