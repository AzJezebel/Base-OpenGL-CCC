#pragma once

#include "Input/Binding.h"

#include <vector>

namespace Input
{
	// What the player or the editor can do. The code only knows these, never the keys.
	// To add one: a line here, and a line in Action.cpp.
	enum class Action
	{
		// Always available
		TOGGLE_PLAY,
		TOGGLE_WIREFRAME,
		TOGGLE_PANELS,
		TOGGLE_RETRO,
		RELOAD_SHADERS,
		TOGGLE_FULLSCREEN,

		// Editor
		FLY_FORWARD,
		FLY_BACKWARD,
		FLY_LEFT,
		FLY_RIGHT,
		FLY_UP,
		FLY_DOWN,
		LOOK,
		ZOOM_IN,
		ZOOM_OUT,
		SAVE_SCENE,
		QUIT,

		// Game
		MOVE_FORWARD,
		MOVE_BACKWARD,
		MOVE_LEFT,
		MOVE_RIGHT,
		JUMP,
		CROUCH,
		WALK,
		SPRINT,
		USE,
		RESPAWN,
		FREE_MOUSE,
		CAPTURE_MOUSE,
		LOOK_AROUND,
		EDIT_ROOM,
		PAUSE,

		// Menus
		MENU_BACK,
		MENU_RESTART
	};

	// The same key can have a different role in each context
	enum class Context
	{
		GLOBAL, // active together with any other
		EDITOR,
		GAME,
		MENU
	};

	struct ActionInfo
	{
		Action m_action;
		Context m_context;
		const char* m_id;    // in the json file: never change it, or saved bindings are lost
		const char* m_label; // on the screen
		std::vector<Binding> m_defaults;
	};

	const std::vector<ActionInfo>& GetActions();
	const ActionInfo& GetInfo(Action action);
	const char* GetContextId(Context context);
}
