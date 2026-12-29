#pragma once

#include "LowRenderer/Gpu.h"
#include "LowRenderer/Framebuffer.h"
#include "LowRenderer/RetroSettings.h"

#include <glm/glm.hpp>

#include <memory>

namespace Resources
{
	class ResourcesManager;
	class Shader;
}

namespace LowRenderer
{
	// Draws the scene in a small image, then turns it into a PS2 picture on the screen:
	// scene -> lens -> bloom -> color loss and dithering -> TV (upscale, blur, interlacing)
	class RetroRenderer
	{
	public:
		explicit RetroRenderer(Resources::ResourcesManager& resources);
		~RetroRenderer();

		RetroRenderer(const RetroRenderer&) = delete;
		RetroRenderer& operator=(const RetroRenderer&) = delete;

		// Call before drawing the scene, also when the effect is disabled (everything is then turned off)
		void Begin(const RetroSettings& settings, const Resources::Shader& sceneShader,
			const glm::vec3& fogColor, int screenWidth, int screenHeight);

		// Call after drawing the scene. "time" in seconds.
		void End(const RetroSettings& settings, int screenWidth, int screenHeight, double time);

	private:
		// "result" receives the parts of "source" brighter than the threshold (0: everything), blurred
		void ReduceAndBlur(const Framebuffer& source, Framebuffer& result, Framebuffer& temporary,
			int downscale, float threshold, int passes) const;
		void DrawFullscreen(const Resources::Shader& shader) const;

		std::shared_ptr<Resources::Shader> m_bloomShader;
		std::shared_ptr<Resources::Shader> m_lensShader;
		std::shared_ptr<Resources::Shader> m_colorShader;
		std::shared_ptr<Resources::Shader> m_screenShader;

		Framebuffer m_scene{ true };
		Framebuffer m_color{ false };
		Framebuffer m_lens{ false };
		Framebuffer m_lensA{ false };
		Framebuffer m_lensB{ false };
		Framebuffer m_bloomA{ false };
		Framebuffer m_bloomB{ false };
		Gpu::Geometry m_noVertices; // the shaders make them
	};
}
