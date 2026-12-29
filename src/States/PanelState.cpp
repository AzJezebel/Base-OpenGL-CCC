#include "States/PanelState.h"

#include "Gameplay/GameSimulation.h"
#include "Input/InputManager.h"
#include "Resources/SceneManager.h"
#include "UI/GameStyle.h"
#include "UI/ShowroomPanels.h"

namespace States
{
	using Input::Action;

	void PanelState::OnEnter(std::optional<AppState> /*from*/)
	{
		m_context.m_input.SetContext(Input::Context::MENU);
		m_context.m_input.SetMouseCaptured(false);
		m_context.m_droppedFiles.clear();
		m_dropSlot.clear();
		m_bookPanel.Open();
		m_namePanel.Open();
		m_context.m_game.m_showroom.ClearStatus();
	}

	void PanelState::OnExit(AppState /*to*/)
	{
		m_context.m_game.m_session.ClosePanel();
	}

	void PanelState::Update(float deltaTime)
	{
		Gameplay::GameSimulation& game = m_context.m_game;

		// A file dropped on the window goes to the image that is being changed
		for (const std::filesystem::path& file : m_context.m_droppedFiles)
		{
			if (!m_dropSlot.empty())
				game.m_showroom.Import(m_dropSlot, file);
		}
		m_context.m_droppedFiles.clear();

		// So the changes are visible at once
		game.Update(Physics::PlayerInput(), m_context.m_scenes.GetCurrent(), m_context.m_camera, deltaTime);

		if (m_context.m_input.WasPressed(Action::MENU_BACK))
			m_context.m_states.Request(AppState::PLAYING);
	}

	void PanelState::DrawUI()
	{
		const UI::GameStyle style;
		Gameplay::GameSimulation& game = m_context.m_game;
		const Gameplay::GameSession::PanelRequest panel = game.m_session.GetPanel();
		bool close = false;
		m_dropSlot.clear();

		if (panel.m_panel == Gameplay::Panel::EXPAND)
			close = UI::DrawExpandPanel(game.m_showroom, m_context.m_scenes.GetCurrent());
		else if (panel.m_panel == Gameplay::Panel::IMAGES)
			close = UI::DrawImagesPanel(game.m_showroom, game.m_styles, m_context.m_scenes.GetCurrent(), panel.m_slot, panel.m_label, m_dropSlot);
		else if (panel.m_panel == Gameplay::Panel::BOOKS)
			close = m_bookPanel.Draw(game.m_showroom, panel.m_slot, panel.m_label);
		else if (panel.m_panel == Gameplay::Panel::NAME)
			close = m_namePanel.Draw(game.m_showroom, panel.m_slot, panel.m_label, true);
		else if (panel.m_panel == Gameplay::Panel::TEXT)
			close = m_namePanel.Draw(game.m_showroom, panel.m_slot, panel.m_label, false);

		if (close)
			m_context.m_states.Request(AppState::PLAYING);
	}
}
