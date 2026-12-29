#pragma once

#include "Resources/Pixels.h"

#include <functional>
#include <string>
#include <vector>

namespace Gameplay
{
	struct PixelFont;

	// A short text cut in one or two lines, to write it on an image: title of a book, plate of a painting...
	struct PixelText
	{
		const PixelFont* m_font = nullptr;
		std::vector<std::vector<int>> m_lines; // characters

		int GetLength(size_t line) const; // pixels
		int GetHeight() const;            // all the lines
	};

	// One line if it fits in maxLength pixels, else two smaller lines cut between two words
	PixelText LayoutText(const std::string& text, int maxLength);

	// Calls "draw" for each pixel of the letters: number of the line, distance from its start, distance
	// from the top of the first line. The caller chooses the place and the direction.
	void ForEachPixel(const PixelText& text, const std::function<void(size_t line, int along, int down)>& draw);

	// Images of the letters, relative to resources/, for the export
	std::vector<std::string> GetFontFiles();
}
