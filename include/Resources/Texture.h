#pragma once

#include "Resources/Pixels.h"

#include <cstddef>
#include <filesystem>

namespace Resources
{
	// 2D texture. Formats: png, jpg, bmp, tga...
	class Texture
	{
	public:
		explicit Texture(const std::filesystem::path& path);
		Texture(const unsigned char* fileData, size_t size); // image file already in memory (.glb models)
		explicit Texture(const Pixels& pixels);
		~Texture();

		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;

		bool IsValid() const { return m_ID != 0; }
		void Bind(unsigned int unit) const;
		Pixels ReadSmall(int maxSize) const; // a reduced copy, read back from the graphics card
		void SetRepeat(bool repeat); // false: no bleeding of the opposite border, for a picture shown once

		unsigned int GetID() const { return m_ID; }
		int GetWidth() const { return m_width; }
		int GetHeight() const { return m_height; }

	private:
		bool Load(const unsigned char* fileData, size_t size);
		void Upload(const unsigned char* pixels);

		unsigned int m_ID = 0;
		int m_width = 0;
		int m_height = 0;
	};
}
