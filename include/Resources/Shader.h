#pragma once

#include <glm/glm.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace Resources
{
	class Shader
	{
	public:
		Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);
		~Shader();

		Shader(const Shader&) = delete;
		Shader& operator=(const Shader&) = delete;

		// Compiles the files again. If there is an error, the previous version is kept.
		bool Reload();

		void Use() const;

		void SetBool(const std::string& name, bool value) const;
		void SetInt(const std::string& name, int value) const;
		void SetFloat(const std::string& name, float value) const;
		void SetVec2(const std::string& name, const glm::vec2& value) const;
		void SetVec3(const std::string& name, const glm::vec3& value) const;
		void SetVec4Array(const std::string& name, const std::vector<glm::vec4>& values) const;
		void SetMat3(const std::string& name, const glm::mat3& value) const;
		void SetMat4(const std::string& name, const glm::mat4& value) const;

	private:
		static std::string LoadFile(const std::filesystem::path& path);
		static unsigned int CompileStage(unsigned int type, const std::filesystem::path& path);

		int GetLocation(const std::string& name) const;

		std::filesystem::path m_vertexPath;
		std::filesystem::path m_fragmentPath;
		unsigned int m_ID = 0;
	};
}
