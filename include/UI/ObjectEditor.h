#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace Resources { class ResourcesManager; class Scene; struct SceneObject; }

namespace UI
{
	// Every field of one object. Used for the objects of the level and for the prefabs.
	class ObjectEditor
	{
	public:
		// "withPosition" is false for a prefab.
		// "saved": to go back to its values, nullptr if there is none.
		void Draw(Resources::Scene& scene, size_t index, Resources::ResourcesManager& resources, bool withPosition,
			const Resources::SceneObject* saved);

	private:
		unsigned int m_editedHandle = 0; // object whose id is in m_idText
		std::string m_idText;
		std::vector<std::string> m_files; // of the open list
	};
}
