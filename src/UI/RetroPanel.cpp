#include "UI/RetroPanel.h"

#include "Core/Paths.h"
#include "Input/InputManager.h"
#include "Resources/Scene.h"
#include "Resources/ScenePresets.h"
#include "Resources/SceneSerializer.h"
#include "UI/RevertButton.h"

#include <imgui.h>

namespace UI
{
	// The looks of the program. They do not change the direction of the light.
	static std::vector<Core::Preset> GetBuiltInLooks()
	{
		std::vector<Core::Preset> looks;
		for (const Resources::ScenePreset& preset : Resources::GetScenePresets())
		{
			Resources::Scene scene;
			preset.m_apply(scene);
			Core::Json values = Resources::SceneSerializer::LookToJson(scene);
			values["light"].erase("direction");
			values["light"].erase("specular");
			looks.push_back({ preset.m_name, values });
		}
		return looks;
	}

	RetroPanel::RetroPanel()
		: m_presets("Look", "Changes the effects, the light, the fog and the background.\nSave the level to keep it, Reload to go back.",
			Core::GetPresetsDir() / "looks", GetBuiltInLooks())
	{
	}

	void RetroPanel::Draw(Resources::Scene& scene, const Resources::Scene& saved, const Input::InputManager& input)
	{
		if (!m_visible)
			return;

		LowRenderer::RetroSettings& settings = scene.m_settings.m_retro;
		using Retro = LowRenderer::RetroSettings;
		const Reverter<Retro> revert(settings, &saved.m_settings.m_retro);

		ImGui::SetNextWindowPos({ 340.f, 10.f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize({ 320.f, 600.f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);

		if (ImGui::Begin("Retro", nullptr, ImGuiWindowFlags_NoNavInputs))
		{
			ImGui::PushItemWidth(120.f);

			if (const std::optional<Core::Json> look = m_presets.Draw([&scene]() { return Resources::SceneSerializer::LookToJson(scene); }))
				m_presets.Apply([&]() { Resources::SceneSerializer::ReadLook(*look, scene); });
			ImGui::Separator();

			ImGui::Checkbox(("PS2 look (" + input.GetLabel(Input::Action::TOGGLE_RETRO) + ")###enabled").c_str(), &settings.m_enabled);
			revert(&Retro::m_enabled);
			ImGui::SameLine();
			if (ImGui::Button("PS2 values"))
				settings = LowRenderer::RetroSettings();

			ImGui::BeginDisabled(!settings.m_enabled);

			ImGui::SeparatorText("Image");
			ImGui::Checkbox("Low resolution", &settings.m_lowResolution);
			revert(&Retro::m_lowResolution);
			if (settings.m_lowResolution)
			{
				ImGui::SliderInt("Lines", &settings.m_lines, 120, 720);
				revert(&Retro::m_lines);
			}

			ImGui::Checkbox("Color loss", &settings.m_colorLoss);
			revert(&Retro::m_colorLoss);
			if (settings.m_colorLoss)
			{
				ImGui::SliderInt("Levels per channel", &settings.m_colorLevels, 2, 64);
				ImGui::SetItemTooltip("32 is the 15-bit color of the PS2.");
				revert(&Retro::m_colorLevels);
			}

			ImGui::Checkbox("Dithering", &settings.m_dithering);
			revert(&Retro::m_dithering);
			if (settings.m_dithering)
			{
				ImGui::SliderFloat("Dither strength", &settings.m_ditherStrength, 0.f, 4.f);
				ImGui::SetItemTooltip("Fewer levels per channel also makes the dots more visible.");
				revert(&Retro::m_ditherStrength);
			}

			ImGui::Checkbox("Bloom", &settings.m_bloom);
			revert(&Retro::m_bloom);
			if (settings.m_bloom)
			{
				ImGui::SliderFloat("Bloom intensity", &settings.m_bloomIntensity, 0.f, 2.f);
				revert(&Retro::m_bloomIntensity);
				ImGui::SliderFloat("Bloom threshold", &settings.m_bloomThreshold, 0.f, 1.f);
				revert(&Retro::m_bloomThreshold);
				ImGui::SliderInt("Bloom size", &settings.m_bloomSize, 1, 12);
				revert(&Retro::m_bloomSize);
				ImGui::SliderFloat("Lamp glow", &settings.m_lampGlow, 1.f, 20.f);
				ImGui::SetItemTooltip("Glow around the flames, without changing the rest of the image.");
				revert(&Retro::m_lampGlow);
			}

			ImGui::SeparatorText("Camera");
			ImGui::Checkbox("Miniature blur", &settings.m_lens);
			ImGui::SetItemTooltip("Blurs the far things, and the top and the bottom of the image,\nlike the photo of a small model.");
			revert(&Retro::m_lens);
			if (settings.m_lens)
			{
				ImGui::SliderFloat("Sharp until (m)", &settings.m_lensFocus, 1.f, 40.f);
				revert(&Retro::m_lensFocus);
				ImGui::SliderFloat("Blur strength", &settings.m_lensStrength, 0.f, 1.f);
				revert(&Retro::m_lensStrength);
			}
			ImGui::Checkbox("Color grading", &settings.m_grading);
			revert(&Retro::m_grading);
			if (settings.m_grading)
			{
				ImGui::SliderFloat("Saturation", &settings.m_saturation, 0.f, 2.f);
				revert(&Retro::m_saturation);
				ImGui::SliderFloat("Contrast", &settings.m_contrast, 0.5f, 1.8f);
				revert(&Retro::m_contrast);
				ImGui::SliderFloat("Dark corners", &settings.m_vignette, 0.f, 1.f);
				revert(&Retro::m_vignette);
			}

			ImGui::SeparatorText("TV");
			ImGui::Checkbox("Interlacing", &settings.m_interlacing);
			revert(&Retro::m_interlacing);
			if (settings.m_interlacing)
			{
				ImGui::SliderFloat("Interlacing intensity", &settings.m_interlacingIntensity, 0.f, 1.f);
				revert(&Retro::m_interlacingIntensity);
			}
			ImGui::Checkbox("Soft blur", &settings.m_tvBlur);
			revert(&Retro::m_tvBlur);
			if (settings.m_tvBlur)
			{
				ImGui::SliderFloat("Blur intensity", &settings.m_tvBlurIntensity, 0.f, 1.5f);
				revert(&Retro::m_tvBlurIntensity);
			}

			ImGui::SeparatorText("Objects");
			ImGui::Checkbox("Texture loss", &settings.m_textureLoss);
			revert(&Retro::m_textureLoss);
			if (settings.m_textureLoss)
			{
				ImGui::SliderInt("Texture size (px)", &settings.m_textureSize, 8, 512);
				revert(&Retro::m_textureSize);
				ImGui::SliderInt("Texture colors", &settings.m_textureColors, 2, 32);
				ImGui::SetItemTooltip("Levels per channel.");
				revert(&Retro::m_textureColors);
				ImGui::SliderFloat("Mipmap bias", &settings.m_mipBias, -3.f, 3.f);
				ImGui::SetItemTooltip("Negative: distant textures shimmer. Positive: they get blurry sooner.");
				revert(&Retro::m_mipBias);
			}

			ImGui::BeginDisabled(settings.m_textureLoss);
			ImGui::Checkbox("Pixel textures", &settings.m_pixelTextures);
			ImGui::EndDisabled();
			ImGui::SetItemTooltip("Square pixels up close. Not with the texture loss.");
			revert(&Retro::m_pixelTextures);

			ImGui::Checkbox("Vertex lighting", &settings.m_vertexLighting);
			revert(&Retro::m_vertexLighting);

			ImGui::Checkbox("Fog", &settings.m_fog);
			revert(&Retro::m_fog);
			if (settings.m_fog)
			{
				ImGui::SliderFloat("Fog intensity", &settings.m_fogIntensity, 0.f, 1.f);
				revert(&Retro::m_fogIntensity);
				ImGui::SliderFloat("Fog start (m)", &settings.m_fogStart, 0.f, 100.f);
				revert(&Retro::m_fogStart);
				ImGui::SliderFloat("Fog end (m)", &settings.m_fogEnd, 1.f, 200.f);
				revert(&Retro::m_fogEnd);
			}

			ImGui::SeparatorText("PS1 extras");
			ImGui::Checkbox("Vertex wobble", &settings.m_wobble);
			revert(&Retro::m_wobble);
			if (settings.m_wobble)
			{
				ImGui::SliderFloat("Wobble size (px)", &settings.m_wobbleSize, 0.5f, 10.f);
				revert(&Retro::m_wobbleSize);
			}
			ImGui::Checkbox("Texture warp", &settings.m_textureWarp);
			revert(&Retro::m_textureWarp);
			if (settings.m_textureWarp)
			{
				ImGui::SliderFloat("Warp amount", &settings.m_textureWarpAmount, 0.f, 1.f);
				revert(&Retro::m_textureWarpAmount);
			}

			ImGui::EndDisabled();
			ImGui::PopItemWidth();
		}
		ImGui::End();
	}
}
