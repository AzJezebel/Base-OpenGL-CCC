#pragma once

#include "Core/JsonFile.h"
#include "Resources/Scene.h"
#include "UI/ObjectEditor.h"

#include <memory>
#include <string>

namespace Resources { class ResourcesManager; }

namespace UI
{
	// Edits a prefab. The objects of the level that come from it change at the same time,
	// and those of the other levels when they are opened.
	class PrefabPanel
	{
	public:
		void Draw(Resources::Scene& scene, Resources::ResourcesManager& resources);
		void Open(const std::string& file); // selects this prefab and unfolds the panel
		void ToggleVisible() { m_visible = !m_visible; }

	private:
		void Select(const std::string& file, Resources::ResourcesManager& resources);
		static void LoadWorkshop(Resources::Scene& workshop, const Core::Json* prefab, Resources::ResourcesManager& resources);
		void DrawEditor(Resources::Scene& scene, Resources::ResourcesManager& resources);

		std::string m_file;           // empty: none
		std::string m_requestedFile;
		Resources::Scene m_workshop;  // contains only the prefab
		Resources::Scene m_originalWorkshop;          // the same, when it was selected
		std::shared_ptr<const Core::Json> m_shown;    // what is in the workshop
		std::shared_ptr<const Core::Json> m_original; // when it was selected, for the undo
		ObjectEditor m_editor;
		bool m_unsaved = false;
		bool m_visible = true;
		bool m_unfold = false;
	};
}
