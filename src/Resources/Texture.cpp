#include "Resources/Texture.h"

#include "Core/Files.h"
#include "LowRenderer/Gpu.h"

#define STB_IMAGE_IMPLEMENTATION
#ifdef _MSC_VER
#pragma warning(push, 0)
#endif
#include <stb_image.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif

#include <algorithm>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace Resources
{
	Texture::Texture(const std::filesystem::path& path)
	{
		const std::optional<std::string> file = Core::ReadFile(path);
		if (!file || !Load(reinterpret_cast<const unsigned char*>(file->data()), file->size()))
			std::cerr << "[Texture] Couldn't load " << path.u8string() << " : " << (file ? stbi_failure_reason() : "file not found") << std::endl;
	}

	Texture::Texture(const unsigned char* fileData, size_t size)
	{
		if (!Load(fileData, size))
			std::cerr << "[Texture] Couldn't load an embedded texture : " << stbi_failure_reason() << std::endl;
	}

	Texture::Texture(const Pixels& pixels)
		: m_width(pixels.m_width), m_height(pixels.m_height)
	{
		if (m_width == 0 || m_height == 0)
			return;

		// The other way up, as OpenGL expects
		const size_t rowSize = static_cast<size_t>(m_width) * 4;
		std::vector<unsigned char> flipped(pixels.m_rgba.size());
		for (size_t y = 0; y < static_cast<size_t>(m_height); ++y)
			std::copy_n(&pixels.m_rgba[y * rowSize], rowSize, &flipped[(static_cast<size_t>(m_height) - 1 - y) * rowSize]);
		Upload(flipped.data());
	}

	bool Texture::Load(const unsigned char* fileData, size_t size)
	{
		// OpenGL expects the first row at the bottom of the image
		stbi_set_flip_vertically_on_load(true);
		int channels = 0;
		unsigned char* pixels = stbi_load_from_memory(fileData, static_cast<int>(size), &m_width, &m_height, &channels, STBI_rgb_alpha);
		if (pixels == nullptr)
			return false;

		Upload(pixels);
		stbi_image_free(pixels);
		return true;
	}

	Pixels LoadPixels(const std::filesystem::path& path)
	{
		Pixels result;
		const std::optional<std::string> file = Core::ReadFile(path);
		if (!file)
			return result;

		stbi_set_flip_vertically_on_load(false);
		int channels = 0;
		unsigned char* pixels = stbi_load_from_memory(reinterpret_cast<const unsigned char*>(file->data()), static_cast<int>(file->size()),
			&result.m_width, &result.m_height, &channels, STBI_rgb_alpha);
		if (pixels == nullptr)
			return {};

		result.m_rgba.assign(pixels, pixels + static_cast<size_t>(result.m_width) * static_cast<size_t>(result.m_height) * 4);
		stbi_image_free(pixels);
		return result;
	}

	Texture::~Texture()
	{
		LowRenderer::Gpu::DeleteTexture(m_ID);
	}

	void Texture::Upload(const unsigned char* pixels)
	{
		using namespace LowRenderer;
		m_ID = Gpu::CreateTexture(Gpu::TextureFormat::COLOR, m_width, m_height, pixels, true);
		SetRepeat(true);
	}

	void Texture::SetRepeat(bool repeat)
	{
		LowRenderer::Gpu::SetTextureRepeat(m_ID, repeat);
	}

	void Texture::Bind(unsigned int unit) const
	{
		LowRenderer::Gpu::BindTexture(unit, m_ID);
	}

	Pixels Texture::ReadSmall(int maxSize) const
	{
		Pixels result;
		if (m_ID == 0)
			return result;

		// The first mipmap that is small enough
		int level = 0;
		result.m_width = m_width;
		result.m_height = m_height;
		while (std::max(result.m_width, result.m_height) > maxSize)
		{
			++level;
			result.m_width = std::max(m_width >> level, 1);
			result.m_height = std::max(m_height >> level, 1);
		}

		const size_t rowSize = static_cast<size_t>(result.m_width) * 4;
		const std::vector<unsigned char> rows = LowRenderer::Gpu::ReadTexture(m_ID, level, result.m_width, result.m_height);

		// OpenGL starts at the bottom
		result.m_rgba.reserve(rows.size());
		for (size_t row = static_cast<size_t>(result.m_height); row-- > 0;)
			result.m_rgba.insert(result.m_rgba.end(), rows.begin() + static_cast<std::ptrdiff_t>(row * rowSize), rows.begin() + static_cast<std::ptrdiff_t>((row + 1) * rowSize));
		return result;
	}
}
