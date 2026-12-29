#pragma once

namespace LowRenderer
{
	// PS2 look. The defaults imitate the real console: 448 lines, 15-bit colors, small textures.
	struct RetroSettings
	{
		bool m_enabled = true;

		// ---- On the objects (VertexShader.glsl, FragmentShader.glsl) ----
		bool m_textureLoss = true;
		int m_textureSize = 128;            // the biggest side of a texture, in texels
		int m_textureColors = 16;           // levels per channel, imitates the small palettes
		float m_mipBias = -0.5f;            // negative: distant textures are sharper and shimmer

		bool m_pixelTextures = false;       // square pixels up close, instead of blurry ones

		bool m_vertexLighting = true;

		bool m_fog = true;
		float m_fogStart = 12.f;            // meters
		float m_fogEnd = 55.f;
		float m_fogIntensity = 0.85f;

		// PS1, not PS2
		bool m_wobble = false;
		float m_wobbleSize = 2.f;           // vertices snap to a grid of this many pixels
		bool m_textureWarp = false;
		float m_textureWarpAmount = 1.f;

		// ---- On the image (RetroColor.glsl, RetroBloom.glsl, RetroLens.glsl, RetroScreen.glsl) ----
		bool m_lowResolution = true;
		int m_lines = 448;

		bool m_colorLoss = true;
		int m_colorLevels = 32;             // per channel: 32 is 15-bit color
		bool m_dithering = true;
		float m_ditherStrength = 1.f;

		bool m_bloom = true;
		float m_bloomThreshold = 0.6f;
		float m_bloomIntensity = 0.45f;
		int m_bloomSize = 1;                // times it is blurred: the light spreads further
		float m_lampGlow = 1.f;             // brightness of the flames, only visible in their bloom

		// Not PS2: the look of recent pixel art games in 3D
		bool m_lens = false;                // blur far away and at the top and bottom of the image
		float m_lensFocus = 9.f;            // meters, sharp until there
		float m_lensStrength = 0.8f;
		bool m_grading = false;             // the three below
		float m_saturation = 1.f;
		float m_contrast = 1.f;
		float m_vignette = 0.f;             // dark corners

		bool m_interlacing = true;
		float m_interlacingIntensity = 0.35f;
		bool m_tvBlur = true;
		float m_tvBlurIntensity = 0.4f;
	};
}
