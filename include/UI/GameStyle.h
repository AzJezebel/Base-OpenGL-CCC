#pragma once

#include <string>

namespace UI
{
	// The look of the menus and panels of the game: black glass, white text. The editor keeps the one of ImGui.
	// Everything drawn while an object of this class exists has this look.
	class GameStyle
	{
	public:
		GameStyle();
		~GameStyle();
		GameStyle(const GameStyle&) = delete;
		GameStyle& operator=(const GameStyle&) = delete;
	};

	// Sizes of the game are for a screen of 1080 lines: this gives the size on the real one
	float Scaled(float pixels);       // whole pixels, for windows and texts
	float ScaledExactly(float pixels);

	void DimScreen(); // behind a menu

	// A window without title bar, in the middle of the screen, with a big title. Always call EndMenu after.
	void BeginMenu(const char* title);
	void EndMenu();
	// One line of a menu. "key": the one that does the same, can be empty.
	bool DrawMenuButton(const char* label, const std::string& key = "");

	// "value" is from 0 to 1. True while it changes.
	bool DrawMenuSlider(const char* label, float& value);

	// A window with a title bar to move it. Always call EndPanel after. "open": shows a button to close it.
	void BeginPanel(const char* title, int windowFlags, bool* open = nullptr);
	void EndPanel();
}
