#version 330 core

in vec3 ourColor;
in vec2 TexCoords;
in vec3 Normal;
in vec3 FragPos;

out vec4 FragColor;

uniform sampler2D tex0;

uniform int modo;
uniform vec3 colorBase;
uniform float alfa;
uniform float emision;
uniform float especular;
uniform float brillo;
uniform vec2 tileo;

uniform vec3 luzDir;
uniform float luzDirFuerza;
uniform float ambiente;
uniform vec3 camaraPos;
uniform vec3 colorNiebla;
uniform float nieblaK;
uniform float tiempo;

uniform int nLuces;
uniform vec3 luzPos[12];
uniform vec3 luzCol[12];
uniform float luzAtt[12];

uniform int linternaOn;
uniform vec3 linternaPos;
uniform vec3 linternaDir;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float ruido(vec2 p)
{
	vec2 i = floor(p), f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

vec3 iluminar(vec3 albedo, vec3 N, float espec, float potencia)
{
	vec3 V = normalize(camaraPos - FragPos);
	vec3 L = normalize(luzDir);
	float difusa = max(dot(N, L), 0.0);
	vec3 luz = vec3(ambiente) + vec3(0.9, 0.95, 1.0) * luzDirFuerza * difusa;
	vec3 spec = vec3(0.0);

	for (int i = 0; i < nLuces; i++)
	{
		vec3 Lv = luzPos[i] - FragPos;
		float d = length(Lv);
		vec3 Lp = Lv / max(d, 0.001);
		float att = 1.0 / (1.0 + luzAtt[i] * d * d);
		float dif = max(dot(N, Lp), 0.0);
		luz += luzCol[i] * dif * att;
		spec += luzCol[i] * pow(max(dot(N, normalize(Lp + V)), 0.0), potencia) * att;
	}
	if (linternaOn == 1)
	{
		vec3 Lv = linternaPos - FragPos;
		float d = length(Lv);
		vec3 Lp = Lv / max(d, 0.001);
		float cosang = dot(-Lp, normalize(linternaDir));
		float cono = smoothstep(0.90, 0.975, cosang);
		float centro = pow(max(cosang, 0.0), 40.0);
		float att = 1.0 / (1.0 + 0.03 * d + 0.006 * d * d);
		float alcance = 1.0 - smoothstep(14.0, 20.0, d);
		float dif = max(dot(N, Lp), 0.0);
		vec3 lc = vec3(1.0, 0.95, 0.82) * 1.6 * cono * (0.6 + 0.6 * centro) * att * alcance;
		luz += lc * dif;
		spec += lc * pow(max(dot(N, normalize(Lp + V)), 0.0), potencia);
	}
	return albedo * luz + spec * espec;
}

vec3 aplicarNiebla(vec3 color)
{
	float d = length(camaraPos - FragPos);
	float f = 1.0 - exp(-d * nieblaK);
	return mix(color, colorNiebla, clamp(f, 0.0, 0.97));
}

void main()
{
	vec3 N = normalize(Normal);

	if (modo == 3) { FragColor = vec4(colorBase, 1.0); return; }
	if (modo == 4) { FragColor = vec4(colorBase, alfa); return; }

	if (modo == 6)   // emisivo (puede ser > 1 para el bloom)
	{
		vec4 t = texture(tex0, TexCoords);
		FragColor = vec4(aplicarNiebla(t.rgb * colorBase * emision), t.a * alfa);
		return;
	}
	if (modo == 5)   // capa de humo translucida
	{
		vec2 uv = TexCoords * 0.35 + vec2(tiempo * 0.012, tiempo * 0.008);
		float n = texture(tex0, uv).a * 0.6 + texture(tex0, uv * 2.3 - tiempo * 0.01).a * 0.4;
		vec3 base = colorBase * (0.6 + 0.8 * n);
		vec3 lit = base * (0.25 + 0.0) ;
		for (int i = 0; i < nLuces; i++)
		{
			float d = length(luzPos[i] - FragPos);
			lit += base * luzCol[i] / (1.0 + luzAtt[i] * d * d) * 0.55;
		}
		FragColor = vec4(aplicarNiebla(lit), clamp(alfa * ourColor.r * (0.55 + 0.7 * n), 0.0, 0.93));
		return;
	}
	if (modo == 7)   // billboards: llama / chispa / humo
	{
		vec2 p = TexCoords;                 // 0..1
		float tipo = Normal.y, semilla = Normal.z, a = Normal.x;
		if (tipo < 0.5)                      // LLAMA
		{

			float x = (p.x - 0.5) * 2.0;
			float forma = step(abs(x), 1.0 - p.y);
			FragColor = vec4(vec3(1.0, 0.45, 0.1) * 2.0, forma * a);
		}
		else if (tipo < 1.5)                 // CHISPA / BRASA
		{
			float d = length(p - 0.5) * 2.0;
			float g = smoothstep(1.0, 0.0, d);
			FragColor = vec4(ourColor * (1.0 + 3.0 * g * g), g * g * a);
		}
		else                                 // HUMO (puff oscuro)
		{
			float d = length(p - 0.5) * 2.0;
			float n = ruido(p * 4.0 + semilla);
			float g = smoothstep(1.0, 0.1, d + (n - 0.5) * 0.4);
			vec3 col = ourColor;
			FragColor = vec4(aplicarNiebla(col), g * a);
		}
		return;
	}

	vec4 texel = texture(tex0, TexCoords);
	vec3 albedo = texel.rgb * colorBase;
	vec3 color = iluminar(albedo, N, especular, brillo);
	color += albedo * emision * 1.5;
	FragColor = vec4(aplicarNiebla(color), texel.a * alfa);
}
