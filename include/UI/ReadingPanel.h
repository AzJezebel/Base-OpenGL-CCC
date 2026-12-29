#pragma once

#include "LowRenderer/Camera.h"

#include <optional>
#include <string>

namespace Gameplay { struct Reading; }

namespace UI
{
	// Place of the panels about the object in the center of the screen: next to it, without hiding it.
	// To call before ImGui::Begin.
	void PlaceNextToObject();

	// Transparent text about an object. "useKey" is shown in front of the prompt.
	// "place": middle of its bottom side, as if it was hung there: bigger when the player comes closer.
	// Without it, next to the center of the screen.
	void DrawReadingPanel(const Gameplay::Reading& reading, const std::string& useKey, const std::optional<LowRenderer::ScreenPoint>& place);
}
