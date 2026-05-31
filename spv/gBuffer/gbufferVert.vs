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
    fragNormal = normalize(inNormal);
    fragTexCoord = fract(inTexCoord);   // 自动映射回[0,1]，同时修复所有纹理
}