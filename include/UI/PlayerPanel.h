#pragma once

#include "Physics/CharacterController.h"
#include "Resources/GameSettings.h"
#include "UI/PresetMenu.h"

namespace Audio { class AudioManager; }
namespace Input { class InputManager; }

namespace UI
{
	// Everything that changes the feel of the player, live. Saved with the scene.
	class PlayerPanel
	{
	public:
		PlayerPanel();
		// Returns true when the play/fly button is pressed
		bool Draw(Resources::GameSettings& settings, const Resources::GameSettings& saved, Input::InputManager& input,
			Audio::AudioManager& audio, bool editing);
		void OnSceneChanged() { m_presets.Forget(); }
		void ToggleVisible() { m_visible = !m_visible; }

	private:
		PresetMenu m_presets;
		bool m_visible = true;
	};

	// Crosshair and speed, in Source units like the cl_showpos of CS:GO
	void DrawPlayerHud(const Physics::CharacterController& player, const Resources::GameSettings& settings, bool mouseCaptured);
}
