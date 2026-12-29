#include "Gameplay/BookSpines.h"

#include "Core/Paths.h"
#include "Gameplay/PixelText.h"

#include <algorithm>

namespace Gameplay
{
	static constexpr const char* BOOKS_FILE = "models/books.png";
	static constexpr int MARGIN = 15; // pixels, above and below the title

	std::vector<std::string> GetBookSpinesFiles()
	{
		std::vector<std::string> files = GetFontFiles();
		files.push_back(BOOKS_FILE);
		return files;
	}

	// Written from top to bottom: the head of the letters is on the right
	static void DrawTitle(Resources::Pixels& image, int cellX, int cellY, const std::string& title)
	{
		const PixelText text = LayoutText(title, BookGrid::CELL_HEIGHT - 2 * MARGIN);

		// Light letters on a dark book, dark letters on a light one
		const unsigned char* cover = image.Get(cellX + BookGrid::CELL_WIDTH / 2, cellY + BookGrid::CELL_HEIGHT / 2);
		const bool isDark = cover[0] * 3 + cover[1] * 6 + cover[2] < 1300;
		const unsigned char ink[3] = { static_cast<unsigned char>(isDark ? 255 : 38), static_cast<unsigned char>(isDark ? 240 : 22), static_cast<unsigned char>(isDark ? 205 : 18) };

		const int right = cellX + (BookGrid::CELL_WIDTH + text.GetHeight()) / 2 - 1;
		ForEachPixel(text, [&](size_t line, int along, int down)
		{
			const int x = right - down;
			const int y = cellY + (BookGrid::CELL_HEIGHT - text.GetLength(line)) / 2 + along;
			if (image.Contains(x, y) && x > cellX && x < cellX + BookGrid::CELL_WIDTH - 1)
				std::copy_n(ink, 3, image.Get(x, y));
		});
	}

	std::shared_ptr<Resources::Texture> CreateBookSpines(const std::vector<std::string>& titles)
	{
		Resources::Pixels image = Resources::LoadPixels(Core::GetResourcesDir() / BOOKS_FILE);
		if (image.m_width < BookGrid::COLUMNS * BookGrid::CELL_WIDTH || image.m_height < BookGrid::ROWS * BookGrid::CELL_HEIGHT)
			return nullptr;

		const int count = std::min(static_cast<int>(titles.size()), BookGrid::COUNT);
		for (int i = 0; i < count; ++i)
			DrawTitle(image, i % BookGrid::COLUMNS * BookGrid::CELL_WIDTH, i / BookGrid::COLUMNS * BookGrid::CELL_HEIGHT, titles[static_cast<size_t>(i)]);
		return std::make_shared<Resources::Texture>(image);
	}
}
