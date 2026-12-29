#include "Input/Action.h"

#include <GLFW/glfw3.h>

#include <algorithm>

namespace Input
{
	const std::vector<ActionInfo>& GetActions()
	{
		using A = Action;
		using C = Context;
		const auto key = [](int code, int modifiers = 0) { return Binding{ Device::KEYBOARD, code, modifiers }; };
		const auto mouse = [](int button) { return Binding{ Device::MOUSE_BUTTON, button, 0 }; };
		const Binding scrollUp{ Device::SCROLL, 1, 0 };
		const Binding scrollDown{ Device::SCROLL, -1, 0 };

		static const std::vector<ActionInfo> ACTIONS = {
			{ A::TOGGLE_PLAY,      C::GLOBAL, "togglePlay",      "Play / edit",      { key(GLFW_KEY_F3) } },
			{ A::TOGGLE_WIREFRAME, C::GLOBAL, "toggleWireframe", "Wireframe",        { key(GLFW_KEY_F1) } },
			{ A::TOGGLE_PANELS,    C::GLOBAL, "togglePanels",    "Show / hide panels", { key(GLFW_KEY_F2) } },
			{ A::TOGGLE_RETRO,     C::GLOBAL, "toggleRetro",     "PS2 look",         { key(GLFW_KEY_F4) } },
			{ A::RELOAD_SHADERS,   C::GLOBAL, "reloadShaders",   "Reload shaders",   { key(GLFW_KEY_F5) } },
			{ A::TOGGLE_FULLSCREEN, C::GLOBAL, "toggleFullscreen", "Full screen / window", { key(GLFW_KEY_F11) } },

			{ A::FLY_FORWARD,  C::EDITOR, "flyForward",  "Fly forward",  { key(GLFW_KEY_W) } },
			{ A::FLY_BACKWARD, C::EDITOR, "flyBackward", "Fly backward", { key(GLFW_KEY_S) } },
			{ A::FLY_LEFT,     C::EDITOR, "flyLeft",     "Fly left",     { key(GLFW_KEY_A) } },
			{ A::FLY_RIGHT,    C::EDITOR, "flyRight",    "Fly right",    { key(GLFW_KEY_D) } },
			{ A::FLY_UP,       C::EDITOR, "flyUp",       "Fly up",       { key(GLFW_KEY_E) } },
			{ A::FLY_DOWN,     C::EDITOR, "flyDown",     "Fly down",     { key(GLFW_KEY_Q) } },
			{ A::LOOK,         C::EDITOR, "look",        "Look (hold)",  { mouse(GLFW_MOUSE_BUTTON_RIGHT) } },
			{ A::ZOOM_IN,      C::EDITOR, "zoomIn",      "Zoom in",      { scrollUp } },
			{ A::ZOOM_OUT,     C::EDITOR, "zoomOut",     "Zoom out",     { scrollDown } },
			{ A::SAVE_SCENE,   C::EDITOR, "saveScene",   "Save scene",   { key(GLFW_KEY_S, GLFW_MOD_CONTROL) } },
			{ A::QUIT,         C::EDITOR, "quit",        "Quit",         { key(GLFW_KEY_ESCAPE) } },

			{ A::MOVE_FORWARD,  C::GAME, "moveForward",  "Forward",       { key(GLFW_KEY_W) } },
			{ A::MOVE_BACKWARD, C::GAME, "moveBackward", "Backward",      { key(GLFW_KEY_S) } },
			{ A::MOVE_LEFT,     C::GAME, "moveLeft",     "Left",          { key(GLFW_KEY_A) } },
			{ A::MOVE_RIGHT,    C::GAME, "moveRight",    "Right",         { key(GLFW_KEY_D) } },
			{ A::JUMP,          C::GAME, "jump",         "Jump",          { key(GLFW_KEY_SPACE), scrollUp, scrollDown } },
			{ A::CROUCH,        C::GAME, "crouch",       "Crouch",        { key(GLFW_KEY_LEFT_CONTROL), key(GLFW_KEY_C) } },
			{ A::WALK,          C::GAME, "walk",         "Walk",          { key(GLFW_KEY_LEFT_ALT) } },
			{ A::SPRINT,        C::GAME, "sprint",       "Sprint",        { key(GLFW_KEY_LEFT_SHIFT) } },
			{ A::USE,           C::GAME, "use",          "Use",           { key(GLFW_KEY_E) } },
			{ A::RESPAWN,       C::GAME, "respawn",      "Respawn",       { key(GLFW_KEY_R) } },
			{ A::FREE_MOUSE,    C::GAME, "freeMouse",    "Free / capture the mouse", { key(GLFW_KEY_TAB) } },
			{ A::CAPTURE_MOUSE, C::GAME, "captureMouse", "Capture the mouse", { mouse(GLFW_MOUSE_BUTTON_LEFT) } },
			{ A::LOOK_AROUND,   C::GAME, "lookAround",   "Look, mouse free (hold)", { mouse(GLFW_MOUSE_BUTTON_RIGHT) } },
			{ A::EDIT_ROOM,     C::GAME, "editRoom",     "Change the room", { key(GLFW_KEY_P) } },
			{ A::PAUSE,         C::GAME, "pause",        "Pause",         { key(GLFW_KEY_ESCAPE) } },

			{ A::MENU_BACK,    C::MENU, "back",    "Resume / back", { key(GLFW_KEY_ESCAPE) } },
			{ A::MENU_RESTART, C::MENU, "restart", "Restart level", { key(GLFW_KEY_R) } },
		};
		return ACTIONS;
	}

	const ActionInfo& GetInfo(Action action)
	{
		const std::vector<ActionInfo>& actions = GetActions();
		return *std::find_if(actions.begin(), actions.end(),
			[action](const ActionInfo& info) { return info.m_action == action; });
	}

	const char* GetContextId(Context context)
	{
		switch (context)
		{
		case Context::GLOBAL: return "global";
		case Context::EDITOR: return "editor";
		case Context::GAME:   return "game";
		case Context::MENU:   return "menu";
		}
		return "";
	}
}
