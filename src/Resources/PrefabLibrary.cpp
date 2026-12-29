#include "Resources/PrefabLibrary.h"

#include "Core/JsonFields.h"
#include "Core/Paths.h"
#include "Resources/ObjectSerializer.h"
#include "Resources/ResourcesManager.h"
#include "Resources/Scene.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <iostream>
#include <map>
#include <optional>
#include <stdexcept>

namespace Resources
{
	using Core::Json;

	static std::filesystem::path GetPrefabsDir()
	{
		return Core::GetResourcesDir() / "prefabs";
	}

	static std::filesystem::path GetPrefabPath(const std::string& file)
	{
		return GetPrefabsDir() / std::filesystem::u8path(file + ".json");
	}

	void PrefabLibrary::SetStatus(const std::string& status, bool isError)
	{
		m_status = status;
		m_statusIsError = isError;
		(isError ? std::cerr : std::cout) << "[Prefab] " << status << std::endl;
	}

	// ---- Files -------------------------------------------------------------

	void PrefabLibrary::Refresh(ResourcesManager& resources)
	{
		m_prefabs.clear();

		std::error_code code;
		for (const auto& entry : std::filesystem::directory_iterator(GetPrefabsDir(), code))
		{
			if (entry.path().extension() != ".json")
				continue;

			Prefab prefab;
			prefab.m_file = entry.path().stem().u8string();
			prefab.m_label = prefab.m_file;
			try
			{
				const std::optional<std::string> text = Core::ReadTextFile(entry.path());
				if (!text)
					throw std::runtime_error("the file cannot be read");

				// Read then written again: finds the mistakes, and gives every prefab the same form to be compared
				Scene workshop;
				const Json json = Core::JsonFromText(*text);
				const SceneObject& object = ObjectSerializer::Read(json, workshop, resources);
				prefab.m_json = std::make_shared<const Json>(ObjectSerializer::ToPrefabJson(object));
				prefab.m_label = object.m_name;
			}
			catch (const std::exception& error)
			{
				prefab.m_error = error.what();
				std::cerr << "[Prefab] " << prefab.m_file << ".json: " << prefab.m_error << std::endl;
			}
			m_prefabs.push_back(prefab);
		}

		std::sort(m_prefabs.begin(), m_prefabs.end(), [](const Prefab& a, const Prefab& b) { return a.m_file < b.m_file; });
	}

	std::shared_ptr<const Json> PrefabLibrary::Find(const std::string& file) const
	{
		const auto it = std::find_if(m_prefabs.begin(), m_prefabs.end(), [&file](const Prefab& prefab) { return prefab.m_file == file; });
		return it != m_prefabs.end() ? it->m_json : nullptr;
	}

	bool PrefabLibrary::Exists(const std::string& file) const
	{
		std::error_code code;
		return std::filesystem::exists(GetPrefabPath(file), code);
	}

	void PrefabLibrary::Change(const std::string& file, const Json& json)
	{
		auto it = std::find_if(m_prefabs.begin(), m_prefabs.end(), [&file](const Prefab& prefab) { return prefab.m_file == file; });
		if (it == m_prefabs.end())
		{
			it = m_prefabs.insert(std::find_if(m_prefabs.begin(), m_prefabs.end(),
				[&file](const Prefab& prefab) { return prefab.m_file > file; }), Prefab());
			it->m_file = file;
		}

		it->m_json = std::make_shared<const Json>(json);
		it->m_label = json.value("name", file);
		it->m_error.clear();
	}

	bool PrefabLibrary::Save(const std::string& file)
	{
		const std::shared_ptr<const Json> json = Find(file);
		if (!json)
			return false;

		std::string error;
		if (!Core::WriteTextFile(GetPrefabPath(file), Core::JsonToText(*json), error))
		{
			SetStatus("Couldn't save " + file + ".json: " + error, true);
			return false;
		}

		SetStatus("Saved the prefab " + file, false);
		return true;
	}

	// ---- Objects -----------------------------------------------------------

	SceneObject& PrefabLibrary::Create(const std::string& file, Scene& scene, ResourcesManager& resources, const glm::vec3& position) const
	{
		SceneObject& object = ObjectSerializer::ReadLinked(Json::object(), { file, Find(file) }, scene, resources);
		object.m_transform.m_position = position;
		return object;
	}

	// Makes the object again from its prefab and its changes, at the same place in the list
	static void Rebuild(SceneObject& object, const PrefabLink& link, const Json& changes, ResourcesManager& resources)
	{
		Scene workshop;
		SceneObject rebuilt = ObjectSerializer::ReadLinked(changes, link, workshop, resources);
		rebuilt.m_handle = object.m_handle;
		rebuilt.m_id = object.m_id;
		object = std::move(rebuilt);
	}

	void PrefabLibrary::UpdateObjects(Scene& scene, ResourcesManager& resources) const
	{
		for (SceneObject& object : scene.m_objects)
		{
			if (object.m_prefab.m_file.empty())
				continue;

			const std::shared_ptr<const Json> current = Find(object.m_prefab.m_file);
			if (!current || current == object.m_prefab.m_parent)
				continue;

			if (*current == *object.m_prefab.m_parent)
				object.m_prefab.m_parent = current;
			else
				Rebuild(object, { object.m_prefab.m_file, current }, ObjectSerializer::ToLinkedJson(object), resources);
		}
	}

	bool PrefabLibrary::Link(SceneObject& object, const std::string& file) const
	{
		const std::shared_ptr<const Json> parent = Find(file);
		if (!parent)
			return false;
		object.m_prefab = { file, parent };
		return true;
	}

	void PrefabLibrary::Unlink(SceneObject& object) const
	{
		object.m_prefab = {};
	}

	void PrefabLibrary::Revert(SceneObject& object, ResourcesManager& resources) const
	{
		// Reads the targets the first time, and gives them back the second time
		class TargetKeeper : public Gameplay::FieldVisitor
		{
		public:
			void AddTargets(const Gameplay::Field& /*field*/, std::vector<std::string>& ids) override
			{
				if (m_restoring)
					ids = m_ids;
				else
					m_ids = ids;
			}

			bool m_restoring = false;

		private:
			std::vector<std::string> m_ids;
		};

		std::map<const Gameplay::BehaviourType*, TargetKeeper> keepers;
		for (const Gameplay::BehaviourList::Entry& entry : object.m_behaviours)
			entry.m_behaviour->Describe(keepers[entry.m_type]);

		Json changes = Json::object();
		changes["position"] = Core::ToJson(object.m_transform.m_position);
		changes["rotation"] = Core::ToJson(object.m_transform.m_rotation);
		Rebuild(object, object.m_prefab, changes, resources);

		for (const Gameplay::BehaviourList::Entry& entry : object.m_behaviours)
		{
			const auto keeper = keepers.find(entry.m_type);
			if (keeper == keepers.end())
				continue;
			keeper->second.m_restoring = true;
			entry.m_behaviour->Describe(keeper->second);
		}
	}

	bool PrefabLibrary::SaveAs(SceneObject& object, const std::string& file)
	{
		if (!Core::IsValidFileName(file))
		{
			SetStatus(std::string("choose a name ") + Core::FILE_NAME_RULE, true);
			return false;
		}

		Change(file, ObjectSerializer::ToPrefabJson(object));
		return Save(file) && Link(object, file);
	}

	bool PrefabLibrary::ApplyToPrefab(SceneObject& object)
	{
		const Json& parent = *object.m_prefab.m_parent;
		Json json = ObjectSerializer::ToPrefabJson(object);

		// These belong to the object, not to its model
		for (const char* key : { "id", "name", "rotation" })
		{
			json.erase(key);
			if (parent.contains(key))
				json[key] = parent[key];
		}

		const std::string file = object.m_prefab.m_file;
		Change(file, json);
		return Save(file) && Link(object, file);
	}
}
