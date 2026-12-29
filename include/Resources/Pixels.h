#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

namespace Resources
{
	// Image in memory, to draw in it before making a texture. The first row is the top.
	struct Pixels
	{
		int m_width = 0;
		int m_height = 0;
		std::vector<unsigned char> m_rgba;

		bool Contains(int x, int y) const { return x >= 0 && y >= 0 && x < m_width && y < m_height; }
		unsigned char* Get(int x, int y) { return &m_rgba[(static_cast<size_t>(y) * static_cast<size_t>(m_width) + static_cast<size_t>(x)) * 4]; }
		const unsigned char* Get(int x, int y) const { return const_cast<Pixels*>(this)->Get(x, y); }
	};

	Pixels LoadPixels(const std::filesystem::path& path); // width 0 if it cannot be read
}
