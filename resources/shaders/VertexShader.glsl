#version 410 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;
noperspective out vec2 WarpedTexCoord; // interpolated without the depth, like the PS1
out vec3 VertexLight;                  // x: diffuse, y: specular
out vec3 VertexLamps;

// Material, Light and Retro must be the same as in FragmentShader.glsl
struct Material
{
	vec3 diffuseColor;
	float shininess;
	bool hasDiffuseMap;
	bool keepsTexture; // the texture of the model, even if the object has its own
	sampler2D diffuseMap;
};

struct Light
{
	vec3 direction;
	vec3 color;
	float ambient;
	float diffuse;
	float specular;
};

struct Retro
{
	bool textureLoss;
	float textureSize;
	float textureColors;
	float mipBias;
	bool pixelTextures;
	bool vertexLighting;
	float lampGlow;
	float fogIntensity;
	float fogStart;
	float fogEnd;
	vec3 fogColor;
	bool wobble;
	vec3 wobbleGrid;
	float textureWarp;
};

uniform mat4 model;
uniform float flameTime; // 0: normal object
uniform mat3 normalMatrix;
uniform mat4 viewProjection;
uniform vec3 viewPos;
uniform Material material;
uniform Light light;
uniform Retro retro;

// Lamps of the level, see Lamp.h
const int MAX_LAMPS = 48;
uniform int lampCount;
uniform vec4 lampPosition[MAX_LAMPS];  // w: range
uniform vec4 lampDirection[MAX_LAMPS]; // w: cosine of the edge of the cone
uniform vec4 lampColor[MAX_LAMPS];

// Blinn-Phong. x: diffuse, y: specular. Same function in FragmentShader.glsl.
vec2 ComputeLight(vec3 normal, vec3 position)
{
	vec3 viewDir = normalize(viewPos - position);

	// Models with inverted faces are still lit correctly
	if (dot(normal, viewDir) < 0.0)
		normal = -normal;

	// The small offset avoids normalizing a zero vector
	vec3 lightDir = normalize(-light.direction + vec3(0.0, 1e-5, 0.0));

	float diffuse = max(dot(normal, lightDir), 0.0);
	vec3 halfwayDir = normalize(lightDir + viewDir);
	float specular = diffuse > 0.0 ? pow(max(dot(normal, halfwayDir), 0.0), material.shininess) : 0.0;
	return vec2(diffuse, specular);
}

// Light of all the lamps. Same function in FragmentShader.glsl.
vec3 ComputeLamps(vec3 normal, vec3 position)
{
	if (dot(normal, viewPos - position) < 0.0)
		normal = -normal;

	vec3 total = vec3(0.0);
	for (int i = 0; i < lampCount; ++i)
	{
		vec3 toLamp = lampPosition[i].xyz - position;
		float relative = length(toLamp) / lampPosition[i].w;
		if (relative >= 1.0)
			continue;
		vec3 lampDir = normalize(toLamp + vec3(0.0, 1e-5, 0.0));

		// Strong next to the lamp, exactly 0 at the end of its range
		float window = 1.0 - relative * relative;
		float strength = window * window / (1.0 + 6.0 * relative * relative);

		// From the edge of the cone to its middle
		float edge = lampDirection[i].w;
		strength *= smoothstep(edge, mix(edge, 1.0, 0.6), dot(-lampDir, lampDirection[i].xyz));

		// Never completely dark behind an angle, because there is no bounced light
		total += lampColor[i].rgb * strength * (0.25 + 0.75 * max(dot(normal, lampDir), 0.0));
	}
	return total;
}

void main()
{
	// Flame: waves go up, and the points move more than the bottom
	vec3 position = aPos;
	if (flameTime > 0.0 && aPos.y > 0.0)
	{
		float bend = aPos.y * aPos.y * 0.38;
		position.x += bend * (sin(flameTime * 9.0 - aPos.y * 11.0) + 0.3 * sin(flameTime * 15.7 - aPos.y * 20.0));
		position.z += bend * (cos(flameTime * 7.3 - aPos.y * 9.5) + 0.3 * sin(flameTime * 17.1 - aPos.y * 18.0));
		position.y += aPos.y * 0.12 * sin(flameTime * 12.3 + aPos.x * 40.0 + aPos.z * 30.0);
	}

	vec4 worldPos = model * vec4(position, 1.0);

	FragPos = worldPos.xyz;
	Normal = normalMatrix * aNormal;
	TexCoord = aTexCoord;
	WarpedTexCoord = aTexCoord;

	VertexLight = retro.vertexLighting ? vec3(ComputeLight(normalize(Normal), FragPos), 0.0) : vec3(0.0);
	VertexLamps = retro.vertexLighting ? ComputeLamps(normalize(Normal), FragPos) : vec3(0.0);

	gl_Position = viewProjection * worldPos;

	// PS1 wobble: vertices can only be on whole pixels
	if (retro.wobble && gl_Position.w > 0.0)
	{
		vec2 screen = gl_Position.xy / gl_Position.w;
		gl_Position.xy = round(screen * retro.wobbleGrid.xy) / retro.wobbleGrid.xy * gl_Position.w;
	}
}
