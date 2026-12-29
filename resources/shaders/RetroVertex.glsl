#version 410 core

// One triangle bigger than the screen, made from the vertex number: no buffer needed
out vec2 TexCoord;

void main()
{
	TexCoord = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
	gl_Position = vec4(TexCoord * 2.0 - 1.0, 0.0, 1.0);
}
