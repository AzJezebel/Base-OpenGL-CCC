#include "Resources/ObjectSerializer.h"

#include "Core/JsonFields.h"
#include "Resources/ResourcesManager.h"
#include "Resources/Scene.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace Resources::ObjectSerializer
{
	using Core::Json;
	using Gameplay::Choice;
	using Gameplay::Field;

	// ---- Settings of a behaviour -------------------------------------------

	class JsonWriter : public Gameplay::FieldVisitor
	{
	public:
		explicit JsonWriter(Json& json) : m_json(&json) {}

		void Add(const Field& field, bool& value) override { Write(field, value); }
		void Add(const Field& field, int& value) override { Write(field, value); }
		void Add(const Field& field, float& value) override { Write(field, Core::Round(value)); }
		void Add(const Field& field, std::string& value) override { Write(field, value); }
		void Add(const Field& field, glm::vec3& value) override { Write(field, Core::ToJson(value)); }
		void AddTargets(const Field& field, std::vector<std::string>& ids) override { Write(field, ids); }

		void AddChoice(const Field& field, const std::vector<Choice>& choices, int& index) override
		{
			Write(field, choices.at(static_cast<size_t>(index)).m_id);
		}

		void BeginGroup(const char* id, bool used) override
		{
			m_parent = m_json;
			m_json = used ? &(*m_json)[id] : nullptr;
		}
		void EndGroup() override { m_json = m_parent; }

	private:
		template<class T>
		void Write(const Field& field, const T& value)
		{
			if (m_json != nullptr)
				(*m_json)[field.m_id] = value;
		}

		Json* m_json;            // nullptr inside a group that is not used
		Json* m_parent = nullptr;
	};

	class JsonReader : public Gameplay::FieldVisitor
	{
	public:
		explicit JsonReader(const Json& json) : m_json(&json) {}

		void Add(const Field& field, bool& value) override { ReadValue(field, value); }
		void Add(const Field& field, std::string& value) override { ReadValue(field, value); }
		void Add(const Field& field, glm::vec3& value) override { ReadValue(field, value); }
		void AddTargets(const Field& field, std::vector<std::string>& ids) override { ReadValue(field, ids); }

		void Add(const Field& field, int& value) override
		{
			ReadValue(field, value);
			if (field.HasLimits())
				value = std::max(value, static_cast<int>(field.m_min));
		}

		void Add(const Field& field, float& value) override
		{
			ReadValue(field, value);
			if (field.HasLimits())
				value = std::max(value, field.m_min); // the maximum is only for the slider of the editor
		}

		void AddChoice(const Field& field, const std::vector<Choice>& choices, int& index) override
		{
			std::string id = choices.at(static_cast<size_t>(index)).m_id;
			ReadValue(field, id);

			const auto it = std::find_if(choices.begin(), choices.end(), [&id](const Choice& choice) { return id == choice.m_id; });
			if (it == choices.end())
				throw std::runtime_error("unknown " + std::string(field.m_id) + " \"" + id + "\"");
			index = static_cast<int>(it - choices.begin());
		}

		void BeginGroup(const char* id, bool /*used*/) override
		{
			m_parent = m_json;
			if (m_json == nullptr)
				return;
			const auto it = m_json->find(id);
			m_json = it != m_json->end() ? &*it : nullptr;
		}
		void EndGroup() override { m_json = m_parent; }

	private:
		template<class T>
		void ReadValue(const Field& field, T& value)
		{
			if (m_json != nullptr)
				Core::Read(*m_json, field.m_id, value);
		}

		const Json* m_json;      // nullptr inside a group that is missing
		const Json* m_parent = nullptr;
	};

	Json BehaviourToJson(Gameplay::Behaviour& behaviour)
	{
		Json json = Json::object();
		JsonWriter writer(json);
		behaviour.Describe(writer);
		return json;
	}

	void ReadBehaviour(const Json& json, Gameplay::Behaviour& behaviour)
	{
		JsonReader reader(json);
		behaviour.Describe(reader);
	}

	// ---- Object ------------------------------------------------------------

	Json ToJson(const SceneObject& object)
	{
		static const SceneObject DEFAULTS;
		Json json = Json::object();

		if (!object.m_id.empty())
			json["id"] = object.m_id;
		json["name"] = object.m_name;
		json["model"] = object.m_modelSource;
		json["position"] = Core::ToJson(object.m_transform.m_position);
		if (object.m_transform.m_rotation != DEFAULTS.m_transform.m_rotation)
			json["rotation"] = Core::ToJson(object.m_transform.m_rotation);
		if (object.m_transform.m_scale != DEFAULTS.m_transform.m_scale)
			json["scale"] = Core::ToJson(object.m_transform.m_scale);
		if (object.m_color != DEFAULTS.m_color)
			json["color"] = Core::ToJson(object.m_color);
		if (!object.m_textureSource.empty())
			json["texture"] = object.m_textureSource;
		if (object.m_tiling != DEFAULTS.m_tiling)
			json["tiling"] = Core::Round(object.m_tiling);
		if (object.m_visible != DEFAULTS.m_visible)
			json["visible"] = object.m_visible;
		if (object.m_solid != DEFAULTS.m_solid)
			json["solid"] = object.m_solid;
		if (object.m_grid != DEFAULTS.m_grid)
			json["grid"] = object.m_grid;

		for (const Gameplay::BehaviourList::Entry& entry : object.m_behaviours)
			json[entry.m_type->m_id] = BehaviourToJson(*entry.m_behaviour);

		return json;
	}

	Json ToLinkedJson(const SceneObject& object)
	{
		Json json = Json::object();
		json["prefab"] = object.m_prefab.m_file;

		// Always written: buttons and saves know the object by its id, so it must survive a change of the prefab
		if (!object.m_id.empty())
			json["id"] = object.m_id;

		json.update(Core::MakePatch(*object.m_prefab.m_parent, ToJson(object)));
		return json;
	}

	Json ToPrefabJson(const SceneObject& object)
	{
		// The targets of a button only exist in its level
		class TargetCleaner : public Gameplay::FieldVisitor
		{
			void AddTargets(const Field& /*field*/, std::vector<std::string>& ids) override { ids.clear(); }
		};

		SceneObject copy = object;
		TargetCleaner cleaner;
		for (const Gameplay::BehaviourList::Entry& entry : copy.m_behaviours)
			entry.m_behaviour->Describe(cleaner);

		Json json = ToJson(copy);
		json.erase("position");
		return json;
	}

	// A typo in a file would otherwise be ignored in silence
	static void WarnUnknownKeys(const Json& json, const std::string& name)
	{
		static const std::vector<std::string> KEYS = { "id", "name", "model", "position", "rotation", "scale", "color", "texture", "tiling", "visible", "solid", "grid" };

		for (const auto& [key, value] : json.items())
		{
			if (std::find(KEYS.begin(), KEYS.end(), key) == KEYS.end() && Gameplay::GetBehaviourRegistry().Find(key) == nullptr)
				std::cerr << "[Scene] \"" << name << "\": unknown behaviour or value \"" << key << "\", ignored" << std::endl;
		}
	}

	SceneObject& Read(const Json& json, Scene& scene, ResourcesManager& resources)
	{
		if (!json.is_object())
			throw std::runtime_error("an object must be between { }");

		std::string source = "cube";
		Core::Read(json, "model", source);
		std::string name = source;
		Core::Read(json, "name", name);
		WarnUnknownKeys(json, name);

		SceneObject& object = scene.Add(resources, name, source);

		std::string id;
		Core::Read(json, "id", id);
		if (!id.empty())
			object.m_id = scene.MakeUniqueId(id);

		Core::Read(json, "position", object.m_transform.m_position);
		Core::Read(json, "rotation", object.m_transform.m_rotation);
		Core::Read(json, "scale", object.m_transform.m_scale);
		Core::Read(json, "color", object.m_color);
		Core::Read(json, "texture", object.m_textureSource);
		object.m_texture = resources.GetTexture(object.m_textureSource);
		Core::Read(json, "tiling", object.m_tiling);
		Core::Read(json, "visible", object.m_visible);
		Core::Read(json, "solid", object.m_solid);
		Core::Read(json, "grid", object.m_grid);

		for (const Gameplay::BehaviourType& type : Gameplay::GetBehaviourRegistry().GetTypes())
		{
			const auto it = json.find(type.m_id);
			if (it == json.end())
				continue;
			if (!it->is_object())
				throw std::runtime_error("\"" + type.m_id + "\" must be between { }");

			try
			{
				ReadBehaviour(*it, object.m_behaviours.Add(type));
			}
			catch (const std::exception& error)
			{
				throw std::runtime_error(type.m_id + ": " + error.what());
			}
		}

		return object;
	}

	SceneObject& ReadLinked(const Json& json, const PrefabLink& link, Scene& scene, ResourcesManager& resources)
	{
		Json changes = json;
		changes.erase("prefab");

		// The changes made on the object win over the prefab
		Json complete = *link.m_parent;
		complete.merge_patch(changes);

		SceneObject& object = Read(complete, scene, resources);
		object.m_prefab = link;
		return object;
	}
}
