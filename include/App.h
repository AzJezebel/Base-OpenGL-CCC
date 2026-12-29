#pragma once

#include "Audio/AudioManager.h"
#include "Export/GameExporter.h"
#include "Gameplay/GameAudio.h"
#include "Gameplay/GameSimulation.h"
#include "Input/InputManager.h"
#include "LowRenderer/Camera.h"
#include "LowRenderer/HaloRenderer.h"
#include "LowRenderer/RetroRenderer.h"
#include "Resources/ResourcesManager.h"
#include "Resources/SceneManager.h"
#include "States/AppState.h"
#include "UI/ControlsPanel.h"
#include "UI/DebugPanel.h"
#include "UI/PlayerPanel.h"
#include "UI/PrefabPanel.h"
#include "UI/RetroPanel.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <memory>
#include <string>

// Owns the window and every system, and runs the main loop.
// What happens in each mode (editor, game, pause...) is in States/.
// The same program is the editor and the exported games, see Core::IsStandalone.
class App
{
public:
	App() = default;
	~App();

	App(const App&) = delete;
	App& operator=(const App&) = delete;

	int Run();

private:
	bool Init();
	bool ReadGameFile();
	bool InitWindow();
	void SetWindowIcon();
	void SetFullscreen(bool fullscreen);
	void InitImGui();
	void InitStates();
	void Shutdown();

	void Update();
	void UpdateAudio(float deltaTime);
	void UpdateGlobalActions();
	void Render();
	void DrawUI();
	void DrawEditorUI();

	void AskToQuit();
	void OnSceneChanged();

	// GLFW callbacks: static, they retrieve the App through the window user pointer
	static void OnFramebufferSize(GLFWwindow* window, int width, int height);
	static void OnFileDrop(GLFWwindow* window, int count, const char** paths);

	static constexpr int DEFAULT_WIDTH = 1280;
	static constexpr int DEFAULT_HEIGHT = 720;

	// An exported game: no editor, only one scene
	bool m_standalone = false;
	std::string m_title = "BaseOpenGL CCC";
	std::string m_firstScene = "testing_ground"; // in resources/scenes

	GLFWwindow* m_window = nullptr;
	int m_width = DEFAULT_WIDTH;
	int m_height = DEFAULT_HEIGHT;

	Input::InputManager m_input;
	LowRenderer::Camera m_camera;
	Gameplay::GameSimulation m_game;
	Audio::AudioManager m_audio;
	Gameplay::GameAudio m_gameAudio{ m_audio };

	// Pointers, because they hold OpenGL objects: created after the context, destroyed before it
	std::unique_ptr<Resources::ResourcesManager> m_resources;
	std::unique_ptr<Resources::SceneManager> m_scenes;
	std::shared_ptr<Resources::Shader> m_shader;
	std::unique_ptr<LowRenderer::RetroRenderer> m_retro;
	std::unique_ptr<LowRenderer::HaloRenderer> m_halo;

	States::AppStateMachine m_states;
	std::unique_ptr<States::AppContext> m_context;

	Export::GameExporter m_exporter;

	UI::DebugPanel m_panel;
	UI::PlayerPanel m_playerPanel;
	UI::RetroPanel m_retroPanel;
	UI::PrefabPanel m_prefabPanel;
	UI::ControlsPanel m_controlsPanel;

	float m_lastTime = 0.f;
	bool m_wireframe = false;
	bool m_fullscreen = false;
	bool m_imguiReady = false;
	bool m_quit = false;
};
