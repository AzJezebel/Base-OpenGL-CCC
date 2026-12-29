#pragma once

#include "UI/PresetMenu.h"

namespace Input { class InputManager; }
namespace Resources { class Scene; }

namespace UI
{
	// Complete looks, then one checkbox and its sliders for each PS2 effect
	class RetroPanel
	{
	public:
		RetroPanel();
		void Draw(Resources::Scene& scene, const Resources::Scene& saved, const Input::InputManager& input);
		void OnSceneChanged() { m_presets.Forget(); }
		void ToggleVisible() { m_visible = !m_visible; }

	private:
		PresetMenu m_presets;
		bool m_visible = true;
	};
}
