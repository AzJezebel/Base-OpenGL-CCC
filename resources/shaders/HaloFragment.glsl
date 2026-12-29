#version 410 core

in vec2 Coord;
in float Intensity;
in vec2 TubeCoord;
in vec3 Position;
in vec3 Outside;
in float Ahead;

out vec4 FragColor;

uniform vec3 color;
uniform float strength; // 0 to 1
uniform float time;
uniform int shape;
uniform int tube;
uniform vec3 eye;

const float TWO_PI = 6.2831853;

float Random(vec2 cell)
{
	return fract(sin(dot(cell, vec2(127.1, 311.7))) * 43758.5453);
}

// Soft random spots. "repeat": cells in one turn, so both ends of the tube are the same.
float Noise(vec2 position, float repeat)
{
	vec2 cell = floor(position);
	vec2 blend = smoothstep(0.0, 1.0, position - cell);
	float left = mod(cell.x, repeat);
	float right = mod(cell.x + 1.0, repeat);
	return mix(mix(Random(vec2(left, cell.y)), Random(vec2(right, cell.y)), blend.x),
		mix(Random(vec2(left, cell.y + 1.0)), Random(vec2(right, cell.y + 1.0)), blend.x), blend.y);
}

// Light of the tube at this point, 0 to about 1.5
float GetTubeLight()
{
	float turn = TubeCoord.x;
	float height = TubeCoord.y;

	if (tube == 0)
	{
		// Rays that go up: wide soft ones, and thin bright ones
		float wide = Noise(vec2(turn * 22.0 + 0.3 * sin(height * 4.0 + time), height * 1.2 - time * 0.9), 22.0);
		float thin = Noise(vec2(turn * 90.0, height * 1.6 - time * 1.6), 90.0);
		return 0.1 + 0.9 * smoothstep(0.35, 0.95, wide) + 0.9 * pow(thin, 5.0);
	}
	if (tube == 1)
	{
		// Many rays, gathered on both sides of the view as the walls of the tube
		float wide = Noise(vec2(turn * 40.0, height * 1.2 - time * 0.9), 40.0);
		float thin = Noise(vec2(turn * 190.0, height * 1.2 - time * 1.6), 190.0);
		float wall = (acos(clamp(Ahead, -1.0, 1.0)) - 0.5) / 0.2;
		return (0.1 + 0.9 * smoothstep(0.3, 0.9, wide) + 1.1 * pow(thin, 3.0)) * (0.25 + 0.8 * exp(-wall * wall));
	}
	if (tube == 2)
	{
		// Petals with bright edges, pointed at the top
		float petal = abs(fract(turn * 9.0 + 0.05 * sin(time * 1.5)) - 0.5) * 2.0; // 0 in the middle, 1 between two petals
		float top = 0.95 - 0.38 * petal * petal;
		float inside = 1.0 - smoothstep(top - 0.015, top, height);
		float rim = exp(-(top - height) * 16.0);
		float vein = exp(-90.0 * petal * petal);
		float rise = Noise(vec2(turn * 36.0, height * 2.5 - time * 1.4), 36.0);
		return inside * (0.08 + 1.1 * rim + 0.8 * pow(petal, 14.0) + 0.35 * vein + 0.35 * rise * rise);
	}

	// Ribbons that turn while they go up
	float ribbon = abs(fract(turn * 5.0 + height * 1.8 - time * 0.55) - 0.5) * 2.0;
	float second = abs(fract(turn * 5.0 - height * 1.3 - time * 0.3) - 0.5) * 2.0;
	float shine = 0.6 + 0.8 * Noise(vec2(turn * 40.0, height * 5.0 - time * 2.0), 40.0);
	return 0.06 + shine * (0.6 * smoothstep(0.4, 0.95, ribbon) + 0.6 * smoothstep(0.93, 0.99, ribbon) + 0.35 * smoothstep(0.7, 1.0, second));
}

void main()
{
	if (shape == 3)
	{
		// More light goes through when the surface is seen from the side, as with a curtain of mist
		vec3 view = normalize(Position - eye);
		float side = 1.0 - abs(dot(view, normalize(Outside)));
		float ends = smoothstep(0.0, 0.06, TubeCoord.y) * (1.0 - smoothstep(tube == 2 ? 0.9 : 0.55, 1.0, TubeCoord.y));
		float light = GetTubeLight() * ends * (0.65 + 0.55 * side) * strength;

		vec3 tint = mix(color, vec3(1.0, 0.95, 0.8), clamp(light - 0.55, 0.0, 0.6));
		FragColor = vec4(tint * light * 0.7, min(light * 0.25, 0.6)); // hides a little what is behind
		return;
	}

	// Soft edges, and almost white in the middle, except for the glow on the floor
	float light = exp(-4.0 * dot(Coord, Coord)) - 0.018;
	vec3 tint = mix(color, vec3(1.0, 0.97, 0.88), shape == 2 ? 0.0 : light * light * 0.6);
	FragColor = vec4(tint * max(light, 0.0) * Intensity * strength, 0.0);
}
