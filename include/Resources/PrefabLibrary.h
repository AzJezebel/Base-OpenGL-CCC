#pragma once

#include "Core/JsonFile.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

namespace Resources
{
	class ResourcesManager;
	class Scene;
	struct SceneObject;

	// Factory of ready-made objects. Each file of resources/prefabs is one object,
	// written like in a scene, without its position.
	//
	// The objects stay linked to their prefab: they follow its changes, except for the values
	// that were changed on the object itself.
	class PrefabLibrary
	{
	public:
		struct Prefab
		{
			std::string m_file;  // without ".json"
			std::string m_label; // name of the object
			std::shared_ptr<const Core::Json> m_json;
			std::string m_error; // the file has a mistake: it cannot be used
		};

		void Refresh(ResourcesManager& resources); // reads the folder again
		const std::vector<Prefab>& GetPrefabs() const { return m_prefabs; }
		std::shared_ptr<const Core::Json> Find(const std::string& file) const; // nullptr if it is missing or has a mistake

		// ---- Objects ----
		SceneObject& Create(const std::string& file, Scene& scene, ResourcesManager& resources, const glm::vec3& position) const;

		// Gives their new values to the objects whose prefab changed
		void UpdateObjects(Scene& scene, ResourcesManager& resources) const;

		// Links an object as it is now: everything different from the prefab becomes a change of the object
		bool Link(SceneObject& object, const std::string& file) const;
		void Unlink(SceneObject& object) const;

		// Forgets the changes made on the object, except its place, its id and its targets
		void Revert(SceneObject& object, ResourcesManager& resources) const;

		// ---- Prefabs ----
		// Makes a prefab from an object, or replaces the one with this file name, and links the object to it
		bool SaveAs(SceneObject& object, const std::string& file);

		// Gives the changes of a linked object to its prefab, except its place, name and id
		bool ApplyToPrefab(SceneObject& object);

		void Change(const std::string& file, const Core::Json& json); // in memory only, until Save
		bool Save(const std::string& file);
		bool Exists(const std::string& file) const;

		const std::string& GetStatus() const { return m_status; }
		bool IsStatusError() const { return m_statusIsError; }

	private:
		void SetStatus(const std::string& status, bool isError);

		std::vector<Prefab> m_prefabs;
		std::string m_status;
		bool m_statusIsError = false;
	};
}
