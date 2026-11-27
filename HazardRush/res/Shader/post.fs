#version 330 core
in vec2 uv;
out vec4 FragColor;
uniform sampler2D escena;
uniform sampler2D brillo;
uniform int paso;          // 0 = extraer brillo, 1 = blur horizontal, 2 = blur vertical, 3 = componer
uniform vec2 texel;        // 1/tamano de la textura de entrada
uniform float bloomFuerza;
uniform float humo;        // 0..1 (lo que respira el jugador)
uniform float dano;        // 0..1
uniform float tiempo;
uniform float exposicion;

void main()
{
	if (paso == 0)
	{
		vec3 c = texture(escena, uv).rgb;
		float l = dot(c, vec3(0.2126, 0.7152, 0.0722));
		FragColor = vec4(c * smoothstep(0.9, 1.8, l), 1.0);
		return;
	}
	if (paso == 1 || paso == 2)
	{
		vec2 d = paso == 1 ? vec2(texel.x, 0.0) : vec2(0.0, texel.y);
		float w[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);
		vec3 r = texture(escena, uv).rgb * w[0];
		for (int i = 1; i < 5; i++)
		{
			r += texture(escena, uv + d * float(i) * 1.6).rgb * w[i];
			r += texture(escena, uv - d * float(i) * 1.6).rgb * w[i];
		}
		FragColor = vec4(r, 1.0);
		return;
	}
	vec3 c = texture(escena, uv).rgb;
	vec3 b = texture(brillo, uv).rgb;
	c += b * bloomFuerza;
	c *= exposicion;
	// humo: vela gris oscura y poco contraste
	c = mix(c, vec3(0.05, 0.045, 0.04) + c * 0.25, clamp(humo * 0.85, 0.0, 0.9));
	// tonemapping suave + gamma
	c = vec3(1.0) - exp(-c * 1.15);
	c = pow(c, vec3(1.0 / 2.2));
	// vineta
	vec2 q = uv - 0.5;
	float v = 1.0 - dot(q, q) * 1.1;
	c *= clamp(v, 0.0, 1.0);
	// dano: borde rojo pulsante
	float borde = smoothstep(0.15, 0.55, length(q));
	c = mix(c, vec3(0.65, 0.02, 0.02), dano * borde * (0.7 + 0.3 * sin(tiempo * 9.0)));
	FragColor = vec4(c, 1.0);
}
