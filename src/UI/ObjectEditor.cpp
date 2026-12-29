#include "UI/ObjectEditor.h"

#include "Resources/ResourcesManager.h"
#include "Resources/Scene.h"
#include "UI/BehaviourEditor.h"
#include "UI/RevertButton.h"

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <imgui_stdlib.h>

namespace UI
{
	// List of files. Returns true if "value" changed.
	static bool DrawFileList(const char* label, std::string& value, std::vector<std::string>& files,
		std::vector<std::string> (*findFiles)(), const std::vector<std::string>& firstChoices)
	{
		if (!ImGui::BeginCombo(label, value.empty() ? "(none)" : value.c_str()))
			return false;

		if (ImGui::IsWindowAppearing())
			files = findFiles();

		bool changed = false;
		const auto addChoice = [&](const std::string& choice)
		{
			if (ImGui::Selectable(choice.empty() ? "(none)" : choice.c_str(), choice == value) && choice != value)
			{
				value = choice;
				changed = true;
			}
		};
		for (const std::string& choice : firstChoices)
			addChoice(choice);
		for (const std::string& file : files)
			addChoice(file);

		ImGui::EndCombo();
		return changed;
	}

	void ObjectEditor::Draw(Resources::Scene& scene, size_t index, Resources::ResourcesManager& resources, bool withPosition,
		const Resources::SceneObject* saved)
	{
		Resources::SceneObject& object = scene.m_objects[index];
		Physics::Transform& transform = object.m_transform;
		using Object = Resources::SceneObject;
		using Transform = Physics::Transform;
		const Reverter<Object> revert(object, saved);
		const Reverter<Transform> revertTransform(transform, saved != nullptr ? &saved->m_transform : nullptr);

		ImGui::InputText("Name", &object.m_name);
		revert(&Object::m_name);

		// The id changes when the field is left, not at each letter
		if (m_editedHandle != object.m_handle)
		{
			m_editedHandle = object.m_handle;
			m_idText = object.m_id;
		}
		ImGui::InputText("Id", &m_idText);
		ImGui::SetItemTooltip("Needed to be the target of a button, or to keep an image of the player.");
		if (ImGui::IsItemDeactivatedAfterEdit())
			scene.RenameId(index, m_idText);
		const bool isTyping = ImGui::IsItemActive();
		if (saved != nullptr && object.m_id != saved->m_id && DrawRevertButton(GetValueText(saved->m_id)))
			scene.RenameId(index, saved->m_id);
		if (!isTyping)
			m_idText = object.m_id;

		if (withPosition)
		{
			ImGui::DragFloat3("Position", glm::value_ptr(transform.m_position), 0.05f);
			revertTransform(&Transform::m_position);
		}
		ImGui::DragFloat3("Rotation", glm::value_ptr(transform.m_rotation), 1.f);
		revertTransform(&Transform::m_rotation);
		ImGui::DragFloat3("Scale", glm::value_ptr(transform.m_scale), 0.01f, 0.001f, 1000.f, "%.3f");
		revertTransform(&Transform::m_scale);

		bool changed = DrawFileList("Model", object.m_modelSource, m_files, &Resources::ResourcesManager::FindModels, { "cube", "sphere", "plane" });
		changed = revert(&Object::m_modelSource) || changed;
		if (changed)
			object.m_model = resources.GetModel(object.m_modelSource);
		ImGui::ColorEdit3("Color", glm::value_ptr(object.m_color));
		revert(&Object::m_color);
		changed = DrawFileList("Texture", object.m_textureSource, m_files, &Resources::ResourcesManager::FindTextures, { "" });
		changed = revert(&Object::m_textureSource) || changed;
		if (changed)
			object.m_texture = resources.GetTexture(object.m_textureSource);
		ImGui::DragFloat("Tiling (m)", &object.m_tiling, 0.05f, 0.f, 100.f);
		ImGui::SetItemTooltip("Size of the texture in the world. 0: stretched on the shape.");
		revert(&Object::m_tiling);

		ImGui::Checkbox("Solid", &object.m_solid);
		ImGui::SetItemTooltip("Blocks the player with a box around the object.");
		revert(&Object::m_solid);
		ImGui::SameLine();
		ImGui::Checkbox("Grid", &object.m_grid);
		revert(&Object::m_grid);

		DrawBehaviours(scene, index, saved);
	}
}
