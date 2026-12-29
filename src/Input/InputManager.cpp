#include "Input/InputManager.h"

#include "Core/Files.h"
#include "Core/JsonFields.h"
#include "Core/JsonFile.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>

namespace Input
{
	static constexpr int VERSION = 2;
	static constexpr float DEGREES_PER_COUNT = 0.022f; // rotation for one mouse count at sensitivity 1, in CS:GO
	static constexpr int CHORD_MODIFIERS = GLFW_MOD_CONTROL | GLFW_MOD_SHIFT | GLFW_MOD_ALT;

	InputManager::InputManager()
	{
		for (const ActionInfo& info : GetActions())
			m_bindings[info.m_action] = info.m_defaults;
	}

	// ---- Questions of the game ---------------------------------------------

	bool InputManager::IsActive(Action action) const
	{
		const Context context = GetInfo(action).m_context;
		return context == Context::GLOBAL || context == m_context;
	}

	int InputManager::GetHeldModifiers() const
	{
		int modifiers = 0;
		for (const auto& [device, code] : m_down)
		{
			if (device == Device::KEYBOARD)
				modifiers |= GetModifierOfKey(code);
		}
		return modifiers;
	}

	// Ctrl+S must not also move backward: a binding without modifier gives way to a
	// binding of the same key whose modifiers are held. Otherwise, extra modifiers are
	// ignored, to be able to move while crouching with Ctrl.
	bool InputManager::Matches(const Binding& binding, Device device, int code) const
	{
		const int held = GetHeldModifiers();
		if (binding.m_device != device || binding.m_code != code || (binding.m_modifiers & held) != binding.m_modifiers)
			return false;

		for (const auto& [action, others] : m_bindings)
		{
			if (!IsActive(action))
				continue;

			for (const Binding& other : others)
			{
				const bool sameInput = other.m_device == device && other.m_code == code;
				const bool moreSpecific = other.m_modifiers != binding.m_modifiers
					&& (other.m_modifiers & binding.m_modifiers) == binding.m_modifiers;
				if (sameInput && moreSpecific && (other.m_modifiers & held) == other.m_modifiers)
					return false;
			}
		}

		return true;
	}

	int InputManager::GetPressCount(Action action) const
	{
		const auto it = m_pressCounts.find(action);
		return it != m_pressCounts.end() && IsActive(action) ? it->second : 0;
	}

	bool InputManager::IsHeld(Action action) const
	{
		if (!IsActive(action))
			return false;

		for (const Binding& binding : m_bindings.at(action))
		{
			if (binding.m_device == Device::KEYBOARD && m_uiKeyboard)
				continue;
			if (m_down.count({ binding.m_device, binding.m_code }) != 0 && Matches(binding, binding.m_device, binding.m_code))
				return true;
		}
		return false;
	}

	float InputManager::GetAxis(Action negative, Action positive) const
	{
		return (IsHeld(positive) ? 1.f : 0.f) - (IsHeld(negative) ? 1.f : 0.f);
	}

	glm::vec2 InputManager::GetLook() const
	{
		return m_mouseDelta * m_sensitivity * DEGREES_PER_COUNT;
	}

	void InputManager::SetMouseCaptured(bool captured)
	{
		m_mouseCaptured = captured;
		m_mouseDelta = glm::vec2(0.f);

		if (m_window != nullptr)
		{
			glfwSetInputMode(m_window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
			glfwGetCursorPos(m_window, &m_lastMouse.x, &m_lastMouse.y); // no jump of the view
		}
	}

	// ---- Events ------------------------------------------------------------

	void InputManager::BeginFrame()
	{
		m_pressCounts.clear();
		m_mouseDelta = glm::vec2(0.f);
	}

	void InputManager::SetUiCapture(bool keyboard, bool mouse)
	{
		m_uiKeyboard = keyboard;
		m_uiMouse = mouse;
	}

	void InputManager::OnPress(Device device, int code)
	{
		if (m_listening)
		{
			// Escape cancels, and so does a click on a panel: it was meant for another button
			const bool clickOnPanel = device == Device::MOUSE_BUTTON && code == GLFW_MOUSE_BUTTON_LEFT && m_uiMouse;
			if ((device == Device::KEYBOARD && code == GLFW_KEY_ESCAPE) || clickOnPanel)
				m_listening = false;
			else if (device != Device::KEYBOARD || GetModifierOfKey(code) == 0) // Ctrl alone: see OnRelease
				FinishListening({ device, code, GetHeldModifiers() & CHORD_MODIFIERS });
			return;
		}

		if (device == Device::KEYBOARD ? m_uiKeyboard : (m_uiMouse && !m_mouseCaptured))
			return;

		for (const auto& [action, bindings] : m_bindings)
		{
			const bool matches = std::any_of(bindings.begin(), bindings.end(),
				[&](const Binding& binding) { return Matches(binding, device, code); });
			if (matches && IsActive(action))
				++m_pressCounts[action];
		}
	}

	void InputManager::OnRelease(Device device, int code)
	{
		m_down.erase({ device, code });

		// Ctrl, Shift or Alt pressed alone. Waiting for the release allows Ctrl+S.
		if (m_listening && device == Device::KEYBOARD && GetModifierOfKey(code) != 0)
			FinishListening({ device, code, 0 });
	}

	void InputManager::OnKey(int key, int glfwAction)
	{
		if (key == GLFW_KEY_UNKNOWN)
			return;

		if (glfwAction == GLFW_PRESS)
		{
			m_down.insert({ Device::KEYBOARD, key });
			OnPress(Device::KEYBOARD, key);
		}
		else if (glfwAction == GLFW_RELEASE)
		{
			OnRelease(Device::KEYBOARD, key);
		}
	}

	void InputManager::OnMouseButton(int button, int glfwAction)
	{
		if (glfwAction == GLFW_PRESS)
		{
			// A click on a panel stays with the panel, even if the mouse then leaves it
			if (!m_uiMouse || m_mouseCaptured)
				m_down.insert({ Device::MOUSE_BUTTON, button });
			OnPress(Device::MOUSE_BUTTON, button);
		}
		else if (glfwAction == GLFW_RELEASE)
		{
			OnRelease(Device::MOUSE_BUTTON, button);
		}
	}

	void InputManager::OnMouseMove(double x, double y)
	{
		if (m_mouseCaptured)
			m_mouseDelta += glm::vec2(x - m_lastMouse.x, m_lastMouse.y - y); // y goes down on screen
		m_lastMouse = { x, y };
	}

	void InputManager::OnScroll(double offset)
	{
		// A mouse gives whole notches, a touchpad small parts of one
		if (offset * m_scroll < 0.0)
			m_scroll = 0.0;
		m_scroll += offset;

		while (std::abs(m_scroll) >= 0.999)
		{
			const int direction = m_scroll > 0.0 ? 1 : -1;
			OnPress(Device::SCROLL, direction);
			m_scroll -= direction;
		}
	}

	// ---- Bindings ----------------------------------------------------------

	std::string InputManager::GetLabel(Action action) const
	{
		const std::vector<Binding>& bindings = m_bindings.at(action);
		return bindings.empty() ? "-" : ToLabel(bindings.front());
	}

	void InputManager::SetBinding(Action action, size_t index, const Binding& binding)
	{
		std::vector<Binding>& bindings = m_bindings.at(action);

		// Already there: nothing to add, but replacing one by the other still removes the old one
		const auto it = std::find(bindings.begin(), bindings.end(), binding);
		if (it != bindings.end())
		{
			if (index < bindings.size() && static_cast<size_t>(it - bindings.begin()) != index)
				bindings.erase(bindings.begin() + static_cast<std::ptrdiff_t>(index));
			return;
		}

		if (index < bindings.size())
			bindings[index] = binding;
		else
			bindings.push_back(binding);
	}

	void InputManager::RemoveBinding(Action action, size_t index)
	{
		std::vector<Binding>& bindings = m_bindings.at(action);
		if (index < bindings.size())
			bindings.erase(bindings.begin() + static_cast<std::ptrdiff_t>(index));
	}

	void InputManager::ResetToDefaults()
	{
		const InputManager defaults;
		m_bindings = defaults.m_bindings;
		m_sensitivity = defaults.m_sensitivity;
	}

	std::vector<Action> InputManager::FindConflicts(Action action) const
	{
		std::vector<Action> conflicts;
		const Context context = GetInfo(action).m_context;
		const std::vector<Binding>& bindings = m_bindings.at(action);

		for (const ActionInfo& other : GetActions())
		{
			const bool sameTime = other.m_context == context || other.m_context == Context::GLOBAL || context == Context::GLOBAL;
			if (other.m_action == action || !sameTime)
				continue;

			const std::vector<Binding>& others = m_bindings.at(other.m_action);
			if (std::find_first_of(bindings.begin(), bindings.end(), others.begin(), others.end()) != bindings.end())
				conflicts.push_back(other.m_action);
		}

		return conflicts;
	}

	void InputManager::ListenForBinding(Action action, size_t index)
	{
		m_listening = true;
		m_listenAction = action;
		m_listenIndex = index;
	}

	void InputManager::FinishListening(const Binding& binding)
	{
		m_listening = false;
		SetBinding(m_listenAction, m_listenIndex, binding);
		Save();
	}

	// ---- File --------------------------------------------------------------

	void InputManager::SetStatus(const std::string& status, bool isError)
	{
		m_status = isError ? status : "";
		(isError ? std::cerr : std::cout) << "[Input] " << status << std::endl;
	}

	void InputManager::ReadBindings(const std::string& text)
	{
		const Core::Json json = Core::JsonFromText(text);
		if (!json.is_object())
			throw std::runtime_error("the file must start with {");

		if (const auto it = json.find("mouseSensitivity"); it != json.end())
			m_sensitivity = std::clamp(it->get<float>(), 0.01f, 100.f);

		const auto contexts = json.find("bindings");
		if (contexts == json.end())
			return;
		if (!contexts->is_object())
			throw std::runtime_error("\"bindings\" must be between { }");

		for (const ActionInfo& info : GetActions())
		{
			const char* contextId = GetContextId(info.m_context);
			const auto context = contexts->find(contextId);
			if (context == contexts->end())
				continue;
			if (!context->is_object())
				throw std::runtime_error(std::string("\"") + contextId + "\" must be between { }");
			const auto list = context->find(info.m_id);
			if (list == context->end())
				continue; // an action added since the file was written keeps its default

			std::vector<Binding> bindings;
			for (const std::string& name : list->get<std::vector<std::string>>())
			{
				const std::optional<Binding> binding = FromText(name);
				if (!binding)
					throw std::runtime_error("unknown key \"" + name + "\" for \"" + info.m_id + "\"");
				bindings.push_back(*binding);
			}
			m_bindings[info.m_action] = bindings;
		}

		// Version 1 had no sprint, and its default key was the one of the walk. Another choice is kept.
		int version = VERSION;
		Core::Read(json, "version", version);
		if (version < 2 && m_bindings[Action::WALK] == GetInfo(Action::SPRINT).m_defaults)
			m_bindings[Action::WALK] = GetInfo(Action::WALK).m_defaults;
	}

	void InputManager::Load(const std::filesystem::path& path, const std::filesystem::path& defaults)
	{
		m_path = path;
		m_fileHasError = false;

		std::optional<std::string> text = Core::ReadTextFile(path);
		if (!text)
			text = Core::ReadTextFile(defaults); // first launch
		if (!text)
			return; // the file is written at the first change

		try
		{
			ReadBindings(*text);
			SetStatus("Loaded " + path.filename().u8string(), false);
		}
		catch (const std::exception& error)
		{
			ResetToDefaults();
			m_fileHasError = Core::FileExists(path);
			SetStatus(path.filename().u8string() + ": " + error.what() + ". Using the default controls.", true);
		}
	}

	bool InputManager::Save()
	{
		if (m_path.empty())
			return false;

		// Do not lose a file edited by hand because of a small mistake in it
		if (m_fileHasError)
		{
			std::filesystem::path backup = m_path;
			backup += ".bak";
			std::error_code code;
			std::filesystem::copy_file(m_path, backup, std::filesystem::copy_options::overwrite_existing, code);
			m_fileHasError = false;
		}

		Core::Json json;
		json["version"] = VERSION;
		json["mouseSensitivity"] = std::round(m_sensitivity * 1000.f) / 1000.f;

		for (const ActionInfo& info : GetActions())
		{
			Core::Json list = Core::Json::array();
			for (const Binding& binding : m_bindings.at(info.m_action))
				list.push_back(ToText(binding));
			json["bindings"][GetContextId(info.m_context)][info.m_id] = list;
		}

		std::string error;
		if (!Core::WriteTextFile(m_path, Core::JsonToText(json), error))
		{
			SetStatus("Couldn't save " + m_path.filename().u8string() + ": " + error, true);
			return false;
		}
		SetStatus("Saved " + m_path.filename().u8string(), false);
		return true;
	}
}
