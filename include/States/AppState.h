#pragma once

#include "Core/StateMachine.h"

#include <filesystem>
#include <vector>

namespace Audio { class AudioManager; }
namespace Gameplay { class GameSimulation; }
namespace Input { class InputManager; }
namespace LowRenderer { class Camera; }
namespace Resources { class SceneManager; }

// What the app is doing
//
//            play              pause
//   EDITOR <------> PLAYING <--------> PAUSED
//                      |  ^ restart
//                 exit v  |
//                 LEVEL_COMPLETE
//
// PAUSED and LEVEL_COMPLETE can also go back to EDITOR.
// PLAYING <---> PANEL: an object of the level opened a panel (expand the room, choose an image).
namespace States
{
	enum class AppState
	{
		EDITOR,
		PLAYING,
		PAUSED,
		PANEL,
		LEVEL_COMPLETE
	};

	using AppStateMachine = Core::StateMachine<AppState>;

	// The systems the states work with. They belong to the App.
	struct AppContext
	{
		AppStateMachine& m_states;
		Input::InputManager& m_input;
		LowRenderer::Camera& m_camera;
		Resources::SceneManager& m_scenes;
		Gameplay::GameSimulation& m_game;
		Audio::AudioManager& m_audio;

		float m_aspectRatio = 1.f; // of the window
		bool m_hasEditor = true; // false in an exported game

		// Requests to the App
		bool m_quit = false;
		bool m_showControls = false;

		std::vector<std::filesystem::path> m_droppedFiles; // on the window while a panel is open
	};

	class AppStateBase : public Core::State<AppState>
	{
	public:
		explicit AppStateBase(AppContext& context) : m_context(context) {}

	protected:
		AppContext& m_context;
	};
}
