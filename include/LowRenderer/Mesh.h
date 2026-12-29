#pragma once

#include "LowRenderer/Gpu.h"

#include <glm/glm.hpp>

#include <vector>

namespace LowRenderer
{
	struct Vertex
	{
		glm::vec3 m_position{ 0.f };
		glm::vec3 m_normal{ 0.f, 1.f, 0.f };
		glm::vec2 m_texCoord{ 0.f };
	};

	// Triangles stored on the graphics card
	class Mesh
	{
	public:
		Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
		~Mesh();

		// It owns OpenGL objects: it can be moved, not copied
		Mesh(const Mesh&) = delete;
		Mesh& operator=(const Mesh&) = delete;
		Mesh(Mesh&& other) noexcept;
		Mesh& operator=(Mesh&& other) noexcept;

		void Draw() const;

	private:
		Gpu::Geometry m_geometry;
		int m_indexCount = 0;
	};
}
