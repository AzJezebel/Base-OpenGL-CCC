#include "Gameplay/PixelText.h"

#include "Core/Paths.h"

namespace Gameplay
{
	// Image of the characters 32 to 255 (Latin-1), 16 in each row
	struct PixelFont
	{
		const char* m_file;
		int m_width;
		int m_height;
	};
	static constexpr PixelFont BIG_FONT{ "fonts/books_big.png", 7, 13 };
	static constexpr PixelFont SMALL_FONT{ "fonts/books_small.png", 6, 10 };

	std::vector<std::string> GetFontFiles()
	{
		return { BIG_FONT.m_file, SMALL_FONT.m_file };
	}

	int PixelText::GetLength(size_t line) const
	{
		return static_cast<int>(m_lines[line].size()) * m_font->m_width;
	}

	int PixelText::GetHeight() const
	{
		return static_cast<int>(m_lines.size()) * m_font->m_height;
	}

	// From UTF-8 to the characters of the font. The others are replaced by a close one, or "?".
	static std::vector<int> ToCharacters(const std::string& text)
	{
		std::vector<int> characters;
		for (size_t i = 0; i < text.size();)
		{
			const unsigned char first = static_cast<unsigned char>(text[i]);
			const size_t length = first < 0x80 ? 1 : (first < 0xE0 ? 2 : (first < 0xF0 ? 3 : 4));
			int code = first < 0x80 ? first : first & (0xFF >> (length + 1));
			for (size_t k = 1; k < length && i + k < text.size(); ++k)
				code = code * 64 + (static_cast<unsigned char>(text[i + k]) & 0x3F);
			i += length;

			switch (code)
			{
			case 0x2018: case 0x2019: characters.push_back('\''); break;
			case 0x201C: case 0x201D: characters.push_back('"'); break;
			case 0x2013: case 0x2014: characters.push_back('-'); break;
			case 0x2026: characters.insert(characters.end(), 3, '.'); break;
			case 0x0152: characters.insert(characters.end(), { 'O', 'E' }); break;
			case 0x0153: characters.insert(characters.end(), { 'o', 'e' }); break;
			default: characters.push_back(code >= 32 && code < 256 ? code : '?'); break;
			}
		}
		return characters;
	}

	PixelText LayoutText(const std::string& text, int maxLength)
	{
		std::vector<int> first = ToCharacters(text);
		if (static_cast<int>(first.size()) * BIG_FONT.m_width <= maxLength)
			return { &BIG_FONT, { first } };

		const size_t perLine = static_cast<size_t>(maxLength / SMALL_FONT.m_width);
		if (first.size() <= perLine)
			return { &SMALL_FONT, { first } };

		// The last space that fits in the first line
		size_t cut = perLine;
		while (cut > 0 && first[cut] != ' ')
			--cut;
		const bool hasSpace = cut > 0;
		if (!hasSpace)
			cut = perLine;

		std::vector<int> second(first.begin() + static_cast<std::ptrdiff_t>(cut + (hasSpace ? 1 : 0)), first.end());
		first.resize(cut);
		if (second.size() > perLine)
		{
			second.resize(perLine - 2);
			second.insert(second.end(), 2, '.');
		}
		return { &SMALL_FONT, { first, second } };
	}

	void ForEachPixel(const PixelText& text, const std::function<void(size_t line, int along, int down)>& draw)
	{
		const PixelFont& font = *text.m_font;
		const Resources::Pixels letters = Resources::LoadPixels(Core::GetResourcesDir() / font.m_file);
		if (letters.m_width == 0)
			return;

		for (size_t line = 0; line < text.m_lines.size(); ++line)
		{
			for (size_t i = 0; i < text.m_lines[line].size(); ++i)
			{
				const int index = text.m_lines[line][i] - 32;
				for (int y = 0; y < font.m_height; ++y)
				{
					for (int x = 0; x < font.m_width; ++x)
					{
						const int fromX = index % 16 * font.m_width + x;
						const int fromY = index / 16 * font.m_height + y;
						if (letters.Contains(fromX, fromY) && letters.Get(fromX, fromY)[0] > 127)
							draw(line, static_cast<int>(i) * font.m_width + x, static_cast<int>(line) * font.m_height + y);
					}
				}
			}
		}
	}
}
