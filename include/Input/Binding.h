#pragma once

#include <optional>
#include <string>

namespace Input
{
	enum class Device
	{
		KEYBOARD,
		MOUSE_BUTTON,
		SCROLL
	};

	// One key, mouse button or wheel direction, with Ctrl, Shift or Alt if needed
	struct Binding
	{
		Device m_device = Device::KEYBOARD;
		int m_code = 0;      // GLFW key, GLFW mouse button, or 1 / -1 for the wheel
		int m_modifiers = 0; // GLFW_MOD_CONTROL, GLFW_MOD_SHIFT, GLFW_MOD_ALT

		bool operator==(const Binding& other) const
		{
			return m_device == other.m_device && m_code == other.m_code && m_modifiers == other.m_modifiers;
		}
	};

	// Text of the json file: "Space", "Ctrl+S", "MouseRight", "ScrollUp".
	// Letters are positions on a US keyboard: "W" is the Z key on an AZERTY keyboard.
	std::string ToText(const Binding& binding);
	std::optional<Binding> FromText(const std::string& text);

	// Text for the screen, with the letters of the real keyboard
	std::string ToLabel(const Binding& binding);

	// GLFW_MOD_... of a Ctrl, Shift or Alt key, 0 for the other keys
	int GetModifierOfKey(int key);
}
