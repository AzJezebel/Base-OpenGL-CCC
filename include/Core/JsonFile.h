#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace Core
{
	// Keeps the order of the keys, and writes floats as 0.4 instead of 0.4000000059604645
	using Json = nlohmann::basic_json<nlohmann::ordered_map, std::vector, std::string, bool, std::int64_t, std::uint64_t, float>;

	// Readable text, with simple lists such as [1, 2, 3] on one line
	std::string JsonToText(const Json& json);

	// Throws std::exception if the text is not valid. Accepts // comments.
	Json JsonFromText(const std::string& text);

	std::optional<std::string> ReadTextFile(const std::filesystem::path& path); // empty if it cannot be read

	// Writes next to the file, then replaces it: a crash or a full disk cannot destroy the old version.
	// On failure, "error" says why.
	bool WriteTextFile(const std::filesystem::path& path, const std::string& text, std::string& error);
}
