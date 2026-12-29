#version 410 core

in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2D scene;
uniform sampler2D blurred; // the same image, out of focus
uniform sampler2D depth;
uniform vec3 planes;       // x: near, y: far
uniform float focus;       // meters: everything closer is sharp
uniform float strength;    // 0 to 1

// Depth of field with a fixed focus, like the photo of a small model: the far things, and the top
// and the bottom of the image, are blurred.
void main()
{
	float z = texture(depth, TexCoord).r * 2.0 - 1.0;
	float meters = 2.0 * planes.x * planes.y / (planes.y + planes.x - z * (planes.y - planes.x));

	float far = smoothstep(focus, focus * 3.5, meters);
	float edge = smoothstep(0.6, 1.0, abs(TexCoord.y * 2.0 - 1.0));
	float blur = clamp(max(far, edge * 0.85), 0.0, 1.0) * strength;

	FragColor = vec4(mix(texture(scene, TexCoord).rgb, texture(blurred, TexCoord).rgb, blur), 1.0);
}
