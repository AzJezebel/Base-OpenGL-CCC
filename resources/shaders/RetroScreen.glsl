#version 410 core

in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2D image;
uniform vec3 screenSize;   // z is not used
uniform int field;         // 0 or 1, changes 60 times per second
uniform float interlacing; // 0 to 1
uniform float blur;        // in PS2 pixels

// Pixels stay square and sharp, even when the window is not an exact multiple of the image
vec3 SampleSharp(vec2 pixel, vec2 size)
{
	vec2 scale = max(screenSize.xy / size, vec2(1.0));
	vec2 seam = floor(pixel + 0.5);
	pixel = seam + clamp((pixel - seam) * scale, -0.5, 0.5);
	return texture(image, pixel / size).rgb;
}

void main()
{
	vec2 size = vec2(textureSize(image, 0));
	vec2 pixel = TexCoord * size;

	// Interlacing: an old TV draws the even lines, then the odd lines, half a line lower
	float side = float(field) * 2.0 - 1.0;
	pixel.y += side * 0.25 * interlacing;

	vec3 color = SampleSharp(pixel, size);

	if (blur > 0.0)
	{
		vec3 soft = color * 4.0;
		soft += (SampleSharp(pixel + vec2(blur, 0.0), size) + SampleSharp(pixel - vec2(blur, 0.0), size)) * 2.0;
		soft += (SampleSharp(pixel + vec2(0.0, blur), size) + SampleSharp(pixel - vec2(0.0, blur), size)) * 2.0;
		soft += SampleSharp(pixel + vec2(blur, blur), size) + SampleSharp(pixel + vec2(-blur, blur), size);
		soft += SampleSharp(pixel + vec2(blur, -blur), size) + SampleSharp(pixel - vec2(blur, blur), size);
		color = soft / 16.0;
	}

	// The lines of the other field are a bit darker. The average brightness does not change.
	float line = mod(floor(TexCoord.y * size.y) + float(field), 2.0) * 2.0 - 1.0;
	color *= 1.0 + line * 0.15 * interlacing;

	FragColor = vec4(color, 1.0);
}
