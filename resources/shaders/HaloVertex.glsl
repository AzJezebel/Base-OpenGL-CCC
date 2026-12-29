#version 410 core

out vec2 Coord;      // -1 to 1 across the shape
out float Intensity;
out vec2 TubeCoord;  // x: 0 to 1 around the player, y: 0 to 1 from the floor to the top
out vec3 Position;
out vec3 Outside;    // from the axis of the tube
out float Ahead;     // 1: in front of the player, -1: behind him

uniform mat4 viewProjection;
uniform vec3 cameraRight;
uniform vec3 cameraUp;
uniform vec3 feet;   // of the player
uniform float time;  // seconds since the start
uniform int shape;   // 0: sparks, 1: rings going up, 2: glow on the floor, 3: tube
uniform int tube;    // 0: pillar, 1: concave pillar, 2: cup, 3: spiral. Same as Halo::Shape
uniform vec3 eye;    // of the player
uniform vec3 facing; // where the player looks, horizontal

const float TWO_PI = 6.2831853;
const float RING_PARTS = 96.0;
const float TOP = 2.5; // meters, where the sparks and the rings disappear

const float TUBE_ROWS = 96.0;

const vec2 CORNERS[6] = vec2[](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(1.0, 1.0), vec2(-1.0, -1.0), vec2(1.0, 1.0), vec2(-1.0, 1.0));

float Random(float seed)
{
	return fract(sin(seed * 127.1 + 11.7) * 43758.5453);
}

// Radius of the tube, from the floor (0) to the top (1)
float GetRadius(float height)
{
	if (tube == 2)
		return 0.8 + 0.35 * height + 1.5 * height * height * height;

	// Concave: thinner in the middle
	float side = (height - 0.45) / 0.55;
	return tube <= 1 ? 0.95 + 0.75 * side * side : 1.0 + 0.6 * side * side;
}

// From the middle of the tube, its vertical lines always look straight, whatever its shape. So they are turned around
// the player, away from the middle of his view: a little at the height of his eyes, and more above and below.
vec3 BendAside(vec3 outside, float height)
{
	vec3 right = vec3(-facing.z, 0.0, facing.x);
	float side = atan(dot(outside, right), dot(outside, facing));
	float slope = (feet.y + height - eye.y) / 1.2;
	side += 0.95 * slope * slope / (slope * slope + 0.3) * sin(side);
	return facing * cos(side) + right * sin(side);
}

void main()
{
	TubeCoord = vec2(0.0);
	Outside = vec3(0.0, 1.0, 0.0);
	Ahead = 0.0;
	vec2 corner = CORNERS[gl_VertexID % 6];
	vec3 position;

	if (shape == 0)
	{
		// Each spark turns around the player and goes up, then starts again from the floor
		float id = float(gl_InstanceID);
		float life = fract(Random(id) + time * mix(0.22, 0.5, Random(id + 0.31)));
		float opening = 1.0 - exp(-time * 5.0);
		float radius = mix(0.75, 1.9, Random(id + 0.57)) * mix(0.35, 1.0, opening) * (1.0 - 0.25 * life);
		float angle = TWO_PI * Random(id + 0.73) + time * mix(0.5, 1.4, Random(id + 0.19)) + life * 1.5;

		float size = mix(0.008, 0.02, pow(Random(id + 0.91), 3.0)) * (1.0 - 0.5 * life);
		vec3 center = feet + vec3(cos(angle) * radius, life * TOP, sin(angle) * radius);
		position = center + (cameraRight * corner.x + cameraUp * corner.y) * size * 2.0;
		Intensity = sin(life * 3.14159) * mix(0.6, 1.0, sin(time * 14.0 + id * 2.4) * 0.5 + 0.5) * 1.6;
	}
	else
	{
		float part = floor(float(gl_VertexID) / 6.0) + (corner.x * 0.5 + 0.5);
		float angle = TWO_PI * part / RING_PARTS;
		vec3 outside = vec3(cos(angle), 0.0, sin(angle));
		Outside = outside;

		if (shape == 1)
		{
			// Three rings, one after the other
			float life = clamp((time - 0.35 * float(gl_InstanceID)) / 1.7, 0.0, 1.0);
			float height = TOP * (1.0 - pow(1.0 - life, 1.6));
			float radius = mix(1.05, 1.4, life);
			position = feet + outside * radius + vec3(0.0, height + corner.y * 0.09, 0.0);
			Intensity = sin(life * 3.14159) * 0.95;
		}
		else if (shape == 3)
		{
			// It grows from the floor
			float height = (float(gl_InstanceID) + corner.y * 0.5 + 0.5) / TUBE_ROWS;
			float grown = 1.0 - exp(-time * 4.0);
			if (tube == 1)
			{
				Ahead = dot(outside, facing);
				outside = BendAside(outside, height * 4.2);
				Outside = outside;
			}
			position = feet + outside * GetRadius(height) * mix(0.6, 1.0, grown) + vec3(0.0, height * (tube == 2 ? 3.1 : 4.2) * grown, 0.0);
			TubeCoord = vec2(part / RING_PARTS, height);
			Intensity = 1.0;
		}
		else
		{
			float opening = 1.0 - exp(-time * 4.0);
			float radius = 1.35 * opening + corner.y * 0.6 * opening; // wide and dim: a glow, not a line
			position = feet + outside * radius + vec3(0.0, 0.03, 0.0);
			Intensity = 0.2;
		}
		corner.x = 0.0;
	}

	Coord = corner;
	Position = position;
	gl_Position = viewProjection * vec4(position, 1.0);
}
