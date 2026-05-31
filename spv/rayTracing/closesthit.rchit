#version 460
#extension GL_EXT_ray_tracing : require

struct Payload {
    vec3 albedo;   // 当前像素的反照率（来自 RayGen）
    vec3 color;    // 返回的颜色
};

layout(location = 0) rayPayloadInEXT Payload payload;

void main() {
    // 命中点直接使用当前像素的反照率作为间接光照颜色
    payload.color = payload.albedo;
}