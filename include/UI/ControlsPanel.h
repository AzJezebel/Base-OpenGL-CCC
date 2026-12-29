#pragma once

namespace Input { class InputManager; }

namespace UI
{
	// Shows and changes the bindings. Each change is saved at once in settings/input.json.
	class ControlsPanel
	{
	public:
		void Draw(Input::InputManager& input);

		// The one of the editor, with every action
		void ToggleVisible() { m_visible = !m_visible; }
		void Hide() { m_visible = false; }

		// The one of the pause menu, only for the game
		void OpenFromMenu() { m_inMenu = true; }
		void OnMenuClosed() { m_inMenu = false; }

	private:
		void DrawContent(Input::InputManager& input, bool withEditor);

		bool m_visible = true;
		bool m_inMenu = false;
	};
}
