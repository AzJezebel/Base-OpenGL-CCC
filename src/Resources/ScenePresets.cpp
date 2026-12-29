#include "Resources/ScenePresets.h"

#include "Resources/Scene.h"

namespace Resources
{
	// Common to all of them: the images stay readable
	static LowRenderer::RetroSettings GetClearSettings()
	{
		LowRenderer::RetroSettings retro;
		retro.m_textureLoss = false;
		retro.m_vertexLighting = false;
		retro.m_interlacing = false;
		retro.m_tvBlur = false;
		return retro;
	}

	static void SetFog(LowRenderer::RetroSettings& retro, float start, float end, float intensity)
	{
		retro.m_fogStart = start;
		retro.m_fogEnd = end;
		retro.m_fogIntensity = intensity;
	}

	static void SetBloom(LowRenderer::RetroSettings& retro, float threshold, float intensity)
	{
		retro.m_bloomThreshold = threshold;
		retro.m_bloomIntensity = intensity;
	}

	static void SetLight(Scene& scene, const glm::vec3& color, float ambient, float diffuse, const glm::vec3& background)
	{
		scene.m_light.m_color = color;
		scene.m_light.m_ambient = ambient;
		scene.m_light.m_diffuse = diffuse;
		scene.m_backgroundColor = background; // also the color of the fog
	}

	static void ApplyTorchlight(Scene& scene)
	{
		LowRenderer::RetroSettings& retro = scene.m_settings.m_retro = GetClearSettings();
		retro.m_lines = 720;
		retro.m_colorLevels = 64;
		SetBloom(retro, 0.8f, 0.35f);
		SetFog(retro, 16.f, 80.f, 0.75f);
		SetLight(scene, { 1.f, 0.86f, 0.7f }, 0.27f, 0.13f, { 0.05f, 0.035f, 0.025f });
	}

	static void ApplyDustyLibrary(Scene& scene)
	{
		LowRenderer::RetroSettings& retro = scene.m_settings.m_retro = GetClearSettings();
		retro.m_lines = 480;
		retro.m_colorLevels = 32;
		retro.m_ditherStrength = 1.2f;
		retro.m_tvBlur = true;
		retro.m_tvBlurIntensity = 0.25f;
		SetBloom(retro, 0.55f, 0.6f);
		SetFog(retro, 1.f, 34.f, 0.85f);
		SetLight(scene, { 1.f, 0.9f, 0.72f }, 0.34f, 0.16f, { 0.36f, 0.275f, 0.175f });
	}

	static void ApplyOldTape(Scene& scene)
	{
		LowRenderer::RetroSettings& retro = scene.m_settings.m_retro = GetClearSettings();
		retro.m_lines = 360;
		retro.m_colorLevels = 20;
		retro.m_ditherStrength = 1.4f;
		retro.m_interlacing = true;
		retro.m_interlacingIntensity = 0.45f;
		retro.m_tvBlur = true;
		retro.m_tvBlurIntensity = 0.8f;
		SetBloom(retro, 0.5f, 0.7f);
		SetFog(retro, 6.f, 50.f, 0.8f);
		SetLight(scene, { 0.93f, 0.95f, 0.86f }, 0.36f, 0.16f, { 0.1f, 0.105f, 0.09f });
	}

	static void ApplyForgottenCrypt(Scene& scene)
	{
		LowRenderer::RetroSettings& retro = scene.m_settings.m_retro = GetClearSettings();
		retro.m_lines = 448;
		retro.m_colorLevels = 28;
		retro.m_wobble = true;
		retro.m_wobbleSize = 1.f;
		SetBloom(retro, 0.6f, 0.6f);
		SetFog(retro, 3.f, 32.f, 0.95f);
		SetLight(scene, { 0.75f, 0.82f, 1.f }, 0.16f, 0.08f, { 0.02f, 0.022f, 0.03f });
	}

	// ---- Pixel art in 3D: square pixels, wide glow, and the blur of a small model ----

	static LowRenderer::RetroSettings GetDioramaSettings()
	{
		LowRenderer::RetroSettings retro = GetClearSettings();
		retro.m_lines = 540;
		retro.m_colorLevels = 64;
		retro.m_ditherStrength = 0.6f;
		retro.m_pixelTextures = true;
		SetBloom(retro, 0.38f, 1.1f);
		retro.m_bloomSize = 5;
		retro.m_lampGlow = 7.f;
		retro.m_lens = true;
		retro.m_lensFocus = 9.f;
		retro.m_lensStrength = 0.9f;
		retro.m_grading = true;
		retro.m_saturation = 1.2f;
		retro.m_contrast = 1.12f;
		retro.m_vignette = 0.55f;
		return retro;
	}

	static void ApplyPixelDiorama(Scene& scene)
	{
		LowRenderer::RetroSettings& retro = scene.m_settings.m_retro = GetDioramaSettings();
		SetFog(retro, 10.f, 60.f, 0.7f);
		// Cold shadows against the warm torches
		SetLight(scene, { 0.72f, 0.82f, 1.f }, 0.33f, 0.18f, { 0.07f, 0.09f, 0.16f });
	}

	static void ApplyLanternInn(Scene& scene)
	{
		LowRenderer::RetroSettings& retro = scene.m_settings.m_retro = GetDioramaSettings();
		SetBloom(retro, 0.45f, 1.5f);
		retro.m_lampGlow = 9.f;
		retro.m_bloomSize = 4;
		retro.m_lensFocus = 7.f;
		retro.m_lensStrength = 1.f;
		retro.m_saturation = 1.12f;
		retro.m_contrast = 1.08f;
		retro.m_vignette = 0.65f;
		SetFog(retro, 6.f, 45.f, 0.75f);
		SetLight(scene, { 1.f, 0.8f, 0.58f }, 0.5f, 0.22f, { 0.2f, 0.1f, 0.055f });
	}

	static void ApplyMoonlitRuins(Scene& scene)
	{
		LowRenderer::RetroSettings& retro = scene.m_settings.m_retro = GetDioramaSettings();
		retro.m_lines = 480;
		SetBloom(retro, 0.45f, 1.7f);
		retro.m_lampGlow = 11.f;
		retro.m_bloomSize = 4;
		retro.m_lensFocus = 8.f;
		retro.m_lensStrength = 1.f;
		retro.m_saturation = 1.2f;
		retro.m_contrast = 1.1f;
		retro.m_vignette = 0.7f;
		SetFog(retro, 5.f, 38.f, 0.85f);
		SetLight(scene, { 0.46f, 0.66f, 1.f }, 0.47f, 0.22f, { 0.05f, 0.11f, 0.26f });
	}

	static void ApplyGoldenHour(Scene& scene)
	{
		LowRenderer::RetroSettings& retro = scene.m_settings.m_retro = GetDioramaSettings();
		retro.m_lines = 720;
		retro.m_ditherStrength = 0.4f;
		SetBloom(retro, 0.5f, 1.f);
		retro.m_bloomSize = 8;
		retro.m_lensFocus = 10.f;
		retro.m_lensStrength = 0.95f;
		retro.m_saturation = 1.05f;
		retro.m_contrast = 1.1f;
		retro.m_vignette = 0.4f;
		SetFog(retro, 4.f, 40.f, 0.8f);
		SetLight(scene, { 1.f, 0.85f, 0.62f }, 0.56f, 0.26f, { 0.84f, 0.63f, 0.4f });
	}

	const std::vector<ScenePreset>& GetScenePresets()
	{
		static const std::vector<ScenePreset> PRESETS = {
			{ "Lantern inn", "Pixel art in 3D, inside at night: amber light, strong glow around the torches, dark corners.", &ApplyLanternInn },
			{ "Moonlit ruins", "Pixel art in 3D, blue night: only the torches are warm, and the end of the room is lost in the mist.", &ApplyMoonlitRuins },
			{ "Golden hour", "Pixel art in 3D, late afternoon: bright, soft, with a golden haze far away.", &ApplyGoldenHour },
			{ "Pixel diorama", "Big square pixels, wide glow, warm torches in cold shadows, and the blur of a small model.\nMade for the pixel textures (styles from Stone keep to Forest library).", &ApplyPixelDiorama },
			{ "Torchlight", "Clean and dark, with warm light.", &ApplyTorchlight },
			{ "Dusty library", "Golden dust in the air, soft glow, old screen.", &ApplyDustyLibrary },
			{ "Old tape", "Faded video tape: lines, blur and few colors.", &ApplyOldTape },
			{ "Forgotten crypt", "Almost no light, cold, and the end of the room disappears.", &ApplyForgottenCrypt },
		};
		return PRESETS;
	}
}
