#include "UI/BehaviourEditor.h"

#include "Resources/ObjectSerializer.h"
#include "UI/RevertButton.h"
#include "UI/SoundPicker.h"
#include "UI/ValueClipboard.h"

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>
#include <exception>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace UI
{
	using Gameplay::BehaviourList;
	using Gameplay::BehaviourType;
	using Gameplay::Choice;
	using Gameplay::Field;

	static bool ReceivesSignals(const Resources::SceneObject& object)
	{
		return std::any_of(object.m_behaviours.begin(), object.m_behaviours.end(),
			[](const BehaviourList::Entry& entry) { return entry.m_behaviour->ReceivesSignals(); });
	}

	// Every setting of a behaviour, by name
	class FieldValues : public Gameplay::FieldVisitor
	{
	public:
		void Add(const Field& field, bool& value) override { m_values[m_group + field.m_id] = value; }
		void Add(const Field& field, int& value) override { m_values[m_group + field.m_id] = value; }
		void Add(const Field& field, float& value) override { m_values[m_group + field.m_id] = value; }
		void Add(const Field& field, std::string& value) override { m_values[m_group + field.m_id] = value; }
		void Add(const Field& field, glm::vec3& value) override { m_values[m_group + field.m_id] = value; }
		void AddTargets(const Field& field, std::vector<std::string>& ids) override { m_values[m_group + field.m_id] = ids; }
		void BeginGroup(const char* id, bool /*used*/) override { m_group = std::string(id) + "."; }
		void EndGroup() override { m_group.clear(); }

		void AddChoice(const Field& field, const std::vector<Choice>& choices, int& index) override
		{
			m_values[m_group + field.m_id] = index;
			m_choices[m_group + field.m_id] = choices.at(static_cast<size_t>(index)).m_label;
		}

		template<class T>
		const T* Find(const std::string& name) const
		{
			const auto it = m_values.find(name);
			return it != m_values.end() ? std::get_if<T>(&it->second) : nullptr;
		}
		const std::string& GetChoice(const std::string& name) const { return m_choices.at(name); }

	private:
		std::map<std::string, std::variant<bool, int, float, std::string, glm::vec3, std::vector<std::string>>> m_values;
		std::map<std::string, std::string> m_choices; // label of the chosen one
		std::string m_group;
	};

	// Draws the right widget for each setting. A new behaviour needs nothing here.
	class FieldEditor : public Gameplay::FieldVisitor
	{
	public:
		FieldEditor(const Resources::Scene& scene, const FieldValues& saved) : m_scene(scene), m_saved(saved) {}

		void BeginGroup(const char* id, bool /*used*/) override { m_group = std::string(id) + "."; }
		void EndGroup() override { m_group.clear(); }

		void Add(const Field& field, bool& value) override
		{
			ImGui::Checkbox(field.m_label, &value);
			DrawTooltip(field);
			Revert(field, value);
		}

		void Add(const Field& field, int& value) override
		{
			ImGui::InputInt(field.m_label, &value);
			DrawTooltip(field);
			Revert(field, value);
			if (field.HasLimits())
				value = std::clamp(value, static_cast<int>(field.m_min), static_cast<int>(field.m_max));
		}

		void Add(const Field& field, float& value) override
		{
			if (field.m_isSlider)
				ImGui::SliderFloat(field.m_label, &value, field.m_min, field.m_max, "%.2f");
			else
				ImGui::DragFloat(field.m_label, &value, 0.05f, field.m_min, field.m_max); // equal limits: no limit
			DrawTooltip(field);
			Revert(field, value);
		}

		void Add(const Field& field, std::string& value) override
		{
			if (field.m_isSound)
				DrawSoundPicker(field.m_label, value);
			else if (field.m_isLong)
				ImGui::InputTextMultiline(field.m_label, &value, { 0.f, ImGui::GetTextLineHeight() * 5.f }, ImGuiInputTextFlags_WordWrap);
			else
				ImGui::InputText(field.m_label, &value);
			DrawTooltip(field);
			Revert(field, value);
		}

		void Add(const Field& field, glm::vec3& value) override
		{
			ImGui::DragFloat3(field.m_label, glm::value_ptr(value), 0.05f);
			DrawTooltip(field);
			Revert(field, value);
		}

		void AddChoice(const Field& field, const std::vector<Choice>& choices, int& index) override
		{
			if (ImGui::BeginCombo(field.m_label, choices.at(static_cast<size_t>(index)).m_label))
			{
				for (int i = 0; i < static_cast<int>(choices.size()); ++i)
				{
					if (ImGui::Selectable(choices[static_cast<size_t>(i)].m_label, i == index))
						index = i;
				}
				ImGui::EndCombo();
			}
			DrawTooltip(field);

			const int* saved = m_saved.Find<int>(m_group + field.m_id);
			if (saved != nullptr && *saved != index && DrawRevertButton(m_saved.GetChoice(m_group + field.m_id)))
				index = *saved;
		}

		void AddTargets(const Field& field, std::vector<std::string>& ids) override
		{
			ImGui::Text("%s:", field.m_label);
			Revert(field, ids);
			bool found = false;

			for (const Resources::SceneObject& object : m_scene.m_objects)
			{
				if (object.m_id.empty() || !ReceivesSignals(object))
					continue;

				found = true;
				const auto it = std::find(ids.begin(), ids.end(), object.m_id);
				bool isTarget = it != ids.end();
				if (ImGui::Checkbox(object.m_id.c_str(), &isTarget))
				{
					if (isTarget)
						ids.push_back(object.m_id);
					else
						ids.erase(it);
				}
			}

			if (!found)
				ImGui::TextDisabled("Nothing to target in this scene: add a door");
		}

	private:
		template<class T>
		void Revert(const Field& field, T& value) const
		{
			if (const T* saved = m_saved.Find<T>(m_group + field.m_id))
				DrawRevert(value, *saved);
		}

		static void DrawTooltip(const Field& field)
		{
			if (field.m_tooltip[0] != '\0')
				ImGui::SetItemTooltip("%s", field.m_tooltip);
		}

		const Resources::Scene& m_scene;
		const FieldValues& m_saved;
		std::string m_group;
	};

	// Nothing changes if the copied values have a mistake
	static bool TryPaste(const Core::Json& values, const BehaviourType& type, BehaviourList& behaviours)
	{
		try
		{
			BehaviourList test = behaviours;
			Resources::ObjectSerializer::ReadBehaviour(values, test.Add(type));
			behaviours = test;
			return true;
		}
		catch (const std::exception&)
		{
			return false;
		}
	}

	// A copied behaviour that the object does not have yet
	static void DrawPasteNew(Resources::Scene& scene, Resources::SceneObject& object)
	{
		if (ImGui::Button("Paste behaviour"))
		{
			const std::optional<CopiedValues> copied = ReadClipboard();
			const BehaviourType* type = copied ? Gameplay::GetBehaviourRegistry().Find(copied->m_kind) : nullptr;
			if (type == nullptr || !TryPaste(copied->m_values, *type, object.m_behaviours))
				ImGui::OpenPopup("PasteError");
			else if (object.m_id.empty() && object.m_behaviours.Find(*type)->NeedsId())
				object.m_id = scene.MakeUniqueId(type->m_id);
		}
		ImGui::SetItemTooltip("Adds the behaviour you copied, with its values.\nIf the object already has it, only its values change.");
		DrawPasteError("Copy a behaviour first.");
	}

	void DrawBehaviours(Resources::Scene& scene, size_t index, const Resources::SceneObject* saved)
	{
		Resources::SceneObject& object = scene.m_objects[index];
		const BehaviourType* removed = nullptr;
		const BehaviourType* pasted = nullptr;
		Core::Json pastedValues;

		for (const BehaviourList::Entry& entry : object.m_behaviours)
		{
			ImGui::PushID(entry.m_type->m_id.c_str());
			bool keep = true;
			if (ImGui::CollapsingHeader(entry.m_type->m_label.c_str(), &keep, ImGuiTreeNodeFlags_DefaultOpen))
			{
				DrawCopyButton(entry.m_type->m_id, Resources::ObjectSerializer::BehaviourToJson(*entry.m_behaviour));
				ImGui::SameLine();
				if (const std::optional<Core::Json> values = DrawPasteButton(entry.m_type->m_id, entry.m_type->m_label))
				{
					pasted = entry.m_type;
					pastedValues = *values;
				}

				FieldValues savedValues;
				if (Gameplay::Behaviour* savedBehaviour = saved != nullptr ? saved->m_behaviours.Find(*entry.m_type) : nullptr)
					savedBehaviour->Describe(savedValues);

				FieldEditor editor(scene, savedValues);
				entry.m_behaviour->Describe(editor);
				if (entry.m_behaviour->NeedsId() && object.m_id.empty())
					ImGui::TextWrapped("This object needs an id for this behaviour to work.");
			}
			if (!keep)
				removed = entry.m_type;
			ImGui::PopID();
		}

		// Last, because they change the list
		if (pasted != nullptr)
			TryPaste(pastedValues, *pasted, object.m_behaviours);
		if (removed != nullptr)
			object.m_behaviours.Remove(*removed);

		if (ImGui::Button("Add behaviour..."))
			ImGui::OpenPopup("AddBehaviour");
		ImGui::SameLine();
		DrawPasteNew(scene, object);
		if (ImGui::BeginPopup("AddBehaviour"))
		{
			for (const BehaviourType& type : Gameplay::GetBehaviourRegistry().GetTypes())
			{
				if (!ImGui::MenuItem(type.m_label.c_str(), nullptr, false, object.m_behaviours.Find(type) == nullptr))
					continue;

				if (object.m_behaviours.Add(type).NeedsId() && object.m_id.empty())
					object.m_id = scene.MakeUniqueId(type.m_id);
			}
			ImGui::EndPopup();
		}
	}
}
