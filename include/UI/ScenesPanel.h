#pragma once

#include "Resources/SceneManager.h"

#include <string>

namespace Input { class InputManager; }

namespace UI
{
	// List of the scenes, save and create. Asks before losing unsaved changes.
	class ScenesPanel
	{
	public:
		void Draw(Resources::SceneManager& scenes, const Input::InputManager& input, bool editing); // inside another window

		// Call every frame, even when the panels are hidden. True when the app can close.
		bool DrawPopups(Resources::SceneManager& scenes);

		void AskBeforeQuit() { m_pending = Pending::QUIT; }
		bool IsPopupOpen() const { return m_popupOpen; }

	private:
		// What to do once the unsaved changes are saved or abandoned
		enum class Pending
		{
			NONE,
			LOAD,
			NEW_SCENE,
			QUIT
		};

		bool DrawUnsavedPopup(Resources::SceneManager& scenes);
		void DrawNamePopup(Resources::SceneManager& scenes);
		void DrawDeletePopup(Resources::SceneManager& scenes);
		void DrawClearPopup(Resources::SceneManager& scenes);

		Pending m_pending = Pending::NONE;
		std::string m_sceneToLoad;
		std::string m_newName;
		std::string m_sceneToDelete; // while the confirmation is open
		bool m_askName = false;
		bool m_nameIsForSaveAs = false;
		bool m_withPlayData = true; // the pictures and titles are deleted too
		bool m_askClear = false;
		bool m_popupOpen = false;
		bool m_unsaved = false;     // checked a few times per second: it compares the whole level
		double m_nextCheck = 0.0;
	};
}
