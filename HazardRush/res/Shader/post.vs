#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 2) in vec2 aTex;
out vec2 uv;
void main() { uv = aTex; gl_Position = vec4(aPos.xy * 2.0 - 1.0, 0.0, 1.0); }
