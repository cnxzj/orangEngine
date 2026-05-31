#version 450
#pragma shader_stage(vertex)

layout(location = 0) in vec3 inPosition;

layout(push_constant) uniform PushConstants{
	mat4 mvp;
}pc;

void main(){
	gl_Position = pc.mvp * vec4(inPosition, 1.0);
   // gl_Position.z = 0.5;  // 强制写入深度 0.5
}
