#include "UI/DebugPanel.h"

#include "Core/Paths.h"
#include "Input/InputManager.h"
#include "Physics/CharacterController.h"
#include "Resources/ObjectSerializer.h"
#include "UI/Crosshair.h"
#include "UI/RevertButton.h"

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <imgui_stdlib.h>

#include <string>

namespace UI
{
	// Distance between the camera and a new object
	static constexpr float PLACE_DISTANCE = 5.f;

	void DebugPanel::Draw(Resources::SceneManager& scenes, Resources::ResourcesManager& resources, LowRenderer::Camera& camera,
		const Input::InputManager& input, Export::GameExporter& exporter, bool& wireframe, bool editing)
	{
		if (!m_visible)
			return;

		Resources::Scene& scene = scenes.GetCurrent();
		const Resources::Scene& saved = scenes.GetSaved();

		ImGui::SetNextWindowPos({ 10.f, 10.f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize({ 320.f, 560.f }, ImGuiCond_FirstUseEver);

		if (ImGui::Begin("Scene", nullptr, ImGuiWindowFlags_NoNavInputs))
		{
			ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.55f);

			ImGui::Text("%.0f FPS", static_cast<double>(ImGui::GetIO().Framerate));
			ImGui::SameLine();
			ImGui::TextDisabled("| %s hides the panels", input.GetLabel(Input::Action::TOGGLE_PANELS).c_str());

			m_scenesPanel.Draw(scenes, input, editing);
			m_exportPanel.Draw(scenes, exporter);
			DrawLevelSettings(scene, saved, camera);
			if (ImGui::CollapsingHeader("Crosshair"))
			{
				ImGui::PushID("Crosshair"); // the light also has a color
				DrawCrosshairEditor(scene.m_settings.m_crosshair, saved.m_settings.m_crosshair);
				ImGui::PopID();
			}
			ImGui::SeparatorText("Objects");
			DrawAddMenu(scene, resources, camera.GetPosition() + camera.GetFront() * PLACE_DISTANCE);
			DrawObjects(scene);
			DrawSelectedObject(scene, saved, resources);
			DrawPrefabStatus(resources.GetPrefabs());
			DrawLight(scene, saved);
			DrawView(scene, saved, camera, input, wireframe);

			ImGui::SeparatorText("Shaders");
			if (ImGui::Button(("Reload shaders (" + input.GetLabel(Input::Action::RELOAD_SHADERS) + ")###reload").c_str()))
				resources.ReloadShaders();

			ImGui::PopItemWidth();
		}
		ImGui::End();
	}

	void DebugPanel::DrawLevelSettings(Resources::Scene& scene, const Resources::Scene& saved, const LowRenderer::Camera& camera)
	{
		if (!ImGui::CollapsingHeader("Level settings"))
			return;

		const Reverter<Resources::Scene> revert(scene, &saved);
		ImGui::InputText("Title", &scene.m_name);
		revert(&Resources::Scene::m_name);
		ImGui::DragFloat3("Spawn", glm::value_ptr(scene.m_spawnPosition), 0.05f);
		revert(&Resources::Scene::m_spawnPosition);
		ImGui::DragFloat("Spawn yaw", &scene.m_spawnYaw, 1.f);
		revert(&Resources::Scene::m_spawnYaw);
		if (ImGui::Button("Spawn at the camera"))
		{
			scene.m_spawnPosition = camera.GetPosition() - glm::vec3(0.f, Physics::CharacterController::STAND_EYE, 0.f);
			scene.m_spawnYaw = camera.GetYaw();
		}
		ImGui::DragFloat("Kill height", &scene.m_killHeight, 0.5f);
		ImGui::SetItemTooltip("Falling below this height respawns the player.");
		revert(&Resources::Scene::m_killHeight);
	}

	void DebugPanel::DrawAddMenu(Resources::Scene& scene, Resources::ResourcesManager& resources, const glm::vec3& position)
	{
		Resources::PrefabLibrary& prefabs = resources.GetPrefabs();

		if (ImGui::Button("Add object..."))
		{
			m_modelFiles = Resources::ResourcesManager::FindModels();
			prefabs.Refresh(resources);
			prefabs.UpdateObjects(scene, resources); // a file can have been changed by hand
			ImGui::OpenPopup("AddObject");
		}

		if (!ImGui::BeginPopup("AddObject"))
			return;

		const size_t countBefore = scene.m_objects.size();

		const auto addShape = [&](const char* name, const char* model)
		{
			if (ImGui::MenuItem(name))
				scene.Add(resources, name, model).m_transform.m_position = position;
		};

		ImGui::SeparatorText("Shapes");
		addShape("Cube", "cube");
		addShape("Sphere", "sphere");
		addShape("Plane", "plane");

		ImGui::SeparatorText("Prefabs");
		for (const Resources::PrefabLibrary::Prefab& prefab : prefabs.GetPrefabs())
		{
			ImGui::PushID(prefab.m_file.c_str()); // two prefabs can have the same label
			if (ImGui::MenuItem(prefab.m_label.c_str(), nullptr, false, prefab.m_error.empty()))
				prefabs.Create(prefab.m_file, scene, resources, position);
			if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
				ImGui::SetTooltip("%s.json%s%s", prefab.m_file.c_str(), prefab.m_error.empty() ? "" : ": ", prefab.m_error.c_str());
			ImGui::PopID();
		}

		ImGui::SeparatorText("resources/models");
		for (const std::string& file : m_modelFiles)
		{
			if (ImGui::MenuItem(file.substr(file.find('/') + 1).c_str()))
				scene.AddModelFile(resources, Core::GetResourcesDir() / std::filesystem::u8path(file), position);
		}
		ImGui::TextDisabled("or drop a file on the window");

		if (scene.m_objects.size() > countBefore)
			m_selected = static_cast<int>(scene.m_objects.size()) - 1;

		ImGui::EndPopup();
	}

	void DebugPanel::DrawObjects(Resources::Scene& scene)
	{
		ImGui::BeginChild("ObjectList", { 0.f, 170.f }, ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeY);
		for (int i = 0; i < static_cast<int>(scene.m_objects.size()); ++i)
		{
			Resources::SceneObject& object = scene.m_objects[static_cast<size_t>(i)];

			ImGui::PushID(i); // several objects can have the same name
			ImGui::Checkbox("##visible", &object.m_visible);
			ImGui::SameLine();
			const std::string label = object.m_id.empty() ? object.m_name : object.m_name + " (" + object.m_id + ")";
			if (ImGui::Selectable((label + "##object").c_str(), m_selected == i))
				m_selected = i;
			ImGui::PopID();
		}
		ImGui::EndChild();
	}

	void DebugPanel::DrawSelectedObject(Resources::Scene& scene, const Resources::Scene& saved, Resources::ResourcesManager& resources)
	{
		if (m_selected < 0 || m_selected >= static_cast<int>(scene.m_objects.size()))
			return;

		const size_t index = static_cast<size_t>(m_selected);

		ImGui::PushID("Selected");
		ImGui::Spacing();
		DrawPrefabLink(scene.m_objects[index], resources);
		m_editor.Draw(scene, index, resources, true, saved.FindByHandle(scene.m_objects[index].m_handle));
		DrawSaveAsPrefab(scene.m_objects[index], scene, resources);

		// Last, because they change the list
		ImGui::SameLine();
		if (ImGui::Button("Duplicate"))
		{
			scene.Duplicate(index);
			m_selected = static_cast<int>(scene.m_objects.size()) - 1;
		}
		ImGui::SameLine();
		if (ImGui::Button("Delete"))
		{
			scene.Remove(index);
			m_selected = -1;
		}
		ImGui::PopID();
	}

	// The values that are different from the prefab, for example "scale, collectible.value"
	static std::string ListChanges(const Core::Json& changes, const std::string& prefix = "")
	{
		std::string list;
		for (const auto& [key, value] : changes.items())
		{
			if (prefix.empty() && (key == "prefab" || key == "id" || key == "position"))
				continue;
			if (!list.empty())
				list += ", ";
			list += value.is_object() && !value.empty() ? ListChanges(value, prefix + key + ".") : prefix + key;
		}
		return list;
	}

	void DebugPanel::DrawPrefabLink(Resources::SceneObject& object, Resources::ResourcesManager& resources)
	{
		Resources::PrefabLibrary& prefabs = resources.GetPrefabs();

		if (object.m_prefab.m_file.empty())
		{
			if (ImGui::BeginCombo("Prefab", "Not linked"))
			{
				for (const Resources::PrefabLibrary::Prefab& prefab : prefabs.GetPrefabs())
				{
					if (prefab.m_json && ImGui::Selectable(prefab.m_file.c_str()))
						prefabs.Link(object, prefab.m_file);
				}
				ImGui::EndCombo();
			}
			ImGui::SetItemTooltip("Links this object to a prefab. It does not change now,\nbut follows the next changes of the prefab.");
			return;
		}

		const bool exists = prefabs.Find(object.m_prefab.m_file) != nullptr;
		ImGui::Text("Prefab: %s%s", object.m_prefab.m_file.c_str(), exists ? "" : " (missing)");
		const std::string changes = ListChanges(Resources::ObjectSerializer::ToLinkedJson(object));
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
		ImGui::TextWrapped("%s", changes.empty() ? "No change on this object" : ("Changed here: " + changes).c_str());
		ImGui::PopStyleColor();

		if (ImGui::Button("Edit prefab"))
			m_prefabToEdit = object.m_prefab.m_file;
		ImGui::SetItemTooltip("Changes every object that comes from it.");
		ImGui::SameLine();
		ImGui::BeginDisabled(changes.empty());
		if (ImGui::Button("Apply"))
			m_applyToPrefab = true;
		ImGui::SetItemTooltip("Puts the changes of this object in the prefab, and so in all the others.");
		ImGui::SameLine();
		if (ImGui::Button("Revert"))
			prefabs.Revert(object, resources);
		ImGui::SetItemTooltip("Forgets the changes of this object, except its place.");
		ImGui::EndDisabled();
		ImGui::SameLine();
		if (ImGui::Button("Unlink"))
			prefabs.Unlink(object);
		ImGui::SetItemTooltip("Keeps the object as it is, and stops following the prefab.");
	}

	void DebugPanel::DrawSaveAsPrefab(Resources::SceneObject& object, Resources::Scene& scene, Resources::ResourcesManager& resources)
	{
		Resources::PrefabLibrary& prefabs = resources.GetPrefabs();

		if (m_applyToPrefab)
		{
			m_applyToPrefab = false;
			if (prefabs.ApplyToPrefab(object))
				prefabs.UpdateObjects(scene, resources);
		}

		if (ImGui::Button("Save as prefab..."))
		{
			m_prefabName = object.m_name;
			ImGui::OpenPopup("SavePrefab");
		}

		if (!ImGui::BeginPopup("SavePrefab"))
			return;

		if (ImGui::IsWindowAppearing())
			ImGui::SetKeyboardFocusHere();
		const bool enter = ImGui::InputText(".json", &m_prefabName, ImGuiInputTextFlags_EnterReturnsTrue);

		const bool replaces = prefabs.Exists(m_prefabName);
		if (replaces)
			ImGui::TextColored({ 1.f, 0.65f, 0.3f, 1.f }, "This prefab already exists");
		if ((ImGui::Button(replaces ? "Replace###save" : "Save###save") || enter) && prefabs.SaveAs(object, m_prefabName))
		{
			prefabs.UpdateObjects(scene, resources);
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}

	void DebugPanel::DrawPrefabStatus(const Resources::PrefabLibrary& prefabs)
	{
		if (prefabs.GetStatus().empty())
			return;

		const ImVec4 color = prefabs.IsStatusError() ? ImVec4(1.f, 0.45f, 0.4f, 1.f) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
		ImGui::PushStyleColor(ImGuiCol_Text, color);
		ImGui::TextWrapped("%s", prefabs.GetStatus().c_str());
		ImGui::PopStyleColor();
	}

	void DebugPanel::DrawLight(Resources::Scene& scene, const Resources::Scene& saved)
	{
		ImGui::SeparatorText("Light");

		ImGui::PushID("Light");
		LowRenderer::Light& light = scene.m_light;
		const Reverter<LowRenderer::Light> revert(light, &saved.m_light);
		ImGui::SliderFloat3("Direction", glm::value_ptr(light.m_direction), -1.f, 1.f);
		revert(&LowRenderer::Light::m_direction);
		ImGui::ColorEdit3("Color", glm::value_ptr(light.m_color));
		revert(&LowRenderer::Light::m_color);
		ImGui::SliderFloat("Ambient", &light.m_ambient, 0.f, 1.f);
		revert(&LowRenderer::Light::m_ambient);
		ImGui::SliderFloat("Diffuse", &light.m_diffuse, 0.f, 2.f);
		revert(&LowRenderer::Light::m_diffuse);
		ImGui::SliderFloat("Specular", &light.m_specular, 0.f, 2.f);
		revert(&LowRenderer::Light::m_specular);
		ImGui::PopID();
	}

	void DebugPanel::DrawView(Resources::Scene& scene, const Resources::Scene& saved, LowRenderer::Camera& camera, const Input::InputManager& input, bool& wireframe)
	{
		ImGui::SeparatorText("View");

		ImGui::SliderFloat("Fly speed", &camera.m_speed, 0.5f, 20.f);
		ImGui::ColorEdit3("Background", glm::value_ptr(scene.m_backgroundColor));
		DrawRevert(scene.m_backgroundColor, saved.m_backgroundColor);
		ImGui::Checkbox(("Wireframe (" + input.GetLabel(Input::Action::TOGGLE_WIREFRAME) + ")###wireframe").c_str(), &wireframe);
	}
}
