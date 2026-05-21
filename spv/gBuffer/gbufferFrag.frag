#version 450
layout(location = 0) in vec3 fragWorldPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragTexCoord;

layout(location = 0) out vec4 outPosition;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outAlbedo;
layout(location = 3) out vec4 outMaterial;

void main() {
    outPosition = vec4(fragWorldPos, 1.0);
    outNormal   = vec4(normalize(fragNormal) * 0.5 + 0.5, 1.0);  // 映射到[0,1]
    outAlbedo   = vec4(0.8, 0.6, 0.4, 1.0);   // 临时固定颜色，未来从材质纹理采样
    outMaterial = vec4(0.5, 0.0, 0.0, 1.0);    // roughness=0.5, metallic=0, ao=0
}