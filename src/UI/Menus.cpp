#include "UI/Menus.h"

#include "Audio/AudioManager.h"
#include "Core/JsonFile.h"
#include "Core/Paths.h"
#include "Input/InputManager.h"
#include "UI/GameStyle.h"

#include <imgui.h>

#include <string>

namespace UI
{
	// The libraries must be mentioned in the games that use them
	static void DrawLicensesPopup()
	{
		const ImVec2 screen = ImGui::GetMainViewport()->Size;
		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, { 0.5f, 0.5f });
		ImGui::SetNextWindowSize({ screen.x * 0.7f, screen.y * 0.8f });
		bool open = true;
		if (!ImGui::BeginPopupModal("Licenses", &open, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize))
			return;

		static const std::string TEXT = Core::ReadTextFile(Core::GetLicensesFile()).value_or("The file is missing.");
		ImGui::PushTextWrapPos(0.f);
		ImGui::TextUnformatted(TEXT.c_str(), TEXT.c_str() + TEXT.size());
		ImGui::PopTextWrapPos();
		ImGui::EndPopup();
	}

	MenuChoice DrawPauseMenu(const Input::InputManager& input, Audio::AudioManager& audio, bool withEditor, const std::string& saveMessage, bool saveFailed)
	{
		MenuChoice choice = MenuChoice::NONE;

		DimScreen();
		BeginMenu("Paused");
		if (DrawMenuButton("Resume", input.GetLabel(Input::Action::MENU_BACK)))
			choice = MenuChoice::RESUME;
		if (DrawMenuButton("Restart level", input.GetLabel(Input::Action::MENU_RESTART)))
			choice = MenuChoice::RESTART;
		if (DrawMenuButton("Controls"))
			choice = MenuChoice::CONTROLS;
		float volume = audio.GetVolume();
		if (DrawMenuSlider("Volume", volume))
			audio.SetVolume(volume);
		if (ImGui::IsItemDeactivated())
			audio.Save();
		if (DrawMenuButton("Save my configuration"))
			choice = MenuChoice::SAVE;
		if (saveMessage.empty()) // the tooltip would hide the message
			ImGui::SetItemTooltip("All the controls, the volume, and the room: paintings, titles, books, margins, heights, textures and size.");
		else
		{
			ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + Scaled(340.f));
			ImGui::TextColored(saveFailed ? ImVec4(1.f, 0.45f, 0.4f, 1.f) : ImVec4(0.6f, 0.9f, 0.6f, 1.f), "%s", saveMessage.c_str());
			ImGui::PopTextWrapPos();
		}
		if (withEditor && DrawMenuButton("Back to the editor"))
			choice = MenuChoice::EDITOR;
		if (DrawMenuButton("Licenses"))
			ImGui::OpenPopup("Licenses");
		DrawLicensesPopup();
		if (DrawMenuButton("Quit"))
			choice = MenuChoice::QUIT;
		EndMenu();

		return choice;
	}

	MenuChoice DrawLevelCompleteMenu(const Input::InputManager& input, float time, bool withEditor)
	{
		MenuChoice choice = MenuChoice::NONE;

		DimScreen();
		BeginMenu("Level complete");
		ImGui::Text("Time: %.1f s", static_cast<double>(time));
		if (DrawMenuButton("Play again", input.GetLabel(Input::Action::MENU_RESTART)))
			choice = MenuChoice::RESTART;
		if (withEditor && DrawMenuButton("Back to the editor", input.GetLabel(Input::Action::MENU_BACK)))
			choice = MenuChoice::EDITOR;
		if (!withEditor && DrawMenuButton("Quit"))
			choice = MenuChoice::QUIT;
		EndMenu();

		return choice;
	}
}
