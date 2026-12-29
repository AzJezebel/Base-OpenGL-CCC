#include "UI/PrefabPanel.h"

#include "Resources/ObjectSerializer.h"
#include "Resources/PrefabLibrary.h"
#include "Resources/ResourcesManager.h"

#include <imgui.h>

#include <algorithm>

namespace UI
{
	void PrefabPanel::Open(const std::string& file)
	{
		m_requestedFile = file;
		m_visible = true;
		m_unfold = true;
	}

	void PrefabPanel::LoadWorkshop(Resources::Scene& workshop, const Core::Json* prefab, Resources::ResourcesManager& resources)
	{
		workshop = Resources::Scene();
		if (prefab != nullptr)
			Resources::ObjectSerializer::Read(*prefab, workshop, resources);
	}

	void PrefabPanel::Select(const std::string& file, Resources::ResourcesManager& resources)
	{
		m_shown = resources.GetPrefabs().Find(file);
		m_original = m_shown;
		m_file = m_shown ? file : "";
		LoadWorkshop(m_workshop, m_shown.get(), resources);
		LoadWorkshop(m_originalWorkshop, m_shown.get(), resources);
	}

	void PrefabPanel::Draw(Resources::Scene& scene, Resources::ResourcesManager& resources)
	{
		if (!m_visible)
			return;

		if (!m_requestedFile.empty())
		{
			Select(m_requestedFile, resources);
			m_requestedFile.clear();
		}

		ImGui::SetNextWindowPos({ 340.f, 62.f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize({ 340.f, 560.f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);
		if (m_unfold)
		{
			ImGui::SetNextWindowCollapsed(false);
			ImGui::SetNextWindowFocus();
			m_unfold = false;
		}

		if (ImGui::Begin("Prefabs", nullptr, ImGuiWindowFlags_NoNavInputs))
		{
			ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.6f);

			std::string clicked;
			if (ImGui::BeginCombo("Prefab", m_file.empty() ? "Choose..." : m_file.c_str()))
			{
				for (const Resources::PrefabLibrary::Prefab& prefab : resources.GetPrefabs().GetPrefabs())
				{
					if (prefab.m_json && ImGui::Selectable(prefab.m_file.c_str(), prefab.m_file == m_file))
						clicked = prefab.m_file;
				}
				ImGui::EndCombo();
			}
			if (!clicked.empty())
				Select(clicked, resources);

			if (!m_file.empty())
				DrawEditor(scene, resources);

			ImGui::PopItemWidth();
		}
		ImGui::End();
	}

	void PrefabPanel::DrawEditor(Resources::Scene& scene, Resources::ResourcesManager& resources)
	{
		Resources::PrefabLibrary& prefabs = resources.GetPrefabs();

		// Changed from somewhere else: "Apply" in the Scene panel, or the file itself
		const std::shared_ptr<const Core::Json> current = prefabs.Find(m_file);
		if (!current)
		{
			Select("", resources);
			return;
		}
		if (current != m_shown)
		{
			const bool changed = *current != *m_shown;
			m_shown = current;
			if (changed)
				LoadWorkshop(m_workshop, m_shown.get(), resources);
		}

		const auto count = std::count_if(scene.m_objects.begin(), scene.m_objects.end(),
			[this](const Resources::SceneObject& object) { return object.m_prefab.m_file == m_file; });
		ImGui::TextDisabled("%d in this level. Saved at each change.", static_cast<int>(count));

		m_editor.Draw(m_workshop, 0, resources, false, &m_originalWorkshop.m_objects[0]);

		const auto publish = [&](const Core::Json& json)
		{
			prefabs.Change(m_file, json);
			prefabs.UpdateObjects(scene, resources);
			m_shown = prefabs.Find(m_file);
			m_unsaved = true;
		};

		const Core::Json edited = Resources::ObjectSerializer::ToPrefabJson(m_workshop.m_objects[0]);
		if (edited != *m_shown)
			publish(edited);

		ImGui::Spacing();
		ImGui::BeginDisabled(*m_shown == *m_original);
		if (ImGui::Button("Undo the changes"))
		{
			publish(*m_original);
			LoadWorkshop(m_workshop, m_shown.get(), resources);
		}
		ImGui::EndDisabled();
		ImGui::SetItemTooltip("Back to how the prefab was when it was selected here.");

		// Not while a slider is moving
		if (m_unsaved && !ImGui::IsAnyItemActive())
		{
			prefabs.Save(m_file);
			m_unsaved = false;
		}
	}
}
