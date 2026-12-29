#pragma once

#include "Resources/Model.h"
#include "Resources/PrefabLibrary.h"
#include "Resources/Shader.h"
#include "Resources/Texture.h"

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Resources
{
	// Loads each file only once and shares it
	class ResourcesManager
	{
	public:
		ResourcesManager();

		std::shared_ptr<Shader> LoadShader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);
		std::shared_ptr<Texture> LoadTexture(const std::filesystem::path& path);
		std::shared_ptr<Model> LoadModel(const std::filesystem::path& path); // nullptr if it fails

		// From the text stored in a scene: "cube", "sphere", "plane", or a file relative to resources/.
		// Never nullptr: a missing file is replaced by a cube.
		std::shared_ptr<Model> GetModel(const std::string& source);

		// The same for a texture. nullptr if it is empty or missing.
		std::shared_ptr<Texture> GetTexture(const std::string& source);

		PrefabLibrary& GetPrefabs() { return m_prefabs; }

		// The files of resources/models and resources/textures, as sources
		static std::vector<std::string> FindModels();
		static std::vector<std::string> FindTextures();

		static bool IsShape(const std::string& source); // cube, sphere or plane: no file

		// The opposite, for a file. Outside of resources/ it is an absolute path.
		static std::string MakeSource(const std::filesystem::path& path);

		void ReloadShaders();
		void UnloadUnused(); // frees the models and textures that nothing uses anymore

	private:
		PrefabLibrary m_prefabs;
		std::vector<std::shared_ptr<Shader>> m_shaders;
		std::map<std::filesystem::path, std::shared_ptr<Texture>> m_textures;
		std::map<std::filesystem::path, std::shared_ptr<Model>> m_models;

		std::shared_ptr<Model> m_cube;
		std::shared_ptr<Model> m_sphere;
		std::shared_ptr<Model> m_plane;
	};
}
