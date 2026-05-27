#version 460
#extension GL_EXT_ray_tracing : require

// 接收光线有效载荷
layout(location = 0) rayPayloadInEXT vec3 hitColor;

void main() {
    // 未命中时返回天空色
    hitColor = vec3(0.2, 0.4, 0.8);
}