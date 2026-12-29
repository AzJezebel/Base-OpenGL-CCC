#include "UI/PresetMenu.h"

#include "Core/Platform.h"
#include "UI/ValueClipboard.h"

#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>
#include <exception>
#include <utility>

namespace UI
{
	// True if each value of the preset is the same in "current", which can have others
	static bool IsApplied(const Core::Json& preset, const Core::Json& current)
	{
		if (!preset.is_object())
			return preset == current;
		if (!current.is_object())
			return false;

		for (const auto& [key, value] : preset.items())
		{
			const auto it = current.find(key);
			if (it == current.end() || !IsApplied(value, *it))
				return false;
		}
		return true;
	}

	PresetMenu::PresetMenu(const std::string& label, const std::string& tooltip, const std::filesystem::path& folder, const std::vector<Core::Preset>& builtIn)
		: m_label(label), m_tooltip(tooltip), m_folder(folder), m_builtIn(builtIn)
	{
	}

	std::optional<Core::Json> PresetMenu::Draw(const std::function<Core::Json()>& getCurrent)
	{
		std::optional<Core::Json> chosen;
		ImGui::PushID(m_label.c_str());

		if (!m_isRead)
		{
			m_folder.Refresh();
			m_isRead = true;
		}

		if (ImGui::GetTime() >= m_nextCheck)
		{
			m_nextCheck = ImGui::GetTime() + 0.25;
			m_isChanged = false;
			bool found = false;
			const Core::Json current = getCurrent();
			for (const std::vector<Core::Preset>* presets : { &m_folder.GetPresets(), &std::as_const(m_builtIn) })
			{
				for (const Core::Preset& preset : *presets)
				{
					// Once a preset is used, only the user changes to another one: "Save" must never write in the wrong one
					if (found || (!m_used.empty() && preset.m_name != m_used))
						continue;
					const bool isApplied = !preset.m_values.empty() && IsApplied(preset.m_values, current);
					found = isApplied || !m_used.empty();
					m_isChanged = !isApplied;
					if (isApplied)
						m_used = preset.m_name;
				}
			}
			if (!found)
				m_used.clear(); // its file was removed
		}

		const std::string shown = m_used.empty() ? "(not saved)" : m_used + (m_isChanged ? " (changed)" : "");
		if (ImGui::BeginCombo(m_label.c_str(), shown.c_str(), ImGuiComboFlags_HeightLarge))
		{
			if (ImGui::IsWindowAppearing())
				m_folder.Refresh(); // files can have been added by hand

			const auto addPreset = [&](const Core::Preset& preset)
			{
				if (ImGui::Selectable(preset.m_name.c_str(), preset.m_name == m_used))
				{
					chosen = preset.m_values;
					m_used = preset.m_name;
					m_nextCheck = 0.0;
				}
			};
			for (const Core::Preset& preset : m_builtIn)
				addPreset(preset);

			ImGui::SeparatorText("Yours");
			for (const Core::Preset& preset : m_folder.GetPresets())
				addPreset(preset);
			if (m_folder.GetPresets().empty())
				ImGui::TextDisabled("Nothing yet");
			ImGui::EndCombo();
		}
		ImGui::SetItemTooltip("%s", m_tooltip.c_str());

		const Core::Json current = getCurrent();
		const bool isOwn = IsOwn(m_used);
		ImGui::BeginDisabled(!isOwn || !m_isChanged);
		if (ImGui::Button("Save"))
			Save(m_used, current);
		ImGui::EndDisabled();
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled))
		{
			if (!isOwn)
				ImGui::SetTooltip("Choose one of your presets first, or use \"Save as...\".");
			else if (m_isChanged)
				ImGui::SetTooltip("Puts the values of now in \"%s\".\nTo forget them, choose it again in the list.", m_used.c_str());
			else
				ImGui::SetTooltip("\"%s\" already has these values.", m_used.c_str());
		}
		ImGui::SameLine();
		if (ImGui::Button("Save as..."))
		{
			m_newName = isOwn ? m_used : "";
			ImGui::OpenPopup("SavePreset");
		}
		ImGui::SetItemTooltip("Keeps the values of now under a name, a new one or one of yours.");
		ImGui::SameLine();

		ImGui::BeginDisabled(!isOwn);
		if (ImGui::Button("Delete"))
		{
			m_toDelete = m_used;
			ImGui::OpenPopup("DeletePreset");
		}
		ImGui::EndDisabled();
		ImGui::SetItemTooltip("Deletes the preset, not the values of the level.");
		ImGui::SameLine();

		if (ImGui::Button("Folder"))
		{
			std::error_code error;
			std::filesystem::create_directories(m_folder.GetFolder(), error);
			Core::Platform::OpenFolder(m_folder.GetFolder());
		}
		ImGui::SetItemTooltip("One file for each preset: copy one from here to share it,\nor put one here to use it.");

		DrawCopyButton(m_label, current);
		ImGui::SameLine();
		if (const std::optional<Core::Json> pasted = DrawPasteButton(m_label, m_label))
		{
			chosen = pasted;
			m_nextCheck = 0.0;
		}

		DrawSavePopup(current);
		DrawDeletePopup();

		if (!m_folder.GetStatus().empty())
		{
			const ImVec4 color = m_folder.IsStatusError() ? ImVec4(1.f, 0.45f, 0.4f, 1.f) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
			ImGui::PushStyleColor(ImGuiCol_Text, color);
			ImGui::TextWrapped("%s", m_folder.GetStatus().c_str());
			ImGui::PopStyleColor();
		}

		ImGui::PopID();
		return chosen;
	}

	bool PresetMenu::IsOwn(const std::string& name) const
	{
		const std::vector<Core::Preset>& presets = m_folder.GetPresets();
		return std::any_of(presets.begin(), presets.end(), [&name](const Core::Preset& preset) { return preset.m_name == name; });
	}

	void PresetMenu::Save(const std::string& name, const Core::Json& current)
	{
		if (!m_folder.Save(name, current))
			return;
		m_used = name;
		m_nextCheck = 0.0;
	}

	void PresetMenu::Apply(const std::function<void()>& read)
	{
		try
		{
			read();
		}
		catch (const std::exception& error)
		{
			m_folder.SetStatus(std::string("This preset cannot be used: ") + error.what(), true);
		}
	}

	void PresetMenu::DrawSavePopup(const Core::Json& current)
	{
		if (!ImGui::BeginPopup("SavePreset"))
			return;

		if (ImGui::IsWindowAppearing())
			ImGui::SetKeyboardFocusHere();
		const bool enter = ImGui::InputText("Name", &m_newName, ImGuiInputTextFlags_EnterReturnsTrue);

		const bool replaces = m_folder.Exists(m_newName);
		if (replaces)
			ImGui::TextColored({ 1.f, 0.65f, 0.3f, 1.f }, "This preset already exists");
		if (ImGui::Button(replaces ? "Replace###save" : "Save###save") || enter)
		{
			Save(m_newName, current);
			if (!m_folder.IsStatusError())
				ImGui::CloseCurrentPopup();
		}

		if (!m_folder.GetPresets().empty())
			ImGui::SeparatorText("Or replace");
		for (const Core::Preset& preset : m_folder.GetPresets())
		{
			if (ImGui::Selectable(preset.m_name.c_str(), preset.m_name == m_newName, ImGuiSelectableFlags_NoAutoClosePopups))
				m_newName = preset.m_name;
		}
		ImGui::EndPopup();
	}

	void PresetMenu::DrawDeletePopup()
	{
		if (!ImGui::BeginPopup("DeletePreset"))
			return;

		ImGui::Text("Delete \"%s\"? Its file is removed.", m_toDelete.c_str());
		if (ImGui::Button("Delete"))
		{
			m_folder.Delete(m_toDelete);
			m_used.clear();
			m_nextCheck = 0.0;
			ImGui::CloseCurrentPopup();
		}
		ImGui::SameLine();
		if (ImGui::Button("Cancel"))
			ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
	}
}
