#include "Core/PresetFolder.h"

#include "Core/Paths.h"

#include <algorithm>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace Core
{
	namespace fs = std::filesystem;

	fs::path PresetFolder::GetPath(const std::string& name) const
	{
		return m_folder / fs::u8path(name + ".json");
	}

	void PresetFolder::SetStatus(const std::string& status, bool isError)
	{
		m_status = status;
		m_statusIsError = isError;
		(isError ? std::cerr : std::cout) << "[Preset] " << status << std::endl;
	}

	void PresetFolder::Refresh()
	{
		m_presets.clear();

		std::error_code code;
		for (const auto& entry : fs::directory_iterator(m_folder, code))
		{
			if (entry.path().extension() != ".json")
				continue;

			const std::string name = entry.path().stem().u8string();
			try
			{
				const std::optional<std::string> text = ReadTextFile(entry.path());
				if (!text)
					throw std::runtime_error("the file cannot be read");
				const Json values = JsonFromText(*text);
				if (!values.is_object())
					throw std::runtime_error("the file must start with {");
				m_presets.push_back({ name, values });
			}
			catch (const std::exception& error)
			{
				SetStatus(name + ".json: " + error.what(), true);
			}
		}
		std::sort(m_presets.begin(), m_presets.end(), [](const Preset& a, const Preset& b) { return a.m_name < b.m_name; });
	}

	bool PresetFolder::Save(const std::string& name, const Json& values)
	{
		if (!IsValidFileName(name))
		{
			SetStatus(std::string("Choose a name ") + FILE_NAME_RULE, true);
			return false;
		}

		std::string error;
		if (!WriteTextFile(GetPath(name), JsonToText(values), error))
		{
			SetStatus("Couldn't save " + name + ".json: " + error, true);
			return false;
		}

		Refresh();
		SetStatus("Saved \"" + name + "\"", false);
		return true;
	}

	bool PresetFolder::Exists(const std::string& name) const
	{
		std::error_code code;
		return IsValidFileName(name) && fs::exists(GetPath(name), code);
	}

	void PresetFolder::Delete(const std::string& name)
	{
		std::error_code code;
		fs::remove(GetPath(name), code);
		Refresh();
		if (code)
			SetStatus("Couldn't delete " + name + ".json: " + code.message(), true);
		else
			SetStatus("Deleted \"" + name + "\"", false);
	}
}
