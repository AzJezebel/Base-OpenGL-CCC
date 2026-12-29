#pragma once

#include "Resources/Texture.h"

#include <memory>
#include <string>

namespace Export { class GameExporter; }
namespace Resources { class SceneManager; }

namespace UI
{
	// Button, name and progress of the export
	class ExportPanel
	{
	public:
		void Draw(Resources::SceneManager& scenes, Export::GameExporter& exporter); // inside another window
		void DrawPopup(Resources::SceneManager& scenes, Export::GameExporter& exporter); // every frame
		bool IsPopupOpen() const { return m_popupOpen; }
		void ReleaseIcon() { m_iconTexture.reset(); } // before the end of OpenGL

	private:
		std::string m_title;
		void DrawIconChoice();

		bool m_withMuseum = true;

		// Kept until the app closes, for the next export
		Resources::Pixels m_icon; // empty: not chosen yet
		std::shared_ptr<Resources::Texture> m_iconTexture;
		std::string m_iconName;
		std::string m_iconError;
		bool m_noIcon = false;
		bool m_popupOpen = false;
	};
}
