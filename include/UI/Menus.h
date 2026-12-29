#pragma once

#include <string>

namespace Audio { class AudioManager; }
namespace Input { class InputManager; }

namespace UI
{
	enum class MenuChoice
	{
		NONE,
		RESUME,
		RESTART,
		CONTROLS,
		SAVE,
		EDITOR,
		QUIT
	};

	// "withEditor" is false in an exported game
	// "saveMessage" is what happened to the last save, empty if there was none
	MenuChoice DrawPauseMenu(const Input::InputManager& input, Audio::AudioManager& audio, bool withEditor, const std::string& saveMessage, bool saveFailed);
	MenuChoice DrawLevelCompleteMenu(const Input::InputManager& input, float time, bool withEditor);
}
