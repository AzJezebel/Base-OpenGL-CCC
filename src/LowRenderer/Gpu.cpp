#include "LowRenderer/Gpu.h"

#include <glad/glad.h>

#include <algorithm>
#include <iostream>

namespace LowRenderer::Gpu
{
	// In OpenGL 4.1, an object must be bound to be changed. Textures are bound here on a unit that no shader uses,
	// so creating one never disturbs what is being drawn. macOS has 16 of them.
	static constexpr unsigned int WORK_UNIT = 15;

	class TextureWork
	{
	public:
		explicit TextureWork(unsigned int texture)
		{
			glActiveTexture(GL_TEXTURE0 + WORK_UNIT);
			glBindTexture(GL_TEXTURE_2D, texture);
		}
		~TextureWork()
		{
			glBindTexture(GL_TEXTURE_2D, 0);
			glActiveTexture(GL_TEXTURE0);
		}
		TextureWork(const TextureWork&) = delete;
		TextureWork& operator=(const TextureWork&) = delete;
	};

	// ---- Textures ----------------------------------------------------------

	unsigned int CreateTexture(TextureFormat format, int width, int height, const unsigned char* rgba, bool withMipmaps)
	{
		GLint stored = GL_RGBA8;
		GLenum channels = GL_RGBA;
		GLenum type = GL_UNSIGNED_BYTE;
		if (format == TextureFormat::HDR)
		{
			stored = GL_RGBA16F;
			type = GL_FLOAT;
		}
		else if (format == TextureFormat::DEPTH)
		{
			stored = GL_DEPTH_COMPONENT24;
			channels = GL_DEPTH_COMPONENT;
			type = GL_UNSIGNED_INT;
		}

		unsigned int texture = 0;
		glGenTextures(1, &texture);
		const TextureWork work(texture);

		int lastLevel = 0;
		if (withMipmaps)
		{
			while ((std::max(width, height) >> (lastLevel + 1)) > 0)
				++lastLevel;
		}
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, lastLevel);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, stored, width, height, 0, channels, type, rgba);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		if (withMipmaps)
			glGenerateMipmap(GL_TEXTURE_2D);

		const GLint filter = format == TextureFormat::DEPTH ? GL_NEAREST : GL_LINEAR;
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, withMipmaps ? GL_LINEAR_MIPMAP_LINEAR : filter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		return texture;
	}

	void SetTextureRepeat(unsigned int texture, bool repeat)
	{
		const TextureWork work(texture);
		const GLint mode = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, mode);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, mode);
	}

	void BindTexture(unsigned int unit, unsigned int texture)
	{
		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, texture);
	}

	std::vector<unsigned char> ReadTexture(unsigned int texture, int level, int width, int height)
	{
		std::vector<unsigned char> rgba(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);
		const TextureWork work(texture);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glGetTexImage(GL_TEXTURE_2D, level, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
		glPixelStorei(GL_PACK_ALIGNMENT, 4);
		return rgba;
	}

	void DeleteTexture(unsigned int texture)
	{
		glDeleteTextures(1, &texture); // OpenGL ignores 0
	}

	// ---- Images to draw into -----------------------------------------------

	unsigned int CreateFramebuffer(unsigned int colorTexture, unsigned int depthTexture)
	{
		GLint previous = 0;
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous);

		unsigned int framebuffer = 0;
		glGenFramebuffers(1, &framebuffer);
		glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTexture, 0);
		if (depthTexture != 0)
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture, 0);
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
			std::cerr << "[Gpu] Incomplete framebuffer" << std::endl;

		glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previous));
		return framebuffer;
	}

	void BindFramebuffer(unsigned int framebuffer, int width, int height)
	{
		glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
		glViewport(0, 0, width, height);
	}

	void DeleteFramebuffer(unsigned int framebuffer)
	{
		glDeleteFramebuffers(1, &framebuffer);
	}

	// ---- Triangles ---------------------------------------------------------

	Geometry CreateGeometry(const void* vertices, size_t verticesSize, size_t vertexSize,
		const std::vector<Attribute>& attributes, const std::vector<unsigned int>& indices)
	{
		Geometry geometry;
		glGenVertexArrays(1, &geometry.m_vertexArray);
		glGenBuffers(1, &geometry.m_vertices);
		glGenBuffers(1, &geometry.m_indices);

		// The vertex array remembers the buffers and the attributes set while it is bound
		glBindVertexArray(geometry.m_vertexArray);
		glBindBuffer(GL_ARRAY_BUFFER, geometry.m_vertices);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verticesSize), vertices, GL_STATIC_DRAW);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geometry.m_indices);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)), indices.data(), GL_STATIC_DRAW);
		for (const Attribute& attribute : attributes)
		{
			glEnableVertexAttribArray(attribute.m_location);
			glVertexAttribPointer(attribute.m_location, attribute.m_floats, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(vertexSize),
				reinterpret_cast<const void*>(attribute.m_offset));
		}

		glBindVertexArray(0); // first: it must keep its index buffer
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
		return geometry;
	}

	Geometry CreateEmptyGeometry()
	{
		Geometry geometry;
		glGenVertexArrays(1, &geometry.m_vertexArray);
		return geometry;
	}

	void DeleteGeometry(const Geometry& geometry)
	{
		glDeleteVertexArrays(1, &geometry.m_vertexArray);
		glDeleteBuffers(1, &geometry.m_vertices);
		glDeleteBuffers(1, &geometry.m_indices);
	}
}
