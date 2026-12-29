#include "Resources/Shader.h"

#include "Core/Files.h"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <optional>
#include <utility>

namespace Resources
{
	Shader::Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath)
		: m_vertexPath(vertexPath), m_fragmentPath(fragmentPath)
	{
		Reload();
	}

	Shader::~Shader()
	{
		glDeleteProgram(m_ID);
	}

	bool Shader::Reload()
	{
		const unsigned int vertexShader = CompileStage(GL_VERTEX_SHADER, m_vertexPath);
		const unsigned int fragmentShader = CompileStage(GL_FRAGMENT_SHADER, m_fragmentPath);

		if (vertexShader == 0 || fragmentShader == 0)
		{
			glDeleteShader(vertexShader);
			glDeleteShader(fragmentShader);
			return false;
		}

		const unsigned int program = glCreateProgram();
		glAttachShader(program, vertexShader);
		glAttachShader(program, fragmentShader);
		glLinkProgram(program);

		glDeleteShader(vertexShader);
		glDeleteShader(fragmentShader);

		int success = 0;
		glGetProgramiv(program, GL_LINK_STATUS, &success);
		if (!success)
		{
			char infoLog[1024];
			glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);
			std::cerr << "[Shader] Linking failed\n" << infoLog << std::endl;
			glDeleteProgram(program);
			return false;
		}

		glDeleteProgram(m_ID);
		m_ID = program;

		std::cout << "[Shader] Loaded " << m_vertexPath.filename().u8string()
			<< " + " << m_fragmentPath.filename().u8string() << std::endl;
		return true;
	}

	std::string Shader::LoadFile(const std::filesystem::path& path)
	{
		std::string text;
		if (std::optional<std::string> content = Core::ReadFile(path))
		{
			text = std::move(*content);
		}
		else
		{
			std::cerr << "[Shader] Couldn't open the file : " << path.u8string() << std::endl;
			return {};
		}

		// Visual Studio can save files with a UTF-8 BOM, which GLSL compilers reject
		if (text.compare(0, 3, "\xEF\xBB\xBF") == 0)
			text.erase(0, 3);

		return text;
	}

	unsigned int Shader::CompileStage(unsigned int type, const std::filesystem::path& path)
	{
		const std::string source = LoadFile(path);
		if (source.empty())
			return 0;

		const char* sourcePtr = source.c_str();
		const unsigned int shader = glCreateShader(type);
		glShaderSource(shader, 1, &sourcePtr, nullptr);
		glCompileShader(shader);

		int success = 0;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
		if (!success)
		{
			char infoLog[1024];
			glGetShaderInfoLog(shader, sizeof(infoLog), nullptr, infoLog);
			std::cerr << "[Shader] Compilation failed : " << path.filename().u8string() << "\n" << infoLog << std::endl;
			glDeleteShader(shader);
			return 0;
		}

		return shader;
	}

	void Shader::Use() const
	{
		glUseProgram(m_ID);
	}

	int Shader::GetLocation(const std::string& name) const
	{
		return glGetUniformLocation(m_ID, name.c_str());
	}

	void Shader::SetBool(const std::string& name, bool value) const
	{
		glProgramUniform1i(m_ID, GetLocation(name), value ? 1 : 0);
	}

	void Shader::SetInt(const std::string& name, int value) const
	{
		glProgramUniform1i(m_ID, GetLocation(name), value);
	}

	void Shader::SetFloat(const std::string& name, float value) const
	{
		glProgramUniform1f(m_ID, GetLocation(name), value);
	}

	void Shader::SetVec2(const std::string& name, const glm::vec2& value) const
	{
		glProgramUniform2fv(m_ID, GetLocation(name), 1, glm::value_ptr(value));
	}

	void Shader::SetVec3(const std::string& name, const glm::vec3& value) const
	{
		glProgramUniform3fv(m_ID, GetLocation(name), 1, glm::value_ptr(value));
	}

	void Shader::SetVec4Array(const std::string& name, const std::vector<glm::vec4>& values) const
	{
		if (!values.empty())
			glProgramUniform4fv(m_ID, GetLocation(name), static_cast<GLsizei>(values.size()), glm::value_ptr(values[0]));
	}

	void Shader::SetMat3(const std::string& name, const glm::mat3& value) const
	{
		glProgramUniformMatrix3fv(m_ID, GetLocation(name), 1, GL_FALSE, glm::value_ptr(value));
	}

	void Shader::SetMat4(const std::string& name, const glm::mat4& value) const
	{
		glProgramUniformMatrix4fv(m_ID, GetLocation(name), 1, GL_FALSE, glm::value_ptr(value));
	}
}
