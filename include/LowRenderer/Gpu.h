#pragma once

#include <cstddef>
#include <vector>

// Everything that is created or read on the graphics card goes through here.
//
// It only uses OpenGL 4.1, the last version of macOS, so the same code runs on Windows and on a Mac. Newer functions
// (glCreateTextures, glNamedBufferData, glBindTextureUnit...) do not exist there: do not use them, even if they work on
// your computer. The same for the shaders: #version 410 core.
namespace LowRenderer::Gpu
{
	constexpr int OPENGL_MAJOR = 4;
	constexpr int OPENGL_MINOR = 1;

	enum class TextureFormat
	{
		COLOR, // 8 bits
		HDR,   // can be brighter than white
		DEPTH
	};

	// 0 is never a valid object: the Delete functions ignore it

	// ---- Textures ----
	// "rgba": 4 bytes for each pixel, from the bottom row, or nullptr. "withMipmaps": smaller versions, for far objects.
	unsigned int CreateTexture(TextureFormat format, int width, int height, const unsigned char* rgba, bool withMipmaps);
	void SetTextureRepeat(unsigned int texture, bool repeat);
	void BindTexture(unsigned int unit, unsigned int texture);
	std::vector<unsigned char> ReadTexture(unsigned int texture, int level, int width, int height); // rgba, from the bottom row
	void DeleteTexture(unsigned int texture);

	// ---- Images to draw into ----
	unsigned int CreateFramebuffer(unsigned int colorTexture, unsigned int depthTexture); // "depthTexture" can be 0
	void BindFramebuffer(unsigned int framebuffer, int width, int height); // 0: the window
	void DeleteFramebuffer(unsigned int framebuffer);

	// ---- Triangles ----
	struct Attribute
	{
		unsigned int m_location = 0; // in the shader
		int m_floats = 0;
		size_t m_offset = 0;
	};
	struct Geometry
	{
		unsigned int m_vertexArray = 0;
		unsigned int m_vertices = 0;
		unsigned int m_indices = 0;
	};
	Geometry CreateGeometry(const void* vertices, size_t verticesSize, size_t vertexSize,
		const std::vector<Attribute>& attributes, const std::vector<unsigned int>& indices);
	Geometry CreateEmptyGeometry(); // for the shaders that make their own vertices
	void DeleteGeometry(const Geometry& geometry);
}
