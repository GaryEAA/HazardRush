#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec3 aNormal;

out vec3 ourColor;
out vec2 TexCoords;
out vec3 Normal;
out vec3 FragPos;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
uniform int modo;
uniform vec2 tileo;

void main()
{
	vec4 mundo = model * vec4(aPos, 1.0);
	vec3 N = normalize(mat3(transpose(inverse(model))) * aNormal);
	vec2 uv = aTexCoords;

	if (modo == 0 && tileo.x > 0.0)
	{
		vec3 s = vec3(length(model[0].xyz), length(model[1].xyz), length(model[2].xyz));
		vec3 l = aPos * s;
		vec2 plano;
		if (abs(aNormal.x) > 0.5) plano = vec2(l.z, l.y);
		else if (abs(aNormal.z) > 0.5) plano = vec2(l.x, l.y);
		else plano = vec2(l.x, l.z);
		uv = plano / tileo;
	}
	if (modo == 7) N = aNormal;   // billboards: la normal lleva datos (alfa, tipo, semilla)

	TexCoords = uv;
	ourColor = aColor;
	Normal = N;
	FragPos = mundo.xyz;
	gl_Position = projection * view * mundo;
}
