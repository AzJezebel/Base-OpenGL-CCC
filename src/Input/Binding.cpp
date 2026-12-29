#include "Input/Binding.h"

#include <GLFW/glfw3.h>

#include <cctype>
#include <map>

namespace Input
{
	static const std::map<int, std::string>& GetKeyNames()
	{
		static const std::map<int, std::string> NAMES = []
		{
			std::map<int, std::string> names = {
				{ GLFW_KEY_SPACE, "Space" }, { GLFW_KEY_ESCAPE, "Escape" }, { GLFW_KEY_ENTER, "Enter" },
				{ GLFW_KEY_TAB, "Tab" }, { GLFW_KEY_BACKSPACE, "Backspace" }, { GLFW_KEY_INSERT, "Insert" },
				{ GLFW_KEY_DELETE, "Delete" }, { GLFW_KEY_HOME, "Home" }, { GLFW_KEY_END, "End" },
				{ GLFW_KEY_PAGE_UP, "PageUp" }, { GLFW_KEY_PAGE_DOWN, "PageDown" },
				{ GLFW_KEY_UP, "Up" }, { GLFW_KEY_DOWN, "Down" }, { GLFW_KEY_LEFT, "Left" }, { GLFW_KEY_RIGHT, "Right" },
				{ GLFW_KEY_LEFT_CONTROL, "LeftCtrl" }, { GLFW_KEY_RIGHT_CONTROL, "RightCtrl" },
				{ GLFW_KEY_LEFT_SHIFT, "LeftShift" }, { GLFW_KEY_RIGHT_SHIFT, "RightShift" },
				{ GLFW_KEY_LEFT_ALT, "LeftAlt" }, { GLFW_KEY_RIGHT_ALT, "RightAlt" },
				{ GLFW_KEY_LEFT_SUPER, "LeftWin" }, { GLFW_KEY_RIGHT_SUPER, "RightWin" }, { GLFW_KEY_MENU, "Menu" },
				{ GLFW_KEY_CAPS_LOCK, "CapsLock" }, { GLFW_KEY_SCROLL_LOCK, "ScrollLock" }, { GLFW_KEY_NUM_LOCK, "NumLock" },
				{ GLFW_KEY_PRINT_SCREEN, "PrintScreen" }, { GLFW_KEY_PAUSE, "Pause" },
				{ GLFW_KEY_APOSTROPHE, "Apostrophe" }, { GLFW_KEY_COMMA, "Comma" }, { GLFW_KEY_MINUS, "Minus" },
				{ GLFW_KEY_PERIOD, "Period" }, { GLFW_KEY_SLASH, "Slash" }, { GLFW_KEY_SEMICOLON, "Semicolon" },
				{ GLFW_KEY_EQUAL, "Equal" }, { GLFW_KEY_LEFT_BRACKET, "LeftBracket" }, { GLFW_KEY_BACKSLASH, "Backslash" },
				{ GLFW_KEY_RIGHT_BRACKET, "RightBracket" }, { GLFW_KEY_GRAVE_ACCENT, "Grave" },
				{ GLFW_KEY_WORLD_1, "World1" }, { GLFW_KEY_WORLD_2, "World2" },
				{ GLFW_KEY_KP_DECIMAL, "NumDecimal" }, { GLFW_KEY_KP_DIVIDE, "NumDivide" }, { GLFW_KEY_KP_MULTIPLY, "NumMultiply" },
				{ GLFW_KEY_KP_SUBTRACT, "NumMinus" }, { GLFW_KEY_KP_ADD, "NumPlus" }, { GLFW_KEY_KP_ENTER, "NumEnter" },
				{ GLFW_KEY_KP_EQUAL, "NumEqual" },
			};
			for (int i = 0; i < 26; ++i)
				names[GLFW_KEY_A + i] = std::string(1, static_cast<char>('A' + i));
			for (int i = 0; i < 10; ++i)
			{
				names[GLFW_KEY_0 + i] = std::to_string(i);
				names[GLFW_KEY_KP_0 + i] = "Num" + std::to_string(i);
			}
			for (int i = 0; i < 25; ++i)
				names[GLFW_KEY_F1 + i] = "F" + std::to_string(i + 1);
			return names;
		}();
		return NAMES;
	}

	static const std::map<int, std::string> MOUSE_NAMES = {
		{ GLFW_MOUSE_BUTTON_LEFT, "MouseLeft" }, { GLFW_MOUSE_BUTTON_RIGHT, "MouseRight" }, { GLFW_MOUSE_BUTTON_MIDDLE, "MouseMiddle" },
		{ GLFW_MOUSE_BUTTON_4, "Mouse4" }, { GLFW_MOUSE_BUTTON_5, "Mouse5" }, { GLFW_MOUSE_BUTTON_6, "Mouse6" },
		{ GLFW_MOUSE_BUTTON_7, "Mouse7" }, { GLFW_MOUSE_BUTTON_8, "Mouse8" },
	};

	static const std::map<int, std::string> SCROLL_NAMES = { { 1, "ScrollUp" }, { -1, "ScrollDown" } };

	static const std::map<int, std::string> MODIFIER_NAMES = {
		{ GLFW_MOD_CONTROL, "Ctrl" }, { GLFW_MOD_SHIFT, "Shift" }, { GLFW_MOD_ALT, "Alt" },
	};

	static const std::map<int, std::string>& GetNames(Device device)
	{
		switch (device)
		{
		case Device::MOUSE_BUTTON: return MOUSE_NAMES;
		case Device::SCROLL:       return SCROLL_NAMES;
		case Device::KEYBOARD:     break;
		}
		return GetKeyNames();
	}

	static std::string GetModifiersText(int modifiers)
	{
		std::string text;
		for (const auto& [modifier, name] : MODIFIER_NAMES)
		{
			if (modifiers & modifier)
				text += name + "+";
		}
		return text;
	}

	std::string ToText(const Binding& binding)
	{
		const std::map<int, std::string>& names = GetNames(binding.m_device);
		const auto it = names.find(binding.m_code);
		return GetModifiersText(binding.m_modifiers) + (it != names.end() ? it->second : "Unknown");
	}

	std::optional<Binding> FromText(const std::string& text)
	{
		Binding binding;
		std::string rest = text;

		for (size_t plus = rest.find('+'); plus != std::string::npos; plus = rest.find('+'))
		{
			const std::string word = rest.substr(0, plus);
			int found = 0;
			for (const auto& [modifier, name] : MODIFIER_NAMES)
			{
				if (name == word)
					found = modifier;
			}
			if (found == 0)
				return std::nullopt;

			binding.m_modifiers |= found;
			rest = rest.substr(plus + 1);
		}

		for (Device device : { Device::KEYBOARD, Device::MOUSE_BUTTON, Device::SCROLL })
		{
			for (const auto& [code, name] : GetNames(device))
			{
				if (name == rest)
				{
					binding.m_device = device;
					binding.m_code = code;
					return binding;
				}
			}
		}

		return std::nullopt;
	}

	std::string ToLabel(const Binding& binding)
	{
		// GLFW gives the character printed on the key, only for the keys that print one.
		// The numeric pad keeps its own names, to tell it apart from the top row.
		const bool isNumericPad = binding.m_code >= GLFW_KEY_KP_0 && binding.m_code <= GLFW_KEY_KP_EQUAL;
		if (binding.m_device == Device::KEYBOARD && binding.m_code != GLFW_KEY_SPACE && !isNumericPad)
		{
			const char* name = glfwGetKeyName(binding.m_code, 0);
			if (name != nullptr && name[0] != '\0')
			{
				std::string label = name;
				if (label.size() == 1)
					label[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(label[0])));
				return GetModifiersText(binding.m_modifiers) + label;
			}
		}

		return ToText(binding);
	}

	int GetModifierOfKey(int key)
	{
		switch (key)
		{
		case GLFW_KEY_LEFT_CONTROL:
		case GLFW_KEY_RIGHT_CONTROL: return GLFW_MOD_CONTROL;
		case GLFW_KEY_LEFT_SHIFT:
		case GLFW_KEY_RIGHT_SHIFT:   return GLFW_MOD_SHIFT;
		case GLFW_KEY_LEFT_ALT:
		case GLFW_KEY_RIGHT_ALT:     return GLFW_MOD_ALT;
		default:                     return 0;
		}
	}
}
