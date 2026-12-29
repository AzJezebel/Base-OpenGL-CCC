#include "Resources/ResourcesManager.h"

#include "Core/Files.h"
#include "Core/Paths.h"
#include "LowRenderer/Primitives.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <iterator>

namespace Resources
{
	ResourcesManager::ResourcesManager()
		: m_cube(std::make_shared<Model>(LowRenderer::Primitives::CreateCube())),
		m_sphere(std::make_shared<Model>(LowRenderer::Primitives::CreateSphere())),
		m_plane(std::make_shared<Model>(LowRenderer::Primitives::CreatePlane(), glm::vec3(1.f, 0.f, 1.f)))
	{
	}

	std::shared_ptr<Shader> ResourcesManager::LoadShader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath)
	{
		m_shaders.push_back(std::make_shared<Shader>(vertexPath, fragmentPath));
		return m_shaders.back();
	}

	std::shared_ptr<Texture> ResourcesManager::LoadTexture(const std::filesystem::path& path)
	{
		const std::filesystem::path key = path.lexically_normal();

		const auto it = m_textures.find(key);
		if (it != m_textures.end())
			return it->second;

		auto texture = std::make_shared<Texture>(key);
		if (texture->IsValid())
			m_textures[key] = texture;

		return texture;
	}

	std::shared_ptr<Model> ResourcesManager::LoadModel(const std::filesystem::path& path)
	{
		const std::filesystem::path key = path.lexically_normal();

		const auto it = m_models.find(key);
		if (it != m_models.end())
			return it->second;

		auto model = std::make_shared<Model>(key, *this);
		if (!model->IsValid())
			return nullptr;

		m_models[key] = model;
		return model;
	}

	std::shared_ptr<Model> ResourcesManager::GetModel(const std::string& source)
	{
		if (source == "cube")
			return m_cube;
		if (source == "sphere")
			return m_sphere;
		if (source == "plane")
			return m_plane;

		// An absolute path replaces the folder on the left
		const std::shared_ptr<Model> model = LoadModel(Core::GetResourcesDir() / std::filesystem::u8path(source));
		if (model)
			return model;

		std::cerr << "[Resources] Missing model \"" << source << "\", replaced by a cube" << std::endl;
		return m_cube;
	}

	std::shared_ptr<Texture> ResourcesManager::GetTexture(const std::string& source)
	{
		if (source.empty())
			return nullptr;

		const std::shared_ptr<Texture> texture = LoadTexture(Core::GetResourcesDir() / std::filesystem::u8path(source));
		return texture->IsValid() ? texture : nullptr;
	}

	static std::vector<std::string> FindFiles(const char* folder, const std::vector<std::string>& extensions)
	{
		std::vector<std::string> sources;

		for (const std::filesystem::path& file : Core::FindFiles(Core::GetResourcesDir() / folder))
		{
			std::string extension = file.extension().u8string();
			std::transform(extension.begin(), extension.end(), extension.begin(),
				[](unsigned char c) { return static_cast<char>(std::tolower(c)); });

			if (std::find(extensions.begin(), extensions.end(), extension) != extensions.end())
				sources.push_back(ResourcesManager::MakeSource(file));
		}

		std::sort(sources.begin(), sources.end());
		return sources;
	}

	std::vector<std::string> ResourcesManager::FindModels()
	{
		// Same formats as the Assimp importers enabled in cmake/Dependencies.cmake
		return FindFiles("models", { ".obj", ".fbx", ".gltf", ".glb", ".dae", ".stl", ".ply" });
	}

	std::vector<std::string> ResourcesManager::FindTextures()
	{
		return FindFiles("textures", { ".png", ".jpg", ".jpeg", ".bmp", ".tga" });
	}

	bool ResourcesManager::IsShape(const std::string& source)
	{
		return source == "cube" || source == "sphere" || source == "plane";
	}

	std::string ResourcesManager::MakeSource(const std::filesystem::path& path)
	{
		const std::filesystem::path relative = path.lexically_normal().lexically_relative(Core::GetResourcesDir().lexically_normal());
		if (relative.empty() || *relative.begin() == "..")
			return path.generic_u8string();
		return relative.generic_u8string();
	}

	void ResourcesManager::UnloadUnused()
	{
		// Models first: they are what keeps the textures in use
		for (auto it = m_models.begin(); it != m_models.end();)
			it = it->second.use_count() == 1 ? m_models.erase(it) : std::next(it);
		for (auto it = m_textures.begin(); it != m_textures.end();)
			it = it->second.use_count() == 1 ? m_textures.erase(it) : std::next(it);
	}

	void ResourcesManager::ReloadShaders()
	{
		for (const std::shared_ptr<Shader>& shader : m_shaders)
			shader->Reload();
	}
}
