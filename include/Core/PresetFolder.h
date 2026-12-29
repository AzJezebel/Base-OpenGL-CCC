#pragma once

#include "Core/JsonFile.h"

#include <filesystem>
#include <string>
#include <vector>

namespace Core
{
	// Values with a name, one file each. A preset only changes when it is
	// saved again. Any preset file copied into the folder is found too.
	struct Preset
	{
		std::string m_name;
		Json m_values;
	};

	class PresetFolder
	{
	public:
		explicit PresetFolder(const std::filesystem::path& folder) : m_folder(folder) {}

		void Refresh(); // reads the files again
		const std::vector<Preset>& GetPresets() const { return m_presets; }
		const std::filesystem::path& GetFolder() const { return m_folder; }

		bool Save(const std::string& name, const Json& values); // replaces the one with the same name
		bool Exists(const std::string& name) const; // the file, even if it cannot be read
		void Delete(const std::string& name);

		const std::string& GetStatus() const { return m_status; } // last result, for the panel
		bool IsStatusError() const { return m_statusIsError; }
		void SetStatus(const std::string& status, bool isError);

	private:
		std::filesystem::path GetPath(const std::string& name) const;

		std::filesystem::path m_folder;
		std::vector<Preset> m_presets;
		std::string m_status;
		bool m_statusIsError = false;
	};
}
