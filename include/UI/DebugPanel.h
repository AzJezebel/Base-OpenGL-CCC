#pragma once

#include "LowRenderer/Camera.h"
#include "Resources/PrefabLibrary.h"
#include "Resources/ResourcesManager.h"
#include "Resources/Scene.h"
#include "Resources/SceneManager.h"
#include "UI/ExportPanel.h"
#include "UI/ObjectEditor.h"
#include "UI/ScenesPanel.h"

#include <string>
#include <utility>
#include <vector>

namespace Export { class GameExporter; }
namespace Input { class InputManager; }

namespace UI
{
	// Dear ImGui window to edit the scene while it runs
	class DebugPanel
	{
	public:
		void Draw(Resources::SceneManager& scenes, Resources::ResourcesManager& resources, LowRenderer::Camera& camera,
			const Input::InputManager& input, Export::GameExporter& exporter, bool& wireframe, bool editing);
		void OnSceneChanged() { m_selected = -1; }

		// Prefab chosen with "Edit prefab", for the PrefabPanel. Empty most of the time.
		std::string TakePrefabToEdit() { return std::exchange(m_prefabToEdit, {}); }
		void ToggleVisible() { m_visible = !m_visible; }

		ScenesPanel m_scenesPanel;
		ExportPanel m_exportPanel;

	private:
		void DrawLevelSettings(Resources::Scene& scene, const Resources::Scene& saved, const LowRenderer::Camera& camera);
		void DrawAddMenu(Resources::Scene& scene, Resources::ResourcesManager& resources, const glm::vec3& position);
		void DrawObjects(Resources::Scene& scene);
		void DrawSelectedObject(Resources::Scene& scene, const Resources::Scene& saved, Resources::ResourcesManager& resources);
		void DrawPrefabLink(Resources::SceneObject& object, Resources::ResourcesManager& resources);
		void DrawSaveAsPrefab(Resources::SceneObject& object, Resources::Scene& scene, Resources::ResourcesManager& resources);
		void DrawPrefabStatus(const Resources::PrefabLibrary& prefabs);
		void DrawLight(Resources::Scene& scene, const Resources::Scene& saved);
		void DrawView(Resources::Scene& scene, const Resources::Scene& saved, LowRenderer::Camera& camera, const Input::InputManager& input, bool& wireframe);

		std::vector<std::string> m_modelFiles;
		ObjectEditor m_editor;
		int m_selected = -1;
		std::string m_prefabName;
		std::string m_prefabToEdit;
		bool m_applyToPrefab = false;
		bool m_visible = true;
	};
}
