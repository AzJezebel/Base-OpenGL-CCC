#version 410 core

in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2D scene;
uniform sampler2D bloom;
uniform float bloomIntensity;
uniform float colorLevels;    // per channel
uniform float ditherStrength;
uniform float saturation;     // 1: no change
uniform float contrast;       // 1: no change
uniform float vignette;       // 0: no change

// The 4x4 pattern commonly used by PS2 games, from -4 to 3
const float DITHER[16] = float[](
	-4.0, 0.0, -3.0, 1.0,
	2.0, -2.0, 3.0, -1.0,
	-3.0, 1.0, -4.0, 0.0,
	3.0, -1.0, 2.0, -2.0);

void main()
{
	vec3 color = texture(scene, TexCoord).rgb;
	color /= max(max(color.r, color.g), max(color.b, 1.0)); // a flame keeps its color
	if (bloomIntensity > 0.0)
		color += texture(bloom, TexCoord).rgb * bloomIntensity;

	color = mix(vec3(dot(color, vec3(0.299, 0.587, 0.114))), color, saturation);
	color = (color - 0.4) * contrast + 0.4;
	vec2 corner = TexCoord * 2.0 - 1.0;
	color *= 1.0 - vignette * smoothstep(0.35, 1.9, dot(corner, corner));

	// Rounds each channel up or down. Without dithering the limit is always 0.5: flat bands.
	// With it, the limit changes from pixel to pixel, and the eye mixes the dots.
	ivec2 cell = ivec2(gl_FragCoord.xy) & 3;
	float pattern = (DITHER[cell.y * 4 + cell.x] + 0.5) / 8.0;
	float steps = colorLevels - 1.0;
	color = floor(clamp(color, 0.0, 1.0) * steps + 0.5 + pattern * ditherStrength) / steps;

	FragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
