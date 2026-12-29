#pragma once

#include <vector>

namespace Resources
{
	class Scene;

	// A complete look for a level: PS2 effects, light, fog and background.
	// It only changes the values of the panels, which are then saved with the scene.
	struct ScenePreset
	{
		const char* m_name = "";
		const char* m_description = "";
		void (*m_apply)(Scene& scene) = nullptr;
	};

	const std::vector<ScenePreset>& GetScenePresets();
}
