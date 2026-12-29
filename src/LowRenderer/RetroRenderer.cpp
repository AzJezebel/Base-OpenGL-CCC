#include "LowRenderer/RetroRenderer.h"

#include "Core/Paths.h"
#include "LowRenderer/Camera.h"
#include "Resources/ResourcesManager.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>

namespace LowRenderer
{
	static constexpr int BLOOM_DOWNSCALE = 4;
	static constexpr double FIELDS_PER_SECOND = 60.0; // NTSC

	RetroRenderer::RetroRenderer(Resources::ResourcesManager& resources)
	{
		const std::filesystem::path shaders = Core::GetResourcesDir() / "shaders";
		m_bloomShader = resources.LoadShader(shaders / "RetroVertex.glsl", shaders / "RetroBloom.glsl");
		m_lensShader = resources.LoadShader(shaders / "RetroVertex.glsl", shaders / "RetroLens.glsl");
		m_colorShader = resources.LoadShader(shaders / "RetroVertex.glsl", shaders / "RetroColor.glsl");
		m_screenShader = resources.LoadShader(shaders / "RetroVertex.glsl", shaders / "RetroScreen.glsl");

		m_noVertices = Gpu::CreateEmptyGeometry();
	}

	RetroRenderer::~RetroRenderer()
	{
		Gpu::DeleteGeometry(m_noVertices);
	}

	void RetroRenderer::Begin(const RetroSettings& settings, const Resources::Shader& sceneShader,
		const glm::vec3& fogColor, int screenWidth, int screenHeight)
	{
		const bool enabled = settings.m_enabled;
		glm::vec2 renderSize(screenWidth, screenHeight);

		if (enabled)
		{
			// Never more lines than the window, and the same shape
			const int lines = settings.m_lowResolution ? std::min(settings.m_lines, screenHeight) : screenHeight;
			const int width = std::max(screenWidth * lines / screenHeight, 1);

			m_scene.Resize(width, lines);
			m_scene.Bind();
			renderSize = glm::vec2(width, lines);
		}

		sceneShader.SetBool("retro.textureLoss", enabled && settings.m_textureLoss);
		sceneShader.SetFloat("retro.textureSize", static_cast<float>(settings.m_textureSize));
		sceneShader.SetFloat("retro.textureColors", static_cast<float>(settings.m_textureColors));
		sceneShader.SetFloat("retro.mipBias", settings.m_mipBias);
		sceneShader.SetBool("retro.pixelTextures", enabled && settings.m_pixelTextures);
		sceneShader.SetBool("retro.vertexLighting", enabled && settings.m_vertexLighting);

		sceneShader.SetFloat("retro.lampGlow", enabled && settings.m_bloom ? settings.m_lampGlow : 1.f);
		sceneShader.SetFloat("retro.fogIntensity", enabled && settings.m_fog ? settings.m_fogIntensity : 0.f);
		sceneShader.SetFloat("retro.fogStart", settings.m_fogStart);
		sceneShader.SetFloat("retro.fogEnd", std::max(settings.m_fogEnd, settings.m_fogStart + 0.1f));
		sceneShader.SetVec3("retro.fogColor", fogColor);

		sceneShader.SetBool("retro.wobble", enabled && settings.m_wobble);
		sceneShader.SetVec3("retro.wobbleGrid", glm::vec3(renderSize * 0.5f / settings.m_wobbleSize, 0.f));
		sceneShader.SetFloat("retro.textureWarp", enabled && settings.m_textureWarp ? settings.m_textureWarpAmount : 0.f);
	}

	void RetroRenderer::End(const RetroSettings& settings, int screenWidth, int screenHeight, double time)
	{
		if (!settings.m_enabled)
			return;

		glDisable(GL_DEPTH_TEST);

		const int width = m_scene.GetWidth();
		const int height = m_scene.GetHeight();

		// 1. Lens: a blurred copy of the image, mixed with the sharp one
		const Framebuffer* image = &m_scene;
		if (settings.m_lens)
		{
			ReduceAndBlur(m_scene, m_lensA, m_lensB, 2, 0.f, 2);

			m_lens.Resize(width, height);
			m_lens.Bind();
			m_scene.BindTexture(0);
			m_lensA.BindTexture(1);
			m_scene.BindDepthTexture(2);
			m_lensShader->SetInt("scene", 0);
			m_lensShader->SetInt("blurred", 1);
			m_lensShader->SetInt("depth", 2);
			m_lensShader->SetVec3("planes", glm::vec3(Camera::NEAR_PLANE, Camera::FAR_PLANE, 0.f));
			m_lensShader->SetFloat("focus", settings.m_lensFocus);
			m_lensShader->SetFloat("strength", settings.m_lensStrength);
			DrawFullscreen(*m_lensShader);
			image = &m_lens;
		}

		// 2. Bloom: keep the bright parts in a smaller image, and blur it
		if (settings.m_bloom)
			ReduceAndBlur(*image, m_bloomA, m_bloomB, BLOOM_DOWNSCALE, settings.m_bloomThreshold, settings.m_bloomSize);

		// 3. Colors, color loss and dithering, at the low resolution so the dots have the size of a PS2 pixel
		m_color.Resize(width, height);
		m_color.Bind();
		image->BindTexture(0);
		if (settings.m_bloom)
			m_bloomA.BindTexture(1);
		m_colorShader->SetInt("scene", 0);
		m_colorShader->SetInt("bloom", 1);
		m_colorShader->SetFloat("bloomIntensity", settings.m_bloom ? settings.m_bloomIntensity : 0.f);
		m_colorShader->SetFloat("colorLevels", settings.m_colorLoss ? static_cast<float>(settings.m_colorLevels) : 256.f);
		m_colorShader->SetFloat("ditherStrength", settings.m_dithering ? settings.m_ditherStrength : 0.f);
		m_colorShader->SetFloat("saturation", settings.m_grading ? settings.m_saturation : 1.f);
		m_colorShader->SetFloat("contrast", settings.m_grading ? settings.m_contrast : 1.f);
		m_colorShader->SetFloat("vignette", settings.m_grading ? settings.m_vignette : 0.f);
		DrawFullscreen(*m_colorShader);

		// 4. The TV: to the window
		Gpu::BindFramebuffer(0, screenWidth, screenHeight);
		m_color.BindTexture(0);
		m_screenShader->SetInt("image", 0);
		m_screenShader->SetVec3("screenSize", glm::vec3(screenWidth, screenHeight, 0.f));
		m_screenShader->SetInt("field", static_cast<int>(std::fmod(time * FIELDS_PER_SECOND, 2.0)));
		m_screenShader->SetFloat("interlacing", settings.m_interlacing ? settings.m_interlacingIntensity : 0.f);
		m_screenShader->SetFloat("blur", settings.m_tvBlur ? settings.m_tvBlurIntensity : 0.f);
		DrawFullscreen(*m_screenShader);

		glEnable(GL_DEPTH_TEST);
	}

	void RetroRenderer::ReduceAndBlur(const Framebuffer& source, Framebuffer& result, Framebuffer& temporary,
		int downscale, float threshold, int passes) const
	{
		const int width = std::max(source.GetWidth() / downscale, 1);
		const int height = std::max(source.GetHeight() / downscale, 1);
		result.Resize(width, height);
		temporary.Resize(width, height);

		m_bloomShader->SetInt("source", 0);
		m_bloomShader->SetFloat("threshold", threshold);

		result.Bind();
		source.BindTexture(0);
		m_bloomShader->SetInt("stage", 0);
		DrawFullscreen(*m_bloomShader);

		// In both directions. Each time, the pixels are taken further.
		for (int pass = 0; pass < passes; ++pass)
		{
			m_bloomShader->SetFloat("spread", 1.f + 0.5f * static_cast<float>(pass));

			temporary.Bind();
			result.BindTexture(0);
			m_bloomShader->SetInt("stage", 1);
			DrawFullscreen(*m_bloomShader);

			result.Bind();
			temporary.BindTexture(0);
			m_bloomShader->SetInt("stage", 2);
			DrawFullscreen(*m_bloomShader);
		}
	}

	void RetroRenderer::DrawFullscreen(const Resources::Shader& shader) const
	{
		shader.Use();
		glBindVertexArray(m_noVertices.m_vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, 3);
	}
}
