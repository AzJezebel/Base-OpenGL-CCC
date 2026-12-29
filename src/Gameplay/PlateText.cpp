#include "Gameplay/PlateText.h"

#include "Core/Paths.h"
#include "Gameplay/PixelText.h"

#include <algorithm>

namespace Gameplay
{
	static constexpr const char* PLATE_FILE = "models/nameplate.png";
	static constexpr int MARGIN = 14; // pixels, for the screws on both sides

	std::vector<std::string> GetPlateFiles()
	{
		std::vector<std::string> files = GetFontFiles();
		files.push_back(PLATE_FILE);
		return files;
	}

	std::shared_ptr<Resources::Texture> CreatePlate(const std::string& name)
	{
		Resources::Pixels image = Resources::LoadPixels(Core::GetResourcesDir() / PLATE_FILE);
		if (image.m_width <= 2 * MARGIN)
			return nullptr;

		// Engraved: dark letters, with a light edge below
		const PixelText text = LayoutText(name, image.m_width - 2 * MARGIN);
		const auto draw = [&](int offset, unsigned char red, unsigned char green, unsigned char blue)
		{
			const unsigned char ink[3] = { red, green, blue };
			ForEachPixel(text, [&](size_t line, int along, int down)
			{
				const int x = (image.m_width - text.GetLength(line)) / 2 + along + offset;
				const int y = (image.m_height - text.GetHeight()) / 2 + down + offset;
				if (image.Contains(x, y))
					std::copy_n(ink, 3, image.Get(x, y));
			});
		};
		draw(1, 255, 236, 160);
		draw(0, 52, 28, 14);
		return std::make_shared<Resources::Texture>(image);
	}
}
