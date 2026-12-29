#include "UI/ScenesPanel.h"

#include "Input/InputManager.h"

#include <imgui.h>
#include <imgui_stdlib.h>

namespace UI
{
	void ScenesPanel::Draw(Resources::SceneManager& scenes, const Input::InputManager& input, bool editing)
	{
		ImGui::SeparatorText("Level");

		if (ImGui::GetTime() >= m_nextCheck)
		{
			m_unsaved = scenes.HasUnsavedChanges();
			m_nextCheck = ImGui::GetTime() + 0.25;
		}
		const std::string current = scenes.GetCurrentFile() + (m_unsaved ? " *" : "");

		ImGui::SetNextItemWidth(-1.f);
		if (ImGui::BeginCombo("##scenes", current.c_str()))
		{
			if (ImGui::IsWindowAppearing())
				scenes.RefreshFiles();

			for (const std::string& file : scenes.GetFiles())
			{
				if (ImGui::Selectable(file.c_str(), file == scenes.GetCurrentFile()))
				{
					m_sceneToLoad = file;
					m_pending = Pending::LOAD;
				}
			}
			ImGui::EndCombo();
		}

		ImGui::BeginDisabled(!m_unsaved);
		if (ImGui::Button("Save"))
			scenes.Save();
		ImGui::EndDisabled();
		ImGui::SetItemTooltip("%s in the editor", input.GetLabel(Input::Action::SAVE_SCENE).c_str());

		ImGui::SameLine();
		if (ImGui::Button("Save as"))
		{
			m_newName = scenes.GetCurrentFile() + "_copy";
			m_askName = true;
			m_withPlayData = true;
			m_nameIsForSaveAs = true;
		}

		ImGui::SameLine();
		if (ImGui::Button("New"))
			m_pending = Pending::NEW_SCENE;

		ImGui::SameLine();
		if (ImGui::Button("Reload"))
		{
			m_sceneToLoad = scenes.GetCurrentFile();
			m_pending = Pending::LOAD;
		}

		ImGui::SetItemTooltip("Reads the file again, for example after editing it by hand");

		ImGui::SameLine();
		if (ImGui::Button("Delete"))
		{
			m_sceneToDelete = scenes.GetCurrentFile();
			m_withPlayData = true;
		}
		ImGui::SetItemTooltip("Deletes this level, after a confirmation.");

		// The game keeps them in memory while it runs
		if (editing && scenes.HasPlayData(scenes.GetCurrentFile()))
		{
			if (ImGui::Button("Clear pictures and titles..."))
				m_askClear = true;
			ImGui::SetItemTooltip("What you made while playing this level: pictures, titles, names, textures,\nadded blocks and height of the frames. The level itself does not change.");
		}

		if (!scenes.GetStatus().empty())
		{
			const ImVec4 color = scenes.IsStatusError() ? ImVec4(1.f, 0.45f, 0.4f, 1.f) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
			ImGui::PushStyleColor(ImGuiCol_Text, color);
			ImGui::TextWrapped("%s", scenes.GetStatus().c_str());
			ImGui::PopStyleColor();
		}
	}

	bool ScenesPanel::DrawPopups(Resources::SceneManager& scenes)
	{
		m_popupOpen = false;
		const bool canQuit = DrawUnsavedPopup(scenes);
		DrawNamePopup(scenes);
		DrawDeletePopup(scenes);
		DrawClearPopup(scenes);
		return canQuit;
	}

	bool ScenesPanel::DrawUnsavedPopup(Resources::SceneManager& scenes)
	{
		if (m_pending == Pending::NONE)
			return false;

		bool proceed = !scenes.HasUnsavedChanges();

		if (!proceed)
		{
			const char* title = "Unsaved changes";
			m_popupOpen = true;
			if (!ImGui::IsPopupOpen(title))
				ImGui::OpenPopup(title);

			ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, { 0.5f, 0.5f });
			if (ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				ImGui::Text("\"%s\" has changes that are not saved.", scenes.GetCurrentFile().c_str());
				if (scenes.IsStatusError())
					ImGui::TextUnformatted(scenes.GetStatus().c_str());

				if (ImGui::Button("Save"))
					proceed = scenes.Save();
				ImGui::SameLine();
				if (ImGui::Button("Don't save"))
					proceed = true;
				ImGui::SameLine();
				const bool cancelled = ImGui::Button("Cancel");

				if (cancelled)
					m_pending = Pending::NONE;
				if (proceed || cancelled)
					ImGui::CloseCurrentPopup();
				ImGui::EndPopup();
			}
		}

		if (!proceed)
			return false;

		const Pending action = m_pending;
		m_pending = Pending::NONE;

		switch (action)
		{
		case Pending::LOAD:
			scenes.RequestLoad(m_sceneToLoad);
			break;
		case Pending::NEW_SCENE:
			m_newName = "new_level";
			m_askName = true;
			m_withPlayData = true;
			m_nameIsForSaveAs = false;
			break;
		case Pending::QUIT:
			return true;
		case Pending::NONE:
			break;
		}
		return false;
	}

	void ScenesPanel::DrawNamePopup(Resources::SceneManager& scenes)
	{
		if (!m_askName)
			return;

		const char* title = m_nameIsForSaveAs ? "Save as" : "New scene";
		m_popupOpen = true;
		if (!ImGui::IsPopupOpen(title))
			ImGui::OpenPopup(title);

		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, { 0.5f, 0.5f });
		if (ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
		{
			if (ImGui::IsWindowAppearing())
				ImGui::SetKeyboardFocusHere();
			const bool enter = ImGui::InputText(".json", &m_newName, ImGuiInputTextFlags_EnterReturnsTrue);

			if (scenes.IsStatusError())
				ImGui::TextUnformatted(scenes.GetStatus().c_str());

			// Left by a level that does not exist anymore: it would come back in the new one
			const bool hasOldData = scenes.HasPlayData(m_newName) && !scenes.Exists(m_newName);
			if (hasOldData)
			{
				ImGui::TextUnformatted("An old level had this name. Its pictures and titles are still in saves/.");
				ImGui::Checkbox("Start without them", &m_withPlayData);
			}

			bool done = false;
			if (ImGui::Button(m_nameIsForSaveAs ? "Save" : "Create") || enter)
				done = m_nameIsForSaveAs ? scenes.SaveAs(m_newName) : scenes.CreateNew(m_newName);
			if (done && hasOldData && m_withPlayData)
				scenes.ClearPlayData(m_newName);
			ImGui::SameLine();
			if (ImGui::Button("Cancel"))
				done = true;

			if (done)
			{
				m_askName = false;
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
	}

	void ScenesPanel::DrawDeletePopup(Resources::SceneManager& scenes)
	{
		if (m_sceneToDelete.empty())
			return;

		const char* title = "Delete a level";
		m_popupOpen = true;
		if (!ImGui::IsPopupOpen(title))
			ImGui::OpenPopup(title);

		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, { 0.5f, 0.5f });
		if (ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
		{
			ImGui::Text("Delete \"%s\"?", m_sceneToDelete.c_str());
			ImGui::TextDisabled("Its file goes to the recycle bin. The prefabs and the textures stay.");
			if (scenes.HasPlayData(m_sceneToDelete))
				ImGui::Checkbox("Also what I made while playing it (pictures, titles, added blocks...)", &m_withPlayData);
			if (scenes.IsStatusError())
				ImGui::TextUnformatted(scenes.GetStatus().c_str());

			const bool done = ImGui::Button("Delete") && scenes.Delete(m_sceneToDelete, m_withPlayData);
			ImGui::SameLine();
			if (ImGui::Button("Cancel") || done)
			{
				m_sceneToDelete.clear();
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
	}

	void ScenesPanel::DrawClearPopup(Resources::SceneManager& scenes)
	{
		if (!m_askClear)
			return;

		const char* title = "Clear pictures and titles";
		m_popupOpen = true;
		if (!ImGui::IsPopupOpen(title))
			ImGui::OpenPopup(title);

		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, { 0.5f, 0.5f });
		if (ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
		{
			ImGui::Text("Start \"%s\" again as new?", scenes.GetCurrentFile().c_str());
			ImGui::TextDisabled("Its pictures, titles, names, textures and added blocks go to the recycle bin.\nThe level itself does not change.");
			if (scenes.IsStatusError())
				ImGui::TextUnformatted(scenes.GetStatus().c_str());

			const bool done = ImGui::Button("Clear") && scenes.ClearPlayData(scenes.GetCurrentFile());
			ImGui::SameLine();
			if (ImGui::Button("Cancel") || done)
			{
				m_askClear = false;
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
	}
}
