#version 460
#extension GL_EXT_ray_tracing : require

// 接收光线有效载荷
layout(location = 0) rayPayloadInEXT vec3 hitColor;

// 命中属性：重心坐标和三角形索引
hitAttributeEXT vec2 barycentrics;

void main() {
    // 暂时返回固定颜色：红色
    hitColor = vec3(1.0, 0.0, 0.0);
}