#include "LowRenderer/Mesh.h"

#include <glad/glad.h>

#include <cstddef>
#include <utility>

namespace LowRenderer
{
	Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
		: m_indexCount(static_cast<int>(indices.size()))
	{
		// Same locations as in VertexShader.glsl
		m_geometry = Gpu::CreateGeometry(vertices.data(), vertices.size() * sizeof(Vertex), sizeof(Vertex),
			{
				{ 0, 3, offsetof(Vertex, m_position) },
				{ 1, 3, offsetof(Vertex, m_normal) },
				{ 2, 2, offsetof(Vertex, m_texCoord) }
			}, indices);
	}

	Mesh::~Mesh()
	{
		Gpu::DeleteGeometry(m_geometry); // empty in a moved-from mesh
	}

	Mesh::Mesh(Mesh&& other) noexcept
	{
		*this = std::move(other);
	}

	Mesh& Mesh::operator=(Mesh&& other) noexcept
	{
		std::swap(m_geometry, other.m_geometry);
		std::swap(m_indexCount, other.m_indexCount);
		return *this;
	}

	void Mesh::Draw() const
	{
		glBindVertexArray(m_geometry.m_vertexArray);
		glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
	}
}
