#pragma once

struct ImFont;

namespace UI
{
	void LoadFonts();        // once, after ImGui::CreateContext
	ImFont* GetTitleFont();  // for the titles and the big texts of the game
	ImFont* GetGameFont();   // for everything else in the game. The editor keeps the one of ImGui.

	// In resources/, also for the export
	constexpr const char* TITLE_FONT_FILE = "fonts/Cinzel.ttf";
	constexpr const char* GAME_FONT_FILE = "fonts/Inter.ttf";
}
