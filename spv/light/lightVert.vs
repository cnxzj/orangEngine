#version 450
#pragma shader_stage(vertex)

vec2 positions[4] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 1.0, -1.0),
    vec2(-1.0,  1.0),
    vec2( 1.0,  1.0)
);

layout(location = 0) out vec2 outUV;

void main() {
    outUV = positions[gl_VertexIndex] * 0.5 + 0.5; // ½«[-1,1]Ó³Éäµ½[0,1]
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
}