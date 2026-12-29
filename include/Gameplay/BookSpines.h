#pragma once

#include "Resources/Texture.h"

#include <memory>
#include <string>
#include <vector>

namespace Gameplay
{
	// The texture of the books of a shelf: resources/models/books.png, with a title on the first books.
	// The image is a grid with one cell for each book, see BookGrid.
	std::shared_ptr<Resources::Texture> CreateBookSpines(const std::vector<std::string>& titles);

	// Same values in the image and in the models
	struct BookGrid
	{
		static constexpr int COLUMNS = 10;
		static constexpr int ROWS = 2;
		static constexpr int CELL_WIDTH = 24; // pixels
		static constexpr int CELL_HEIGHT = 192;
		static constexpr int COUNT = COLUMNS * ROWS;
	};

	// Read by CreateBookSpines, relative to resources/, for the export
	std::vector<std::string> GetBookSpinesFiles();
}
