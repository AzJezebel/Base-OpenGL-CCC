#version 410 core

in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2D source;
uniform int stage; // 0: keep the bright parts, 1: horizontal blur, 2: vertical blur
uniform float threshold;
uniform float spread;      // distance between the pixels of the blur

void main()
{
	vec2 texel = 1.0 / vec2(textureSize(source, 0));

	if (stage == 0)
	{
		// Average of 4x4 pixels, so small bright details do not flicker
		vec3 color = texture(source, TexCoord + texel * vec2(-1.0, -1.0)).rgb
			+ texture(source, TexCoord + texel * vec2(1.0, -1.0)).rgb
			+ texture(source, TexCoord + texel * vec2(-1.0, 1.0)).rgb
			+ texture(source, TexCoord + texel * vec2(1.0, 1.0)).rgb;
		color *= 0.25;

		float brightness = max(color.r, max(color.g, color.b));
		float kept = max(brightness - threshold, 0.0) / max(brightness, 1e-4);
		FragColor = vec4(color * kept, 1.0);
		return;
	}

	// Gaussian blur, 9 pixels
	const float weights[5] = float[](0.227, 0.1946, 0.1216, 0.0541, 0.0162);
	vec2 direction = (stage == 1 ? vec2(texel.x, 0.0) : vec2(0.0, texel.y)) * spread;

	vec3 result = texture(source, TexCoord).rgb * weights[0];
	for (int i = 1; i < 5; ++i)
	{
		result += texture(source, TexCoord + direction * float(i)).rgb * weights[i];
		result += texture(source, TexCoord - direction * float(i)).rgb * weights[i];
	}
	FragColor = vec4(result, 1.0);
}
