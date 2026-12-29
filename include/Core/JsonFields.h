#pragma once

#include "Core/JsonFile.h"

#include <glm/glm.hpp>

#include <cmath>
#include <stdexcept>
#include <string>

// Small helpers to write and read the values of a json object
namespace Core
{
	inline float Round(float value)
	{
		const float rounded = std::round(value * 10000.f) / 10000.f;
		return rounded == 0.f ? 0.f : rounded; // no "-0.0"
	}

	// What must change in "from" to get "to". Apply it with from.merge_patch(patch).
	// A value that must disappear is null. Lists are replaced as a whole.
	inline Json MakePatch(const Json& from, const Json& to)
	{
		Json patch = Json::object();

		for (const auto& [key, value] : to.items())
		{
			const auto it = from.find(key);
			if (it == from.end())
				patch[key] = value;
			else if (it->is_object() && value.is_object())
			{
				const Json inner = MakePatch(*it, value);
				if (!inner.empty())
					patch[key] = inner;
			}
			else if (*it != value)
				patch[key] = value;
		}

		for (const auto& [key, value] : from.items())
		{
			if (!to.contains(key))
				patch[key] = nullptr;
		}

		return patch;
	}

	inline Json ToJson(const glm::vec3& value)
	{
		return Json::array({ Round(value.x), Round(value.y), Round(value.z) });
	}

	inline void Read(const Json& json, const char* key, glm::vec3& value)
	{
		const auto it = json.find(key);
		if (it == json.end())
			return;
		if (!it->is_array() || it->size() != 3)
			throw std::runtime_error(std::string("\"") + key + "\" must have 3 numbers");
		value = glm::vec3((*it)[0].get<float>(), (*it)[1].get<float>(), (*it)[2].get<float>());
	}

	// Keeps the default value when the key is missing
	template<class T>
	void Read(const Json& json, const char* key, T& value)
	{
		const auto it = json.find(key);
		if (it != json.end())
			it->get_to(value);
	}
}
