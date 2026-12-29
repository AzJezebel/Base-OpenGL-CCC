#version 410 core
#extension GL_ARB_derivative_control : enable // in the cards of Windows, not on macOS

#ifdef GL_ARB_derivative_control
#define BLOCK_DX dFdxCoarse
#define BLOCK_DY dFdyCoarse
#else
#define BLOCK_DX dFdx
#define BLOCK_DY dFdy
#endif

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
noperspective in vec2 WarpedTexCoord;
in vec3 VertexLight;
in vec3 VertexLamps;

out vec4 FragColor;

// Material, Light and Retro must be the same as in VertexShader.glsl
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

uniform Material material;
uniform Light light;
uniform Retro retro;
uniform vec3 viewPos;
uniform vec3 objectColor;
uniform bool showGrid;
uniform bool hasOwnTexture;    // a texture chosen for this object, instead of the one of its model
uniform vec3 ownTextureColor;
uniform float tiling;          // meters, 0: uses the texture coordinates of the model
uniform vec3 tilingOrigin;     // corner of the object, where the first tile starts
uniform vec2 texCoordScale;    // smaller than 1: only the middle of the texture
uniform bool fullBright;
uniform bool isLamp;           // a flame: brighter than white, for the bloom

// Lamps of the level, see Lamp.h
const int MAX_LAMPS = 48;
uniform int lampCount;
uniform vec4 lampPosition[MAX_LAMPS];  // w: range
uniform vec4 lampDirection[MAX_LAMPS]; // w: cosine of the edge of the cone
uniform vec4 lampColor[MAX_LAMPS];

// Texture coordinates from the position in the world: the pattern has the same size on every
// surface. It starts at the edge of the object: if its size is a whole number of tiles, the next
// object continues the pattern. Upright, and not mirrored.
vec2 GetTiledTexCoord(vec3 normal)
{
	vec3 facing = abs(normal);
	vec3 position = FragPos - tilingOrigin;
	vec2 coord;
	if (facing.y > max(facing.x, facing.z))
		coord = vec2(position.x, -position.z);
	else if (facing.x > facing.z)
		coord = vec2(-position.z * sign(normal.x), position.y);
	else
		coord = vec2(position.x * sign(normal.z), position.y);
	return coord / tiling;
}

// 1 on the lines (every meter in the world), 0 elsewhere
float Grid(vec3 normal)
{
	// Projects on the axis the surface faces the most
	vec3 facing = abs(normal);
	vec2 coord = facing.y > max(facing.x, facing.z) ? FragPos.xz : (facing.x > facing.z ? FragPos.zy : FragPos.xy);

	vec2 width = fwidth(coord);
	vec2 distanceToLine = abs(fract(coord - 0.5) - 0.5) / max(width, vec2(1e-6));
	float line = 1.0 - min(min(distanceToLine.x, distanceToLine.y) / 1.5, 1.0);

	// Fades out far away, where the lines are thinner than a pixel
	return line * (1.0 - smoothstep(0.15, 0.5, max(width.x, width.y)));
}

// Blinn-Phong. x: diffuse, y: specular. Same function in VertexShader.glsl.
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

// Light of all the lamps. Same function in VertexShader.glsl.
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

// One texel with few colors
vec4 FetchPalette(vec2 texel, vec2 size, float level)
{
	// Exactly in the center of a texel, so the filter of the texture changes nothing
	vec4 color = textureLod(material.diffuseMap, (texel + 0.5) / size, level);
	float steps = retro.textureColors - 1.0;
	return vec4(floor(color.rgb * steps + 0.5) / steps, color.a);
}

// Reads a small version of the texture (one of its mipmaps). The colors are reduced
// before the bilinear filter, as the PS2 did with its palettes.
vec4 SampleLowTexture(vec2 uv)
{
	vec2 fullSize = vec2(textureSize(material.diffuseMap, 0));
	float smallest = log2(max(max(fullSize.x, fullSize.y) / retro.textureSize, 1.0));

	// Texels covered by one pixel, the same value for each block of 2x2 pixels
	vec2 texelsX = BLOCK_DX(uv) * fullSize;
	vec2 texelsY = BLOCK_DY(uv) * fullSize;
	float covered = max(dot(texelsX, texelsX), dot(texelsY, texelsY));
	float wanted = 0.5 * log2(max(covered, 1e-6)) + retro.mipBias;

	float lastLevel = floor(log2(max(fullSize.x, fullSize.y)) + 0.001); // textureQueryLevels does not exist in 4.1
	float level = round(clamp(max(wanted, smallest), 0.0, lastLevel));

	vec2 size = max(floor(fullSize / exp2(level)), vec2(1.0));
	vec2 position = fract(uv) * size - 0.5;
	vec2 corner = floor(position);
	vec2 blend = position - corner;

	vec4 bottom = mix(FetchPalette(corner, size, level), FetchPalette(corner + vec2(1.0, 0.0), size, level), blend.x);
	vec4 top = mix(FetchPalette(corner + vec2(0.0, 1.0), size, level), FetchPalette(corner + vec2(1.0, 1.0), size, level), blend.x);
	return mix(bottom, top, blend.y);
}

// Square pixels when the texture is seen up close. Between two of them the change takes one pixel of the
// screen, so they do not shimmer. Far away it is a normal texture.
vec4 SamplePixels(vec2 uv)
{
	vec2 size = vec2(textureSize(material.diffuseMap, 0));
	vec2 position = uv * size;
	vec2 width = max(fwidth(position), vec2(1e-5));
	vec2 seam = floor(position + 0.5);
	vec2 sharp = seam + clamp((position - seam) / width, -0.5, 0.5);
	return textureGrad(material.diffuseMap, sharp / size, dFdx(uv), dFdy(uv));
}

void main()
{
	vec3 normal = normalize(Normal);
	vec3 baseColor = material.diffuseColor * objectColor;
	if (material.hasDiffuseMap)
	{
		vec2 uv = tiling > 0.0 && !material.keepsTexture ? GetTiledTexCoord(normal) : (mix(TexCoord, WarpedTexCoord, retro.textureWarp) - 0.5) * (material.keepsTexture ? vec2(1.0) : texCoordScale) + 0.5;
		vec4 texel = retro.textureLoss ? SampleLowTexture(uv) : (retro.pixelTextures ? SamplePixels(uv) : texture(material.diffuseMap, uv));

		// The color of the object is visible through the transparent parts of its own texture
		if (hasOwnTexture && !material.keepsTexture)
			baseColor = mix(objectColor, texel.rgb * ownTextureColor * material.diffuseColor, texel.a);
		else
			baseColor *= texel.rgb;
	}
	if (showGrid)
		baseColor *= 1.0 - 0.45 * Grid(normal);

	vec2 lighting = retro.vertexLighting ? VertexLight.xy : ComputeLight(normal, FragPos);
	vec3 lamps = retro.vertexLighting ? VertexLamps : ComputeLamps(normal, FragPos);
	vec3 result = (light.ambient + light.diffuse * lighting.x) * baseColor + light.specular * lighting.y;
	result = min(result * light.color + lamps * baseColor, 1.0); // only the flames can be brighter than white
	if (fullBright)
		result = isLamp ? baseColor * retro.lampGlow : baseColor;

	float fog = clamp((distance(viewPos, FragPos) - retro.fogStart) / (retro.fogEnd - retro.fogStart), 0.0, 1.0);
	result = mix(result, retro.fogColor, fog * retro.fogIntensity);

	FragColor = vec4(result, 1.0);
}
