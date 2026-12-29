#include "App.h"

#include "Core/Debug/GLDebug.h"
#include "Core/JsonFile.h"
#include "Core/Paths.h"
#include "Core/Platform.h"
#include "Resources/ImageImport.h"
#include "States/EditorState.h"
#include "States/LevelCompleteState.h"
#include "States/PanelState.h"
#include "States/PausedState.h"
#include "States/PlayingState.h"
#include "UI/Fonts.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <algorithm>
#include <exception>
#include <iostream>
#include <optional>
#include <vector>

static App* GetApp(GLFWwindow* window)
{
	return static_cast<App*>(glfwGetWindowUserPointer(window));
}

App::~App()
{
	Shutdown();
}

int App::Run()
{
	if (!Init())
	{
		if (m_standalone)
			Core::Platform::ShowError("The game could not start. It needs a graphics card with OpenGL 4.1.\nDetails are in " + Core::GetLogFile().u8string());
		return -1;
	}

	while (!m_quit)
	{
		m_input.BeginFrame();
		glfwPollEvents();

		if (glfwWindowShouldClose(m_window))
		{
			glfwSetWindowShouldClose(m_window, GLFW_FALSE);
			AskToQuit();
		}

		// Changes of scene and of state happen here only, never in the middle of a frame
		if (m_scenes->ApplyRequest())
		{
			OnSceneChanged();
		}
		else if (m_scenes->GetCurrentFile().empty() && m_standalone)
		{
			Core::Platform::ShowError("The level could not be loaded.\n" + m_scenes->GetStatus());
			return -1;
		}
		m_states.ApplyRequest();

		Update();
		Render();

		glfwSwapBuffers(m_window);
	}

	return 0;
}

// ---- Init / Shutdown -------------------------------------------------------

bool App::Init()
{
	m_standalone = Core::IsStandalone();
	if (m_standalone && !ReadGameFile())
		return false;

	if (!InitWindow())
		return false;

	InitImGui();

	m_resources = std::make_unique<Resources::ResourcesManager>();
	m_scenes = std::make_unique<Resources::SceneManager>(*m_resources);

	const std::filesystem::path shaders = Core::GetResourcesDir() / "shaders";
	m_shader = m_resources->LoadShader(shaders / "VertexShader.glsl", shaders / "FragmentShader.glsl");
	m_retro = std::make_unique<LowRenderer::RetroRenderer>(*m_resources);

	m_halo = std::make_unique<LowRenderer::HaloRenderer>(*m_resources);

	m_scenes->RequestLoad(m_firstScene); // loaded before the first frame

	m_input.Load(Core::GetSettingsDir() / "input.json", Core::GetDefaultsDir() / "input.json");
	m_audio.Init(); // without sound card, the game is silent
	m_audio.Load(Core::GetSettingsDir() / "audio.json");
	InitStates();

	glEnable(GL_DEPTH_TEST);

	m_lastTime = static_cast<float>(glfwGetTime());
	return true;
}

// Written by Export::GameExporter
bool App::ReadGameFile()
{
	try
	{
		const std::optional<std::string> text = Core::ReadTextFile(Core::GetGameFile());
		const Core::Json game = Core::JsonFromText(text.value_or(""));
		m_title = game.at("title").get<std::string>();
		m_firstScene = game.at("scene").get<std::string>();
		return true;
	}
	catch (const std::exception& error)
	{
		std::cerr << "[App] game.json: " << error.what() << std::endl;
		return false;
	}
}

bool App::InitWindow()
{
	glfwSetErrorCallback([](int code, const char* message)
	{
		std::cerr << "[GLFW] Error " << code << " : " << message << std::endl;
	});

	if (!glfwInit())
		return false;

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, LowRenderer::Gpu::OPENGL_MAJOR);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, LowRenderer::Gpu::OPENGL_MINOR);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE); // macOS asks for it
	glfwWindowHint(GLFW_SAMPLES, 4);
#ifndef NDEBUG
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

	glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); // until SetFullscreen

	m_window = glfwCreateWindow(DEFAULT_WIDTH, DEFAULT_HEIGHT, m_title.c_str(), nullptr, nullptr);
	if (m_window == nullptr)
	{
		std::cerr << "[App] Failed to create the window (OpenGL 4.1 is required)" << std::endl;
		return false;
	}

	if (m_standalone)
		SetWindowIcon();
	SetFullscreen(true);
	glfwShowWindow(m_window);

	glfwMakeContextCurrent(m_window);
	glfwSwapInterval(1); // VSync

	if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
	{
		std::cerr << "[App] Failed to initialize GLAD" << std::endl;
		return false;
	}

	std::cout << "[App] OpenGL " << glGetString(GL_VERSION) << " | " << glGetString(GL_RENDERER) << std::endl;

#ifndef NDEBUG
	Core::Debug::EnableGLDebugOutput();
#endif

	m_input.SetWindow(m_window);
	glfwSetWindowUserPointer(m_window, this);
	glfwSetFramebufferSizeCallback(m_window, OnFramebufferSize);
	glfwSetKeyCallback(m_window, [](GLFWwindow* window, int key, int, int action, int) { GetApp(window)->m_input.OnKey(key, action); });
	glfwSetMouseButtonCallback(m_window, [](GLFWwindow* window, int button, int action, int) { GetApp(window)->m_input.OnMouseButton(button, action); });
	glfwSetCursorPosCallback(m_window, [](GLFWwindow* window, double x, double y) { GetApp(window)->m_input.OnMouseMove(x, y); });
	glfwSetScrollCallback(m_window, [](GLFWwindow* window, double, double offset) { GetApp(window)->m_input.OnScroll(offset); });
	glfwSetDropCallback(m_window, OnFileDrop);

	// Mouse movement without the Windows acceleration, while the cursor is captured
	if (glfwRawMouseMotionSupported())
		glfwSetInputMode(m_window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

	// The framebuffer can be bigger than the window on high DPI screens
	glfwGetFramebufferSize(m_window, &m_width, &m_height);
	glViewport(0, 0, m_width, m_height);

	return true;
}

// In the title bar, the task bar and Alt+Tab
void App::SetWindowIcon()
{
	const Resources::Pixels icon = Resources::LoadPixels(Core::GetIconFile());
	if (icon.m_width == 0)
		return;

	std::vector<Resources::Pixels> sizes;
	for (const int size : { 16, 24, 32, 48, 64, 256 })
		sizes.push_back(Resources::ResizeIcon(icon, size));

	std::vector<GLFWimage> images;
	for (Resources::Pixels& image : sizes)
		images.push_back({ image.m_width, image.m_height, image.m_rgba.data() });
	glfwSetWindowIcon(m_window, static_cast<int>(images.size()), images.data());
}

// A window without borders over the whole screen, and not the exclusive mode of the graphics card: the file
// windows open above it, and it does not disappear when another window is used.
// It is one line higher than the screen: the graphics drivers give the exclusive mode, by themselves, to an OpenGL
// window that has exactly the size of the screen, and the file windows are then hidden behind the game.
void App::SetFullscreen(bool fullscreen)
{
	GLFWmonitor* monitor = glfwGetPrimaryMonitor();
	const GLFWvidmode* mode = monitor != nullptr ? glfwGetVideoMode(monitor) : nullptr;
	if (mode == nullptr)
		return;

	m_fullscreen = fullscreen;
	int x = 0;
	int y = 0;
	glfwGetMonitorPos(monitor, &x, &y);

	// On a Mac, a window without borders stays under the menu bar and the Dock
	if (fullscreen && Core::Platform::NeedsRealFullscreen())
	{
		glfwSetWindowMonitor(m_window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
		return;
	}

	glfwSetWindowAttrib(m_window, GLFW_DECORATED, fullscreen ? GLFW_FALSE : GLFW_TRUE);
	if (fullscreen)
		glfwSetWindowMonitor(m_window, nullptr, x, y, mode->width, mode->height + 1, GLFW_DONT_CARE);
	else
		glfwSetWindowMonitor(m_window, nullptr, x + (mode->width - DEFAULT_WIDTH) / 2, y + (mode->height - DEFAULT_HEIGHT) / 2,
			DEFAULT_WIDTH, DEFAULT_HEIGHT, GLFW_DONT_CARE);
}

void App::InitImGui()
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	UI::LoadFonts();
	ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true; // a click next to a slider must not move the panel
	if (m_standalone)
		ImGui::GetIO().IniFilename = nullptr; // no window positions to remember

	// true: ImGui chains itself after the callbacks we already installed
	ImGui_ImplGlfw_InitForOpenGL(m_window, true);
	ImGui_ImplOpenGL3_Init("#version 410 core");
	m_imguiReady = true;
}

void App::InitStates()
{
	using States::AppState;

	m_context = std::make_unique<States::AppContext>(States::AppContext{ m_states, m_input, m_camera, *m_scenes, m_game, m_audio, 1.f, true, false, false, {} });
	m_context->m_hasEditor = !m_standalone;
	if (m_standalone)
		m_controlsPanel.Hide(); // until it is opened from the pause menu

	m_states.Add(AppState::EDITOR, std::make_unique<States::EditorState>(*m_context));
	m_states.Add(AppState::PLAYING, std::make_unique<States::PlayingState>(*m_context));
	m_states.Add(AppState::PANEL, std::make_unique<States::PanelState>(*m_context));
	m_states.Add(AppState::PAUSED, std::make_unique<States::PausedState>(*m_context));
	m_states.Add(AppState::LEVEL_COMPLETE, std::make_unique<States::LevelCompleteState>(*m_context));
	m_states.Request(m_standalone ? AppState::PLAYING : AppState::EDITOR);
}

void App::Shutdown()
{
	m_audio.Shutdown();

	// OpenGL objects first, while the context is still alive
	m_game.Stop(m_camera);
	m_panel.m_exportPanel.ReleaseIcon();
	m_halo.reset();
	m_retro.reset();
	m_shader.reset();
	m_scenes.reset();
	m_resources.reset();

	if (m_imguiReady)
	{
		ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
		m_imguiReady = false;
	}

	if (m_window != nullptr)
	{
		glfwDestroyWindow(m_window);
		m_window = nullptr;
	}

	glfwTerminate();
}

// ---- Main loop -------------------------------------------------------------

void App::Update()
{
	const float currentTime = static_cast<float>(glfwGetTime());
	const float deltaTime = std::min(currentTime - m_lastTime, 0.25f); // long after a freeze or a file window
	m_lastTime = currentTime;

	const bool popupOpen = m_panel.m_scenesPanel.IsPopupOpen() || m_panel.m_exportPanel.IsPopupOpen();
	m_input.SetUiCapture(ImGui::GetIO().WantTextInput || popupOpen, ImGui::GetIO().WantCaptureMouse || popupOpen);

	if (m_input.WasPressed(Input::Action::TOGGLE_FULLSCREEN))
		SetFullscreen(!m_fullscreen);
	if (!m_standalone)
		UpdateGlobalActions();
	m_exporter.Update();
	m_states.Update(deltaTime);
	UpdateAudio(deltaTime);

	if (m_context->m_quit)
	{
		m_context->m_quit = false;
		AskToQuit();
	}
	if (m_context->m_showControls)
	{
		m_context->m_showControls = false;
		m_controlsPanel.OpenFromMenu();
	}
}

void App::UpdateAudio(float deltaTime)
{
	const bool paused = m_states.Is(States::AppState::PAUSED);
	if (!m_game.m_session.IsRunning())
		m_gameAudio.Stop();
	else if (!paused)
		m_gameAudio.Update(m_game, m_scenes->GetCurrent(), m_camera, deltaTime);
	m_audio.SetPaused(paused);
	m_audio.Update();
}

void App::UpdateGlobalActions()
{
	using Input::Action;
	using States::AppState;

	if (m_input.WasPressed(Action::TOGGLE_PLAY))
		m_states.Request(m_states.Is(AppState::EDITOR) ? AppState::PLAYING : AppState::EDITOR);
	if (m_input.WasPressed(Action::TOGGLE_WIREFRAME))
		m_wireframe = !m_wireframe;
	if (m_input.WasPressed(Action::TOGGLE_RETRO))
	{
		bool& enabled = m_scenes->GetCurrent().m_settings.m_retro.m_enabled;
		enabled = !enabled;
	}
	if (m_input.WasPressed(Action::RELOAD_SHADERS))
		m_resources->ReloadShaders();
	if (m_input.WasPressed(Action::TOGGLE_PANELS))
	{
		m_panel.ToggleVisible();
		m_playerPanel.ToggleVisible();
		m_retroPanel.ToggleVisible();
		m_prefabPanel.ToggleVisible();
		m_controlsPanel.ToggleVisible();
	}
}

void App::Render()
{
	// The size is 0 while the window is minimized
	if (m_width > 0 && m_height > 0)
	{
		const float aspectRatio = static_cast<float>(m_width) / static_cast<float>(m_height);
		const Resources::Scene& scene = m_scenes->GetCurrent();
		const glm::vec3& background = scene.m_backgroundColor;
		const LowRenderer::RetroSettings& retro = scene.m_settings.m_retro;

		m_context->m_aspectRatio = aspectRatio;

		m_retro->Begin(retro, *m_shader, background, m_width, m_height);

		glClearColor(background.r, background.g, background.b, 1.f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		scene.Draw(*m_shader, m_camera, aspectRatio, m_game.m_session.IsRunning() ? &m_game.m_session.GetLevel() : nullptr, m_wireframe);

		if (m_game.m_session.IsRunning())
		{
			const glm::vec3& eye = m_camera.GetPosition(); // smoother than the position of the player
			m_halo->Draw(m_game.m_session.GetHalo(), { eye.x, m_game.m_player.GetPosition().y, eye.z }, m_camera, aspectRatio);
		}

		m_retro->End(retro, m_width, m_height, glfwGetTime());
	}

	DrawUI();
}

void App::DrawUI()
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();

	if (!m_standalone)
		DrawEditorUI();

	if (!m_states.Is(States::AppState::PAUSED))
		m_controlsPanel.OnMenuClosed();
	m_controlsPanel.Draw(m_input);

	m_states.DrawUI();

	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void App::DrawEditorUI()
{
	using States::AppState;

	const bool editing = m_states.Is(AppState::EDITOR);
	Resources::GameSettings& settings = m_scenes->GetCurrent().m_settings;

	m_panel.Draw(*m_scenes, *m_resources, m_camera, m_input, m_exporter, m_wireframe, editing);
	if (const std::string prefab = m_panel.TakePrefabToEdit(); !prefab.empty())
		m_prefabPanel.Open(prefab);
	m_prefabPanel.Draw(m_scenes->GetCurrent(), *m_resources);
	m_retroPanel.Draw(m_scenes->GetCurrent(), m_scenes->GetSaved(), m_input);
	if (m_playerPanel.Draw(settings, m_scenes->GetSaved().m_settings, m_input, m_audio, editing))
		m_states.Request(editing ? AppState::PLAYING : AppState::EDITOR);

	m_panel.m_exportPanel.DrawPopup(*m_scenes, m_exporter);
	if (m_panel.m_scenesPanel.DrawPopups(*m_scenes))
		m_quit = true;
}

// The app closes at the end of the frame, or after the answer if the scene is not saved
void App::AskToQuit()
{
	if (m_standalone)
	{
		m_quit = true;
		return;
	}

	if (m_states.Is(States::AppState::PLAYING))
		m_states.Request(States::AppState::PAUSED);
	m_panel.m_scenesPanel.AskBeforeQuit();
}

void App::OnSceneChanged()
{
	m_panel.OnSceneChanged();
	m_retroPanel.OnSceneChanged();
	m_playerPanel.OnSceneChanged();

	const Resources::Scene& scene = m_scenes->GetCurrent();
	if (m_game.m_session.IsRunning())
	{
		// Same mode, new level
		m_game.Restart(scene, m_scenes->GetCurrentFile(), m_camera);
		if (m_states.Is(States::AppState::LEVEL_COMPLETE) || m_states.Is(States::AppState::PANEL))
			m_states.Request(States::AppState::PLAYING);
		return;
	}

	m_camera.SetPosition(scene.m_spawnPosition + glm::vec3(0.f, Physics::CharacterController::STAND_EYE, 0.f));
	m_camera.SetRotation(scene.m_spawnYaw, 0.f);
}

// ---- Callbacks -------------------------------------------------------------

void App::OnFramebufferSize(GLFWwindow* window, int width, int height)
{
	App* app = GetApp(window);
	app->m_width = width;
	app->m_height = height;
	glViewport(0, 0, width, height);
}

void App::OnFileDrop(GLFWwindow* window, int count, const char** paths)
{
	App* app = GetApp(window);

	if (app->m_states.Is(States::AppState::PANEL))
	{
		for (int i = 0; i < count; ++i)
			app->m_context->m_droppedFiles.push_back(std::filesystem::u8path(paths[i]));
		return;
	}
	if (app->m_standalone)
		return;

	for (int i = 0; i < count; ++i)
		app->m_scenes->GetCurrent().AddModelFile(*app->m_resources, std::filesystem::u8path(paths[i]),
			app->m_camera.GetPosition() + app->m_camera.GetFront() * 5.f);
}
