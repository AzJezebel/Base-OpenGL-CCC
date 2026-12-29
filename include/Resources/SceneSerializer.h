#pragma once

#include "Core/JsonFile.h"

#include <filesystem>
#include <memory>
#include <string>

namespace Resources
{
	class ResourcesManager;
	class Scene;
	struct GameSettings;

	// Converts a scene to JSON and back. Values left at their default are not written.
	namespace SceneSerializer
	{
		// The file also has a copy of the prefabs it uses: the level still works if one is deleted,
		// and an exported game does not need the folder of the prefabs
		std::string ToText(const Scene& scene, bool withPrefabs = true);

		// Throws std::exception with a readable message if the text is not a valid scene
		std::unique_ptr<Scene> FromText(const std::string& text, ResourcesManager& resources);

		// Parts of a scene, for the presets. The values missing in the file are not changed when reading.
		// The Read functions throw std::exception if a value is not valid, and then change nothing.
		Core::Json LookToJson(const Scene& scene); // PS2 effects, light, background
		void ReadLook(const Core::Json& json, Scene& scene);
		Core::Json ControllerToJson(const GameSettings& settings); // movement, camera, FOV, tick rate
		void ReadController(const Core::Json& json, GameSettings& settings);
	}
}
