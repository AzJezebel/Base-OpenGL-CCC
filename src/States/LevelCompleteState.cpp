#include "States/LevelCompleteState.h"

#include "Gameplay/GameSimulation.h"
#include "Input/InputManager.h"
#include "Resources/SceneManager.h"
#include "UI/GameHud.h"
#include "UI/GameStyle.h"
#include "UI/Menus.h"

namespace States
{
	using Input::Action;

	void LevelCompleteState::OnEnter(std::optional<AppState> /*from*/)
	{
		m_context.m_input.SetContext(Input::Context::MENU);
		m_context.m_input.SetMouseCaptured(false);
	}

	void LevelCompleteState::Update(float deltaTime)
	{
		// No input: the player lands and stops
		m_context.m_game.Update(Physics::PlayerInput(), m_context.m_scenes.GetCurrent(), m_context.m_camera, deltaTime);

		if (m_context.m_input.WasPressed(Action::MENU_RESTART))
			m_context.m_states.Request(AppState::PLAYING); // restarts the level
		if (m_context.m_hasEditor && m_context.m_input.WasPressed(Action::MENU_BACK))
			m_context.m_states.Request(AppState::EDITOR);
	}

	void LevelCompleteState::DrawUI()
	{
		const UI::GameStyle style;
		UI::DrawCollectedCounts(m_context.m_game.m_session);

		switch (UI::DrawLevelCompleteMenu(m_context.m_input, m_context.m_game.m_session.GetTime(), m_context.m_hasEditor))
		{
		case UI::MenuChoice::RESTART:
			m_context.m_states.Request(AppState::PLAYING);
			break;
		case UI::MenuChoice::EDITOR:
			m_context.m_states.Request(AppState::EDITOR);
			break;
		case UI::MenuChoice::QUIT:
			m_context.m_quit = true;
			break;
		default:
			break;
		}
	}
}
