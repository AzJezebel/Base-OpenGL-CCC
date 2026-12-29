#include "Resources/Model.h"

#include "Core/Files.h"
#include "Resources/ResourcesManager.h"

#include <assimp/IOStream.hpp>
#include <assimp/IOSystem.hpp>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <utility>

namespace Resources
{
	static constexpr size_t MAX_KEPT_VERTICES = 30000; // bigger models cannot be made smaller

	// Content of a file, read at once
	class FileStream : public Assimp::IOStream
	{
	public:
		explicit FileStream(std::string&& content) : m_content(std::move(content)) {}

		size_t Read(void* buffer, size_t size, size_t count) override
		{
			const size_t available = size > 0 ? std::min(count, (m_content.size() - m_position) / size) : 0;
			std::memcpy(buffer, m_content.data() + m_position, available * size);
			m_position += available * size;
			return available;
		}

		aiReturn Seek(size_t offset, aiOrigin origin) override
		{
			const size_t start = origin == aiOrigin_SET ? 0 : (origin == aiOrigin_CUR ? m_position : m_content.size());
			if (start + offset > m_content.size())
				return aiReturn_FAILURE;
			m_position = start + offset;
			return aiReturn_SUCCESS;
		}

		size_t Write(const void*, size_t, size_t) override { return 0; }
		size_t Tell() const override { return m_position; }
		size_t FileSize() const override { return m_content.size(); }
		void Flush() override {}

	private:
		std::string m_content;
		size_t m_position = 0;
	};

	// Opens the files with Core::ReadFile, because they can be inside the .exe, and remembers them.
	// A model can use others: .mtl, .bin...
	class RecordingIOSystem : public Assimp::IOSystem
	{
	public:
		explicit RecordingIOSystem(std::vector<std::filesystem::path>& files) : m_files(files) {}

		bool Exists(const char* file) const override { return Core::FileExists(std::filesystem::u8path(file)); }
		char getOsSeparator() const override { return '/'; }
		void Close(Assimp::IOStream* stream) override { delete stream; }

		Assimp::IOStream* Open(const char* file, const char* /*mode*/) override
		{
			const std::filesystem::path path = std::filesystem::u8path(file);
			std::optional<std::string> content = Core::ReadFile(path);
			if (!content)
				return nullptr;
			m_files.push_back(path);
			return new FileStream(std::move(*content));
		}

	private:
		std::vector<std::filesystem::path>& m_files;
	};

	Model::Model(LowRenderer::Mesh&& mesh, const glm::vec3& size)
		: m_min(size * -0.5f), m_max(size * 0.5f)
	{
		m_materials.emplace_back();
		m_parts.push_back({ std::move(mesh), 0, {} });
	}

	Model::Model(const std::filesystem::path& path, ResourcesManager& resources)
	{
		Assimp::Importer importer;
		importer.SetIOHandler(new RecordingIOSystem(m_files)); // the importer deletes it
		const aiScene* scene = importer.ReadFile(path.u8string(),
			aiProcess_Triangulate |
			aiProcess_GenSmoothNormals |       // only if the file has no normals
			aiProcess_JoinIdenticalVertices |
			aiProcess_SortByPType |            // separates points and lines from triangles
			aiProcess_PreTransformVertices |   // applies the node hierarchy (drops animations)
			aiProcess_ImproveCacheLocality);

		if (scene == nullptr || !scene->HasMeshes())
		{
			std::cerr << "[Model] Couldn't load " << path.u8string() << " : " << importer.GetErrorString() << std::endl;
			return;
		}

		m_min = glm::vec3(std::numeric_limits<float>::max());
		m_max = glm::vec3(std::numeric_limits<float>::lowest());

		for (unsigned int i = 0; i < scene->mNumMaterials; ++i)
			m_materials.push_back(LoadMaterial(*scene, *scene->mMaterials[i], path, resources));

		for (unsigned int i = 0; i < scene->mNumMeshes; ++i)
			AddPart(*scene->mMeshes[i]);

		std::cout << "[Model] Loaded " << path.filename().u8string() << " (" << m_parts.size() << " meshes)" << std::endl;
	}

	void Model::AddPart(const aiMesh& mesh)
	{
		if ((mesh.mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0)
			return;

		const bool isDetail = m_materials[mesh.mMaterialIndex].m_keepsTexture;
		const bool isFirstDetail = isDetail && m_detailMin == m_detailMax;
		std::vector<LowRenderer::Vertex> vertices(mesh.mNumVertices);
		for (unsigned int i = 0; i < mesh.mNumVertices; ++i)
		{
			LowRenderer::Vertex& vertex = vertices[i];

			vertex.m_position = { mesh.mVertices[i].x, mesh.mVertices[i].y, mesh.mVertices[i].z };

			if (mesh.HasNormals())
				vertex.m_normal = { mesh.mNormals[i].x, mesh.mNormals[i].y, mesh.mNormals[i].z };

			if (mesh.HasTextureCoords(0))
				vertex.m_texCoord = { mesh.mTextureCoords[0][i].x, mesh.mTextureCoords[0][i].y };

			m_min = glm::min(m_min, vertex.m_position);
			m_max = glm::max(m_max, vertex.m_position);
			if (isDetail)
			{
				const bool isFirst = isFirstDetail && i == 0;
				m_detailMin = isFirst ? vertex.m_position : glm::min(m_detailMin, vertex.m_position);
				m_detailMax = isFirst ? vertex.m_position : glm::max(m_detailMax, vertex.m_position);
			}
		}

		std::vector<unsigned int> indices;
		indices.reserve(static_cast<size_t>(mesh.mNumFaces) * 3);
		for (unsigned int i = 0; i < mesh.mNumFaces; ++i)
		{
			const aiFace& face = mesh.mFaces[i];
			indices.insert(indices.end(), face.mIndices, face.mIndices + face.mNumIndices);
		}

		std::vector<LowRenderer::Vertex> triangles;
		if (indices.size() <= MAX_KEPT_VERTICES)
		{
			triangles.reserve(indices.size());
			for (const unsigned int index : indices)
				triangles.push_back(vertices[index]);
		}
		m_parts.push_back({ LowRenderer::Mesh(vertices, indices), mesh.mMaterialIndex, std::move(triangles) });
	}

	Material Model::LoadMaterial(const aiScene& scene, const aiMaterial& material,
		const std::filesystem::path& modelPath, ResourcesManager& resources)
	{
		Material result;

		aiString name;
		if (material.Get(AI_MATKEY_NAME, name) == AI_SUCCESS)
			result.m_keepsTexture = std::strncmp(name.C_Str(), "Keep", 4) == 0;

		aiColor3D color;
		if (material.Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
			result.m_diffuseColor = { color.r, color.g, color.b };

		float shininess = 0.f;
		if (material.Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS && shininess > 1.f)
			result.m_shininess = shininess;

		// Old formats use DIFFUSE, glTF uses BASE_COLOR
		aiString texturePath;
		if (material.GetTexture(aiTextureType_DIFFUSE, 0, &texturePath) != AI_SUCCESS &&
			material.GetTexture(aiTextureType_BASE_COLOR, 0, &texturePath) != AI_SUCCESS)
			return result;

		if (const aiTexture* embedded = scene.GetEmbeddedTexture(texturePath.C_Str()))
		{
			// mHeight == 0 means a compressed image (png, jpg) of mWidth bytes
			if (embedded->mHeight == 0)
				result.m_diffuseMap = std::make_shared<Texture>(reinterpret_cast<const unsigned char*>(embedded->pcData), embedded->mWidth);
		}
		else
		{
			// Relative to the model file. Exporters on Windows may write backslashes.
			std::string relativePath = texturePath.C_Str();
			for (char& c : relativePath)
			{
				if (c == '\\')
					c = '/';
			}

			std::filesystem::path fullPath = modelPath.parent_path() / std::filesystem::u8path(relativePath);

			// Files often keep an absolute path from the author's computer: try next to the model
			if (!Core::FileExists(fullPath))
				fullPath = modelPath.parent_path() / std::filesystem::u8path(relativePath).filename();

			result.m_diffuseMap = resources.LoadTexture(fullPath);
			if (result.m_diffuseMap->IsValid())
				m_files.push_back(fullPath);
		}

		if (result.m_diffuseMap && !result.m_diffuseMap->IsValid())
			result.m_diffuseMap.reset();

		return result;
	}

	bool Model::CanBeSmaller() const
	{
		return std::all_of(m_parts.begin(), m_parts.end(), [](const Part& part) { return !part.m_vertices.empty(); });
	}

	std::shared_ptr<Model> Model::MakeSmaller(const glm::vec3& reduction) const
	{
		std::shared_ptr<Model> result(new Model());
		result->m_materials = m_materials;
		result->m_files = m_files;

		const glm::vec3 limit = glm::max(glm::abs(m_min), glm::abs(m_max)) * 0.5f;
		const auto move = [&](const glm::vec3& position)
		{
			glm::vec3 moved = position;
			for (int axis = 0; axis < 3; ++axis)
			{
				if (std::abs(position[axis]) > limit[axis])
					moved[axis] -= std::copysign(reduction[axis], position[axis]);
			}
			return moved;
		};

		result->m_min = result->m_detailMin = glm::vec3(std::numeric_limits<float>::max());
		result->m_max = result->m_detailMax = glm::vec3(std::numeric_limits<float>::lowest());
		for (const Part& part : m_parts)
		{
			const bool isDetail = m_materials[part.m_materialIndex].m_keepsTexture;
			std::vector<LowRenderer::Vertex> vertices = part.m_vertices;
			std::vector<unsigned int> indices(vertices.size());
			for (size_t i = 0; i < indices.size(); ++i)
				indices[i] = static_cast<unsigned int>(i);

			for (size_t first = 0; first + 3 <= vertices.size(); first += 3)
			{
				const LowRenderer::Vertex* old = &part.m_vertices[first];

				// The side goes along the longest axis of the triangle, and the texture too
				const glm::vec3 size = glm::max(glm::max(old[0].m_position, old[1].m_position), old[2].m_position)
					- glm::min(glm::min(old[0].m_position, old[1].m_position), old[2].m_position);
				const int along = size.x >= size.y && size.x >= size.z ? 0 : (size.y >= size.z ? 1 : 2);
				int start = 0;
				int end = 0;
				for (int i = 1; i < 3; ++i)
				{
					start = old[i].m_position[along] < old[start].m_position[along] ? i : start;
					end = old[i].m_position[along] > old[end].m_position[along] ? i : end;
				}
				const float length = old[end].m_position[along] - old[start].m_position[along];
				const float slope = length > 0.f ? (old[end].m_texCoord.x - old[start].m_texCoord.x) / length : 0.f;
				const bool isShorter = move(old[end].m_position)[along] - move(old[start].m_position)[along] < length - 1e-5f;

				for (size_t i = 0; i < 3; ++i)
				{
					LowRenderer::Vertex& vertex = vertices[first + i];
					const glm::vec3 moved = move(old[i].m_position);
					if (isShorter)
						vertex.m_texCoord.x += slope * (moved[along] - vertex.m_position[along]);
					vertex.m_position = moved;

					result->m_min = glm::min(result->m_min, moved);
					result->m_max = glm::max(result->m_max, moved);
					if (isDetail)
					{
						result->m_detailMin = glm::min(result->m_detailMin, moved);
						result->m_detailMax = glm::max(result->m_detailMax, moved);
					}
				}
			}
			result->m_parts.push_back({ LowRenderer::Mesh(vertices, indices), part.m_materialIndex, {} });
		}
		return result;
	}

	void Model::Draw(const Shader& shader, const Texture* texture, const Texture* detailTexture) const
	{
		for (const Part& part : m_parts)
		{
			const Material& material = m_materials[part.m_materialIndex];

			shader.SetVec3("material.diffuseColor", material.m_diffuseColor);
			shader.SetFloat("material.shininess", material.m_shininess);
			const Texture* wanted = material.m_keepsTexture ? detailTexture : texture;
			const Texture* diffuseMap = wanted != nullptr ? wanted : material.m_diffuseMap.get();
			shader.SetBool("material.keepsTexture", material.m_keepsTexture);
			shader.SetBool("material.hasDiffuseMap", diffuseMap != nullptr);
			if (diffuseMap != nullptr)
				diffuseMap->Bind(0);

			part.m_mesh.Draw();
		}
	}
}
