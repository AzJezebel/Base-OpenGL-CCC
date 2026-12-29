#pragma once

#include "Export/GameExporter.h"
#include "Resources/Texture.h"

#include <memory>
#include <string>

namespace Resources { class SceneManager; }

namespace UI
{
	// Button, name and progress of the export
	class ExportPanel
	{
	public:
		void Draw(Resources::SceneManager& scenes, Export::GameExporter& exporter); // inside another window
		void DrawPopup(Resources::SceneManager& scenes, Export::GameExporter& exporter, float editorVolume); // every frame
		bool IsPopupOpen() const { return m_popupOpen; }
		void ReleaseIcon() { m_iconTexture.reset(); } // before the end of OpenGL

	private:
		void DrawTargets();
		void DrawIconChoice();

		std::string m_title;
		bool m_withMuseum = true;
		Export::Options m_options;
		bool m_hasMacProgram = false; // read when the window opens
		bool m_isMacProgramOld = false;

		// Kept until the app closes, for the next export
		Resources::Pixels m_icon; // empty: not chosen yet
		std::shared_ptr<Resources::Texture> m_iconTexture;
		std::string m_iconName;
		std::string m_iconError;
		bool m_noIcon = false;
		bool m_popupOpen = false;
	};
}
