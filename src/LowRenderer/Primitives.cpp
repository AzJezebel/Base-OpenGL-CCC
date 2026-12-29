#include "LowRenderer/Primitives.h"

#include <glm/gtc/constants.hpp>

#include <cmath>

namespace LowRenderer::Primitives
{
	// Adds a 1x1 square facing "normal", at "distance" from the origin
	static void AddSquare(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
		const glm::vec3& normal, const glm::vec3& right, float distance)
	{
		const glm::vec3 up = glm::cross(normal, right);
		const glm::vec3 center = normal * distance;
		const unsigned int first = static_cast<unsigned int>(vertices.size());

		vertices.push_back({ center - 0.5f * right - 0.5f * up, normal, { 0.f, 0.f } });
		vertices.push_back({ center + 0.5f * right - 0.5f * up, normal, { 1.f, 0.f } });
		vertices.push_back({ center + 0.5f * right + 0.5f * up, normal, { 1.f, 1.f } });
		vertices.push_back({ center - 0.5f * right + 0.5f * up, normal, { 0.f, 1.f } });

		for (unsigned int offset : { 0u, 1u, 2u, 0u, 2u, 3u })
			indices.push_back(first + offset);
	}

	Mesh CreateCube()
	{
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		AddSquare(vertices, indices, { 0.f, 0.f, 1.f }, { 1.f, 0.f, 0.f }, 0.5f);  // front
		AddSquare(vertices, indices, { 0.f, 0.f, -1.f }, { -1.f, 0.f, 0.f }, 0.5f); // back
		AddSquare(vertices, indices, { 1.f, 0.f, 0.f }, { 0.f, 0.f, -1.f }, 0.5f); // right
		AddSquare(vertices, indices, { -1.f, 0.f, 0.f }, { 0.f, 0.f, 1.f }, 0.5f); // left
		AddSquare(vertices, indices, { 0.f, 1.f, 0.f }, { 1.f, 0.f, 0.f }, 0.5f);  // top
		AddSquare(vertices, indices, { 0.f, -1.f, 0.f }, { 1.f, 0.f, 0.f }, 0.5f); // bottom

		return Mesh(vertices, indices);
	}

	Mesh CreatePlane()
	{
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		AddSquare(vertices, indices, { 0.f, 1.f, 0.f }, { 1.f, 0.f, 0.f }, 0.f);

		return Mesh(vertices, indices);
	}

	Mesh CreateSphere(int slices, int stacks)
	{
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		for (int stack = 0; stack <= stacks; ++stack)
		{
			const float v = static_cast<float>(stack) / static_cast<float>(stacks);
			const float phi = v * glm::pi<float>(); // 0 at the bottom, pi at the top

			for (int slice = 0; slice <= slices; ++slice)
			{
				const float u = static_cast<float>(slice) / static_cast<float>(slices);
				const float theta = u * glm::two_pi<float>();

				const glm::vec3 normal(
					std::sin(phi) * std::sin(theta),
					-std::cos(phi),
					std::sin(phi) * std::cos(theta));

				vertices.push_back({ normal * 0.5f, normal, { u, v } });
			}
		}

		const unsigned int rowSize = static_cast<unsigned int>(slices) + 1;
		for (unsigned int stack = 0; stack < static_cast<unsigned int>(stacks); ++stack)
		{
			for (unsigned int slice = 0; slice < static_cast<unsigned int>(slices); ++slice)
			{
				const unsigned int bottom = stack * rowSize + slice;
				const unsigned int top = bottom + rowSize;

				for (unsigned int index : { bottom, bottom + 1, top + 1, bottom, top + 1, top })
					indices.push_back(index);
			}
		}

		return Mesh(vertices, indices);
	}
}
