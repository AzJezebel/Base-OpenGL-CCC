#include "Core/JsonFile.h"

#include "Core/Files.h"

#include <fstream>

namespace Core
{
	// Position of the "]" that closes the list started at "begin", or npos if it contains objects or lists
	static size_t FindSimpleListEnd(const std::string& text, size_t begin)
	{
		bool inString = false;

		for (size_t i = begin + 1; i < text.size(); ++i)
		{
			const char c = text[i];

			if (inString && c == '\\')
				++i;
			else if (c == '"')
				inString = !inString;
			else if (!inString && c == ']')
				return i;
			else if (!inString && (c == '[' || c == '{'))
				return std::string::npos;
		}

		return std::string::npos;
	}

	std::string JsonToText(const Json& json)
	{
		// "replace": an invalid character in a name must not prevent saving
		const std::string text = json.dump(2, ' ', false, Json::error_handler_t::replace);

		// The library writes one element per line: put the simple lists back on one line
		std::string result;
		bool inString = false;
		size_t listEnd = 0; // inside a simple list until this position

		for (size_t i = 0; i < text.size(); ++i)
		{
			const char c = text[i];

			if (inString && c == '\\')
			{
				result += c;
				result += text[++i];
				continue;
			}
			if (c == '"')
				inString = !inString;

			if (!inString && c == '[')
			{
				const size_t end = FindSimpleListEnd(text, i);
				if (end != std::string::npos)
					listEnd = end;
			}

			if (!inString && i < listEnd && (c == '\n' || c == ' '))
				continue;

			result += c;
			if (!inString && i < listEnd && c == ',')
				result += ' ';
		}

		return result + "\n";
	}

	Json JsonFromText(const std::string& text)
	{
		return Json::parse(text, nullptr, true, true);
	}

	std::optional<std::string> ReadTextFile(const std::filesystem::path& path)
	{
		return ReadFile(path);
	}

	bool WriteTextFile(const std::filesystem::path& path, const std::string& text, std::string& error)
	{
		std::error_code code;
		std::filesystem::create_directories(path.parent_path(), code);

		std::filesystem::path temporary = path;
		temporary += ".tmp";

		std::ofstream stream(temporary, std::ios::binary);
		stream << text;
		stream.close();
		if (!stream)
		{
			error = "couldn't write the file";
			return false;
		}

		std::filesystem::rename(temporary, path, code);
		if (code)
		{
			error = code.message();
			return false;
		}

		return true;
	}
}
