#pragma once

#include "LowRenderer/Mesh.h"
#include "Physics/AABB.h"
#include "Resources/Shader.h"
#include "Resources/Texture.h"

#include <filesystem>
#include <memory>
#include <vector>

struct aiMaterial;
struct aiMesh;
struct aiScene;

namespace Resources
{
	class ResourcesManager;

	struct Material
	{
		glm::vec3 m_diffuseColor{ 1.f };
		float m_shininess = 32.f;
		std::shared_ptr<Texture> m_diffuseMap; // empty if there is no texture
		bool m_keepsTexture = false; // its name in the file starts with "Keep": books of a shelf...
	};

	// One or several meshes, each with its material
	class Model
	{
	public:
		explicit Model(LowRenderer::Mesh&& mesh, const glm::vec3& size = glm::vec3(1.f)); // basic shape
		Model(const std::filesystem::path& path, ResourcesManager& resources); // file loaded with Assimp

		// A smaller copy whose sides are shorter, but not thinner: for a frame. Everything beyond half of the size, on
		// each axis, comes closer to the center by "reduction" (in model space). The texture is cut, not squeezed.
		std::shared_ptr<Model> MakeSmaller(const glm::vec3& reduction) const;
		bool CanBeSmaller() const; // false for the basic shapes, which have no sides to keep, and for the huge files

		bool IsValid() const { return !m_parts.empty(); }
		// "texture" replaces the ones of the file, except for the materials that keep theirs.
		// "detailTexture" replaces these.
		void Draw(const Shader& shader, const Texture* texture = nullptr, const Texture* detailTexture = nullptr) const;

		// Every file read to load it: the model, its materials and its textures
		const std::vector<std::filesystem::path>& GetFiles() const { return m_files; }

		// Bounding box, in model space
		Physics::AABB GetBounds() const { return { m_min, m_max }; }
		Physics::AABB GetDetailBounds() const { return { m_detailMin, m_detailMax }; } // only the parts that keep their texture
		glm::vec3 GetCenter() const { return (m_min + m_max) * 0.5f; }
		glm::vec3 GetSize() const { return m_max - m_min; }

	private:
		Model() = default;

		struct Part
		{
			LowRenderer::Mesh m_mesh;
			unsigned int m_materialIndex;
			std::vector<LowRenderer::Vertex> m_vertices; // three for each triangle, for MakeSmaller
		};

		void AddPart(const aiMesh& mesh);
		Material LoadMaterial(const aiScene& scene, const aiMaterial& material,
			const std::filesystem::path& modelPath, ResourcesManager& resources);

		std::vector<Part> m_parts;
		std::vector<Material> m_materials;
		std::vector<std::filesystem::path> m_files;
		glm::vec3 m_min{ -0.5f };
		glm::vec3 m_max{ 0.5f };
		glm::vec3 m_detailMin{ 0.f };
		glm::vec3 m_detailMax{ 0.f };
	};
}
