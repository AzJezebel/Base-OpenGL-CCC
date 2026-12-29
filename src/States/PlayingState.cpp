#include "States/PlayingState.h"

#include "Gameplay/GameSimulation.h"
#include "Input/InputManager.h"
#include "LowRenderer/Camera.h"
#include "Resources/SceneManager.h"
#include "UI/GameHud.h"
#include "UI/GameStyle.h"
#include "UI/PlayerPanel.h"
#include "UI/ReadingPanel.h"
#include "UI/ShowroomPanels.h"

namespace States
{
	using Input::Action;

	void PlayingState::OnEnter(std::optional<AppState> from)
	{
		m_context.m_input.SetContext(Input::Context::GAME);
		m_context.m_input.SetMouseCaptured(true);

		m_roomOpen = false;
		m_lookingAround = false;

		// Coming back from the pause or from a panel continues the game
		if (from != AppState::PAUSED && from != AppState::PANEL)
		{
			const Resources::Scene& scene = m_context.m_scenes.GetCurrent();
			m_context.m_game.Restart(scene, m_context.m_scenes.GetCurrentFile(), m_context.m_camera);
			if (UI::HasRoomPanel(scene))
				m_context.m_game.m_session.ShowMessage(m_context.m_input.GetLabel(Action::EDIT_ROOM) + ": change the room");
		}
	}

	void PlayingState::SetRoomOpen(bool open)
	{
		m_roomOpen = open;
		m_lookingAround = false;
		m_context.m_input.SetMouseCaptured(!open);
		if (open)
			m_context.m_game.m_showroom.ClearStatus();
	}

	void PlayingState::Update(float deltaTime)
	{
		Input::InputManager& input = m_context.m_input;
		Gameplay::GameSimulation& game = m_context.m_game;
		const Resources::Scene& scene = m_context.m_scenes.GetCurrent();

		if (input.WasPressed(Action::EDIT_ROOM) && UI::HasRoomPanel(scene))
			SetRoomOpen(!m_roomOpen);

		if (input.WasPressed(Action::PAUSE))
		{
			if (m_roomOpen)
			{
				SetRoomOpen(false);
				return;
			}
			m_context.m_states.Request(AppState::PAUSED);
			return;
		}

		// With the mouse free, the panels can be used while the game runs
		if (input.WasPressed(Action::FREE_MOUSE))
			input.SetMouseCaptured(!input.IsMouseCaptured());
		else if (input.WasPressed(Action::CAPTURE_MOUSE) && !input.IsMouseCaptured())
			input.SetMouseCaptured(true);

		// Mouse free: the view turns while the button is held
		if (input.IsHeld(Action::LOOK_AROUND) && !input.IsMouseCaptured())
		{
			input.SetMouseCaptured(true);
			m_lookingAround = true;
		}
		else if (m_lookingAround && !input.IsHeld(Action::LOOK_AROUND))
		{
			input.SetMouseCaptured(false);
			m_lookingAround = false;
		}

		if (input.WasPressed(Action::RESPAWN))
			game.Respawn(m_context.m_camera);
		if (input.WasPressed(Action::USE))
			game.m_session.Interact(scene);

		m_context.m_camera.Rotate(input.GetLook());

		Physics::PlayerInput player;
		player.m_forward = input.GetAxis(Action::MOVE_BACKWARD, Action::MOVE_FORWARD);
		player.m_right = input.GetAxis(Action::MOVE_LEFT, Action::MOVE_RIGHT);
		player.m_jumpPressed = input.WasPressed(Action::JUMP);
		player.m_jumpHeld = input.IsHeld(Action::JUMP);
		player.m_crouch = input.IsHeld(Action::CROUCH);
		player.m_walk = input.IsHeld(Action::WALK);
		player.m_sprint = input.IsHeld(Action::SPRINT);
		game.Update(player, scene, m_context.m_camera, deltaTime);

		if (game.m_session.IsComplete())
			m_context.m_states.Request(AppState::LEVEL_COMPLETE);
		else if (game.m_session.GetPanel().m_panel != Gameplay::Panel::NONE)
			m_context.m_states.Request(AppState::PANEL);
	}

	void PlayingState::DrawUI()
	{
		const UI::GameStyle style;
		const bool mouseCaptured = m_context.m_input.IsMouseCaptured();
		UI::DrawPlayerHud(m_context.m_game.m_player, m_context.m_scenes.GetCurrent().m_settings, mouseCaptured || m_roomOpen);

		const bool hasBanner = m_context.m_game.m_session.GetBanner().IsVisible(); // alone on the screen
		const bool hidesPrompt = hasBanner || (!m_roomOpen && DrawReading());
		UI::DrawGameHud(m_context.m_game.m_session, m_context.m_input.GetLabel(Action::USE), !hidesPrompt);

		if (m_roomOpen)
		{
			const std::string help = "You can still walk. Hold " + m_context.m_input.GetLabel(Action::LOOK_AROUND) + " to look around.\n"
				+ m_context.m_input.GetLabel(Action::EDIT_ROOM) + " closes this panel.";
			if (UI::DrawRoomPanel(m_context.m_game.m_showroom, m_context.m_game.m_styles, m_context.m_scenes.GetCurrent(), help))
				SetRoomOpen(false);
		}
	}

	// What is written on the object the player looks at, or next to him. Returns true if the prompt must not be
	// drawn in the middle: it is in the text already, or it would hide the object.
	bool PlayingState::DrawReading() const
	{
		const std::optional<Gameplay::Reading> reading = m_context.m_game.m_session.GetReading(m_context.m_scenes.GetCurrent());
		if (!reading)
			return false;

		std::optional<LowRenderer::ScreenPoint> place;
		if (reading->m_range > 0.f)
		{
			const LowRenderer::Camera& camera = m_context.m_camera;
			place = camera.GetScreenPoint(reading->m_place + camera.GetRight() * reading->m_side, m_context.m_aspectRatio);
			if (!place)
				return false; // behind the player
		}
		UI::DrawReadingPanel(*reading, m_context.m_input.GetLabel(Action::USE), place);
		return reading->m_range <= 0.f || !reading->m_prompt.empty();
	}
}
