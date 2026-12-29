#pragma once

#include "Core/JsonFile.h"

namespace Gameplay { class Behaviour; }

namespace Resources
{
	class ResourcesManager;
	class Scene;
	struct PrefabLink;
	struct SceneObject;

	// One object to JSON and back, for the scenes and the prefabs.
	// The behaviours are written and created through the BehaviourRegistry.
	namespace ObjectSerializer
	{
		// The settings of one behaviour. Reading throws std::exception if there is a mistake.
		Core::Json BehaviourToJson(Gameplay::Behaviour& behaviour);
		void ReadBehaviour(const Core::Json& json, Gameplay::Behaviour& behaviour);

		Core::Json ToJson(const SceneObject& object); // values left at their default are not written

		// For an object linked to a prefab: only the differences with its parent
		Core::Json ToLinkedJson(const SceneObject& object);

		// What an object would be as a prefab: without what depends on its place in a level
		Core::Json ToPrefabJson(const SceneObject& object);

		// Adds the object to the scene. Its id changes if it is already used.
		// Throws std::exception with a readable message if there is a mistake.
		SceneObject& Read(const Core::Json& json, Scene& scene, ResourcesManager& resources);

		// "json" comes from ToLinkedJson
		SceneObject& ReadLinked(const Core::Json& json, const PrefabLink& link, Scene& scene, ResourcesManager& resources);
	}
}
