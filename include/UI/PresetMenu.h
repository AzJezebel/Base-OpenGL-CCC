#pragma once

#include "Core/PresetFolder.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace UI
{
	// List of presets, with buttons to save the current values
	class PresetMenu
	{
	public:
		// "builtIn" are the ones of the program. They can contain only some of the values.
		PresetMenu(const std::string& label, const std::string& tooltip, const std::filesystem::path& folder, const std::vector<Core::Preset>& builtIn);

		// Returns the values of a preset when the user chooses it
		std::optional<Core::Json> Draw(const std::function<Core::Json()>& getCurrent);

		// Another level: its values do not come from the preset that was used
		void Forget() { m_used.clear(); m_nextCheck = 0.0; }

		// Runs the function that reads the values. If it throws, the panel shows the error.
		void Apply(const std::function<void()>& read);

	private:
		bool IsOwn(const std::string& name) const; // not one of the program
		void Save(const std::string& name, const Core::Json& current);
		void DrawSavePopup(const Core::Json& current);
		void DrawDeletePopup();

		std::string m_label;
		std::string m_tooltip;
		Core::PresetFolder m_folder;
		std::vector<Core::Preset> m_builtIn;
		std::string m_used;       // preset the values of now come from, empty: none
		bool m_isChanged = false; // the values are not exactly the ones of m_used anymore
		double m_nextCheck = 0.0;
		std::string m_newName;
		std::string m_toDelete;
		bool m_isRead = false;
	};
}
