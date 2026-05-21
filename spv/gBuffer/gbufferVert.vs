#version 450
#pragma shader_stage(vertex)

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inTexCoord;

layout(binding = 0) uniform CameraUBO {
    mat4 view;
    mat4 proj;
} camera;

layout(location = 0) out vec3 fragWorldPos;
layout(location = 1) out vec3 fragNormal;
layout(location = 2) out vec2 fragTexCoord;

void main() {
    vec4 worldPos = vec4(inPosition, 1.0);
    gl_Position = camera.proj * camera.view * worldPos;
    fragWorldPos = worldPos.xyz;
    fragNormal = inNormal;   // 假设模型矩阵为单位，实际应乘以世界矩阵的逆转置
    fragTexCoord = inTexCoord;
}