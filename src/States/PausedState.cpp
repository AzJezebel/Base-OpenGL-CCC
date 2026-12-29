#include "States/PausedState.h"

#include "Audio/AudioManager.h"
#include "Gameplay/GameSimulation.h"
#include "Input/InputManager.h"
#include "Resources/SceneManager.h"
#include "UI/GameStyle.h"
#include "UI/Menus.h"

namespace States
{
	using Input::Action;

	void PausedState::OnEnter(std::optional<AppState> /*from*/)
	{
		m_context.m_input.SetContext(Input::Context::MENU);
		m_context.m_input.SetMouseCaptured(false);
		m_saveMessage.clear();
	}

	void PausedState::Update(float /*deltaTime*/)
	{
		if (m_context.m_input.WasPressed(Action::MENU_BACK))
			m_context.m_states.Request(AppState::PLAYING);

		if (m_context.m_input.WasPressed(Action::MENU_RESTART))
		{
			m_context.m_game.Restart(m_context.m_scenes.GetCurrent(), m_context.m_scenes.GetCurrentFile(), m_context.m_camera);
			m_context.m_states.Request(AppState::PLAYING);
		}
	}

	// Each change is already saved when it is made. This also writes what still has its default value: the configuration of
	// the player then stays the same if a new version of the game has other defaults.
	void PausedState::SaveConfiguration()
	{
		Gameplay::Showroom& showroom = m_context.m_game.m_showroom;
		const bool inputSaved = m_context.m_input.Save();
		const bool roomSaved = showroom.SaveAll();

		const bool volumeSaved = m_context.m_audio.Save();

		m_saveFailed = !inputSaved || !roomSaved || !volumeSaved;
		if (!m_saveFailed)
			m_saveMessage = "Controls, volume and room saved";
		else
			m_saveMessage = !inputSaved ? m_context.m_input.GetStatus() : !roomSaved ? showroom.GetStatus() : "Couldn't save the volume";
	}

	void PausedState::DrawUI()
	{
		const UI::GameStyle style;
		switch (UI::DrawPauseMenu(m_context.m_input, m_context.m_audio, m_context.m_hasEditor, m_saveMessage, m_saveFailed))
		{
		case UI::MenuChoice::RESUME:
			m_context.m_states.Request(AppState::PLAYING);
			break;
		case UI::MenuChoice::RESTART:
			m_context.m_game.Restart(m_context.m_scenes.GetCurrent(), m_context.m_scenes.GetCurrentFile(), m_context.m_camera);
			m_context.m_states.Request(AppState::PLAYING);
			break;
		case UI::MenuChoice::CONTROLS:
			m_context.m_showControls = true;
			break;
		case UI::MenuChoice::SAVE:
			SaveConfiguration();
			break;
		case UI::MenuChoice::EDITOR:
			m_context.m_states.Request(AppState::EDITOR);
			break;
		case UI::MenuChoice::QUIT:
			m_context.m_quit = true;
			break;
		case UI::MenuChoice::NONE:
			break;
		}
	}
}
