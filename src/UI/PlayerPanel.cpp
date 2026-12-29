#include "UI/PlayerPanel.h"

#include "Audio/AudioManager.h"
#include "Core/JsonFields.h"
#include "Core/Paths.h"
#include "Input/InputManager.h"
#include "Resources/SceneSerializer.h"
#include "UI/Crosshair.h"
#include "UI/GameStyle.h"
#include "UI/RevertButton.h"
#include "UI/SoundPicker.h"

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <string>

namespace UI
{
	// The sensitivity is not in the level: it is a preference of the person, with the keys
	static Core::Json GetController(const Resources::GameSettings& settings, const Input::InputManager& input)
	{
		Core::Json json = Resources::SceneSerializer::ControllerToJson(settings);
		json["mouseSensitivity"] = Core::Round(input.m_sensitivity);
		return json;
	}

	static std::vector<Core::Preset> GetBuiltInControllers()
	{
		Core::Json csgo = Resources::SceneSerializer::ControllerToJson(Resources::GameSettings());
		csgo.erase("tickRate");
		csgo.erase("fov");
		return { { "CS:GO", csgo } };
	}

	PlayerPanel::PlayerPanel()
		: m_presets("Controller", "Movement, camera, FOV, tick rate and mouse sensitivity. Not the keys.\nSave the level to keep it, Reload to go back.",
			Core::GetPresetsDir() / "controllers", GetBuiltInControllers())
	{
	}

	bool PlayerPanel::Draw(Resources::GameSettings& settings, const Resources::GameSettings& saved, Input::InputManager& input,
		Audio::AudioManager& audio, bool editing)
	{
		if (!m_visible)
			return false;

		bool togglePlay = false;

		ImGui::SetNextWindowPos({ ImGui::GetIO().DisplaySize.x - 350.f, 10.f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize({ 340.f, 600.f }, ImGuiCond_FirstUseEver);

		// NoNavInputs: Tab must not start editing a field, it frees the mouse
		if (ImGui::Begin("Player", nullptr, ImGuiWindowFlags_NoNavInputs))
		{
			ImGui::PushItemWidth(140.f);

			const std::string playLabel = std::string(editing ? "Play" : "Back to the editor") + " (" + input.GetLabel(Input::Action::TOGGLE_PLAY) + ")###play";
			togglePlay = ImGui::Button(playLabel.c_str());
			ImGui::TextDisabled("%s frees the mouse, %s uses, %s respawns", input.GetLabel(Input::Action::FREE_MOUSE).c_str(),
				input.GetLabel(Input::Action::USE).c_str(), input.GetLabel(Input::Action::RESPAWN).c_str());

			using Move = Physics::MovementSettings;
			using View = LowRenderer::CameraEffectsSettings;
			Move& move = settings.m_movement;
			View& view = settings.m_camera;
			const Reverter<Move> revertMove(move, &saved.m_movement);
			const Reverter<View> revertView(view, &saved.m_camera);
			const Reverter<Resources::GameSettings> revertSettings(settings, &saved);

			if (const std::optional<Core::Json> values = m_presets.Draw([&]() { return GetController(settings, input); }))
			{
				m_presets.Apply([&]()
				{
					float sensitivity = input.m_sensitivity;
					Core::Read(*values, "mouseSensitivity", sensitivity);
					Resources::SceneSerializer::ReadController(*values, settings);
					if (sensitivity != input.m_sensitivity)
					{
						input.m_sensitivity = std::clamp(sensitivity, 0.01f, 100.f);
						input.Save();
					}
				});
			}

			ImGui::SeparatorText("Bunny hopping");
			ImGui::Checkbox("CS:GO strict", &move.m_strictBhop);
			ImGui::SetItemTooltip("On: speed is limited at each jump and landing tires you.\nOff: no limit, like community bhop servers.");
			revertMove(&Move::m_strictBhop);
			ImGui::Checkbox("Hold jump to hop", &move.m_autoBhop);
			ImGui::SetItemTooltip("Off: press the jump key, or scroll, just as you land.");
			revertMove(&Move::m_autoBhop);
			if (move.m_strictBhop)
			{
				ImGui::SliderFloat("Speed limit (x run)", &move.m_strictSpeedLimit, 1.f, 2.f);
				revertMove(&Move::m_strictSpeedLimit);
				ImGui::SliderFloat("Landing fatigue", &move.m_landingFatigue, 0.f, 0.6f);
				revertMove(&Move::m_landingFatigue);
				ImGui::SliderFloat("Fatigue time (s)", &move.m_fatigueDuration, 0.1f, 1.5f);
				revertMove(&Move::m_fatigueDuration);
			}

			ImGui::SeparatorText("Ground");
			ImGui::SliderFloat("Run speed (m/s)", &move.m_maxSpeed, 2.f, 15.f);
			revertMove(&Move::m_maxSpeed);
			ImGui::SliderFloat("Acceleration", &move.m_groundAccel, 1.f, 20.f);
			revertMove(&Move::m_groundAccel);
			ImGui::SliderFloat("Friction", &move.m_friction, 0.f, 15.f);
			revertMove(&Move::m_friction);
			ImGui::SliderFloat("Stop speed (m/s)", &move.m_stopSpeed, 0.f, 6.f);
			revertMove(&Move::m_stopSpeed);
			ImGui::SliderFloat("Walk factor", &move.m_walkFactor, 0.1f, 1.f);
			revertMove(&Move::m_walkFactor);
			ImGui::SliderFloat("Crouch factor", &move.m_crouchFactor, 0.1f, 1.f);
			revertMove(&Move::m_crouchFactor);
			ImGui::SliderFloat("Step height (m)", &move.m_stepHeight, 0.05f, 1.f);
			revertMove(&Move::m_stepHeight);

			ImGui::SeparatorText("Sprint");
			ImGui::TextDisabled("Hold %s while going forward", input.GetLabel(Input::Action::SPRINT).c_str());
			ImGui::SliderFloat("Sprint factor", &move.m_sprintFactor, 1.f, 3.f);
			ImGui::SetItemTooltip("Multiplies the run speed. 1: no sprint.");
			revertMove(&Move::m_sprintFactor);
			ImGui::SliderFloat("Sprint FOV (deg)", &view.m_sprintFov, -20.f, 40.f);
			ImGui::SetItemTooltip("Added to the FOV during a sprint.");
			revertView(&View::m_sprintFov);

			ImGui::SeparatorText("Air");
			ImGui::PushID("Air");
			ImGui::SliderFloat("Acceleration", &move.m_airAccel, 0.f, 150.f);
			ImGui::SetItemTooltip("CS:GO: 12. Bhop and surf servers: 100 and more.");
			revertMove(&Move::m_airAccel);
			ImGui::SliderFloat("Strafe cap (m/s)", &move.m_airSpeedCap, 0.f, 3.f);
			revertMove(&Move::m_airSpeedCap);
			ImGui::SliderFloat("Gravity (m/s2)", &move.m_gravity, 2.f, 40.f);
			revertMove(&Move::m_gravity);
			ImGui::SliderFloat("Jump speed (m/s)", &move.m_jumpSpeed, 4.5f, 15.f);
			revertMove(&Move::m_jumpSpeed);
			ImGui::PopID();

			ImGui::SeparatorText("Camera");
			ImGui::SliderFloat("FOV", &settings.m_fov, 30.f, 110.f);
			ImGui::SetItemTooltip("Vertical. 74 is the 90 of CS:GO.");
			revertSettings(&Resources::GameSettings::m_fov);
			ImGui::Checkbox("Show the speed", &settings.m_showSpeed);
			revertSettings(&Resources::GameSettings::m_showSpeed);
			ImGui::Checkbox("Dynamic camera", &view.m_enabled);
			revertView(&View::m_enabled);
			if (view.m_enabled)
			{
				ImGui::SliderFloat("Landing dip", &view.m_landingDip, 0.f, 0.6f);
				revertView(&View::m_landingDip);
				ImGui::SliderFloat("Bob height (m)", &view.m_bobHeight, 0.f, 0.08f, "%.3f");
				revertView(&View::m_bobHeight);
				ImGui::SliderFloat("Bob stride (m)", &view.m_bobStride, 1.f, 8.f);
				revertView(&View::m_bobStride);
				ImGui::SliderFloat("Strafe roll (deg)", &view.m_strafeRoll, 0.f, 6.f);
				revertView(&View::m_strafeRoll);
				ImGui::SliderFloat("Speed FOV (deg)", &view.m_speedFov, 0.f, 30.f);
				revertView(&View::m_speedFov);
			}

			using Steps = Gameplay::FootstepSettings;
			Steps& steps = settings.m_footsteps;
			const Reverter<Steps> revertSteps(steps, &saved.m_footsteps);
			ImGui::SeparatorText("Sound");
			float volume = audio.GetVolume() * 100.f;
			if (ImGui::SliderFloat("Volume of everything", &volume, 0.f, 100.f, "%.0f %%"))
				audio.SetVolume(volume / 100.f);
			if (ImGui::IsItemDeactivatedAfterEdit())
				audio.Save();
			ImGui::SetItemTooltip("The same as in the pause menu. It is for every level.");
			DrawSoundPicker("Footsteps", steps.m_file);
			ImGui::SetItemTooltip("One step, or several with a silence between them: they are\nseparated by themselves, and each one follows the head.");
			revertSteps(&Steps::m_file);
			ImGui::SliderFloat("Step volume", &steps.m_volume, 0.f, 2.f);
			revertSteps(&Steps::m_volume);
			ImGui::SliderFloat("Step variation", &steps.m_pitchVariation, 0.f, 0.3f);
			ImGui::SetItemTooltip("Each step is a little higher or lower.");
			revertSteps(&Steps::m_pitchVariation);
			ImGui::Checkbox("Louder when faster", &steps.m_followSpeed);
			revertSteps(&Steps::m_followSpeed);

			ImGui::SeparatorText("Mouse");
			ImGui::SliderFloat("Sensitivity (CS:GO)", &input.m_sensitivity, 0.1f, 8.f);
			if (ImGui::IsItemDeactivatedAfterEdit())
				input.Save();
			ImGui::SetItemTooltip("The same as in the Controls panel. It is for every level.");

			ImGui::SeparatorText("Simulation");
			ImGui::TextUnformatted("Tick rate");
			ImGui::SameLine();
			ImGui::RadioButton("64", &settings.m_tickRate, 64);
			ImGui::SameLine();
			ImGui::RadioButton("128", &settings.m_tickRate, 128);
			revertSettings(&Resources::GameSettings::m_tickRate);

			if (ImGui::Button("CS:GO values"))
			{
				move = Move();
				view = View();
			}

			ImGui::PopItemWidth();
		}
		ImGui::End();

		return togglePlay;
	}

	void DrawPlayerHud(const Physics::CharacterController& player, const Resources::GameSettings& settings, bool mouseCaptured)
	{
		ImDrawList* draw = ImGui::GetBackgroundDrawList();
		const ImVec2 size = ImGui::GetIO().DisplaySize;
		const ImVec2 center(size.x * 0.5f, size.y * 0.5f);
		const ImU32 white = IM_COL32(255, 255, 255, 230);

		DrawCrosshair(*draw, center, settings.m_crosshair);

		const auto drawCentered = [&](const char* text, float y, float fontSize)
		{
			const float width = ImGui::CalcTextSize(text).x * fontSize / ImGui::GetFontSize();
			draw->AddText(ImGui::GetFont(), fontSize, { center.x - width * 0.5f, y }, white, text);
		};

		if (settings.m_showSpeed)
		{
			char text[64];
			std::snprintf(text, sizeof(text), "%.0f u/s", static_cast<double>(player.GetHorizontalSpeed() / Physics::SOURCE_UNIT));
			drawCentered(text, size.y - Scaled(70.f), Scaled(28.f));
		}

		if (!mouseCaptured)
			drawCentered("Click on the scene to take the mouse back", size.y - Scaled(100.f), Scaled(17.f));
	}
}
