#include "States/EditorState.h"

#include "Gameplay/GameSimulation.h"
#include "Input/InputManager.h"
#include "LowRenderer/Camera.h"
#include "Resources/SceneManager.h"

namespace States
{
	using Input::Action;

	void EditorState::OnEnter(std::optional<AppState> /*from*/)
	{
		m_context.m_input.SetContext(Input::Context::EDITOR);
		m_context.m_input.SetMouseCaptured(false);

		// The camera stays where the player was
		m_context.m_game.Stop(m_context.m_camera);
		m_context.m_camera.m_fov = m_editorFov;
	}

	void EditorState::OnExit(AppState /*to*/)
	{
		m_editorFov = m_context.m_camera.m_fov;
	}

	void EditorState::Update(float deltaTime)
	{
		Input::InputManager& input = m_context.m_input;
		LowRenderer::Camera& camera = m_context.m_camera;

		if (input.WasPressed(Action::QUIT))
			m_context.m_quit = true;
		if (input.WasPressed(Action::SAVE_SCENE))
			m_context.m_scenes.Save();

		if (input.IsHeld(Action::LOOK) != input.IsMouseCaptured())
			input.SetMouseCaptured(input.IsHeld(Action::LOOK));
		camera.Rotate(input.GetLook());
		camera.Zoom(static_cast<float>(input.GetPressCount(Action::ZOOM_IN) - input.GetPressCount(Action::ZOOM_OUT)));

		const glm::vec3 direction(
			input.GetAxis(Action::FLY_LEFT, Action::FLY_RIGHT),
			input.GetAxis(Action::FLY_DOWN, Action::FLY_UP),
			input.GetAxis(Action::FLY_BACKWARD, Action::FLY_FORWARD));
		camera.Move(direction, deltaTime);
	}
}
