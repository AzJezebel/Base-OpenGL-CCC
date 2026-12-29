#pragma once

#include "Resources/Scene.h"

#include <cstddef>

namespace UI
{
	// Fields of the gameplay parts of one object, with buttons to add and remove them.
	// "saved": to go back to its values, nullptr if there is none.
	void DrawBehaviours(Resources::Scene& scene, size_t index, const Resources::SceneObject* saved);
}
