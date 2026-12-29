#pragma once

#include "Resources/CrosshairSettings.h"

struct ImDrawList;
struct ImVec2;

namespace UI
{
	void DrawCrosshair(ImDrawList& draw, const ImVec2& center, const Resources::CrosshairSettings& crosshair);

	// Its values in the editor, with a preview
	void DrawCrosshairEditor(Resources::CrosshairSettings& crosshair, const Resources::CrosshairSettings& saved);
}
