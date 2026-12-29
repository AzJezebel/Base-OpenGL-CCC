#pragma once

#include "Input/Action.h"

#include <glm/glm.hpp>

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

struct GLFWwindow;

namespace Input
{
	// Turns keys, mouse buttons and the wheel into actions.
	// The bindings and the mouse sensitivity are in settings/input.json.
	class InputManager
	{
	public:
		InputManager(); // default bindings

		// ---- Asked by the game ----
		bool WasPressed(Action action) const { return GetPressCount(action) > 0; } // during this frame, even very briefly
		int GetPressCount(Action action) const;                                    // more than 1 with a fast wheel
		bool IsHeld(Action action) const;
		float GetAxis(Action negative, Action positive) const;                     // -1, 0 or 1
		glm::vec2 GetLook() const; // rotation of the view during this frame, in degrees (yaw, pitch)

		// Only the actions of this context, and the global ones, answer
		void SetContext(Context context) { m_context = context; }

		// Captured: the cursor is hidden and turns the view
		void SetMouseCaptured(bool captured);
		bool IsMouseCaptured() const { return m_mouseCaptured; }

		// ---- Bindings ----
		const std::vector<Binding>& GetBindings(Action action) const { return m_bindings.at(action); }
		std::string GetLabel(Action action) const; // first binding, for the screen. "-" if there is none.
		void SetBinding(Action action, size_t index, const Binding& binding); // index after the last: adds one
		void RemoveBinding(Action action, size_t index);
		void ResetToDefaults();
		std::vector<Action> FindConflicts(Action action) const; // other actions on the same key at the same time

		// The next key, button or wheel movement goes to this binding instead of the game. Escape cancels.
		void ListenForBinding(Action action, size_t index);
		bool IsListening() const { return m_listening; }
		bool IsListeningTo(Action action, size_t index) const { return m_listening && m_listenAction == action && m_listenIndex == index; }

		float m_sensitivity = 2.5f; // same scale as CS:GO

		// ---- File ----
		// A missing file is created. After an error the defaults are used, and GetStatus() explains why.
		// "defaults": read if the first file does not exist yet, it can be missing too
		void Load(const std::filesystem::path& path, const std::filesystem::path& defaults);
		bool Save(); // every action, even the ones with their default keys. If it fails, GetStatus() explains why.
		const std::string& GetStatus() const { return m_status; }

		// ---- Called by the app ----
		void SetWindow(GLFWwindow* window) { m_window = window; }
		void BeginFrame(); // before glfwPollEvents
		void SetUiCapture(bool keyboard, bool mouse); // the UI is using them: the game must not react

		void OnKey(int key, int glfwAction);
		void OnMouseButton(int button, int glfwAction);
		void OnMouseMove(double x, double y);
		void OnScroll(double offset);

	private:
		using RawInput = std::pair<Device, int>; // a key, button or wheel direction, without modifiers

		void OnPress(Device device, int code);
		void OnRelease(Device device, int code);
		void FinishListening(const Binding& binding);

		bool IsActive(Action action) const;
		bool Matches(const Binding& binding, Device device, int code) const;
		int GetHeldModifiers() const;
		void ReadBindings(const std::string& text);
		void SetStatus(const std::string& status, bool isError);

		std::map<Action, std::vector<Binding>> m_bindings;
		Context m_context = Context::EDITOR;

		std::set<RawInput> m_down;            // held right now
		std::map<Action, int> m_pressCounts; // this frame
		glm::vec2 m_mouseDelta{ 0.f };
		glm::dvec2 m_lastMouse{ 0.0 };
		double m_scroll = 0.0;               // part of a notch, for touchpads
		bool m_mouseCaptured = false;
		bool m_uiKeyboard = false;
		bool m_uiMouse = false;

		bool m_listening = false;
		Action m_listenAction = Action::QUIT;
		size_t m_listenIndex = 0;

		GLFWwindow* m_window = nullptr;
		std::filesystem::path m_path;
		std::string m_status;
		bool m_fileHasError = false;
	};
}
