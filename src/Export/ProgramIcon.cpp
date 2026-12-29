#include "Export/ProgramIcon.h"

#include "Core/Platform.h"
#include "Resources/ImageImport.h"

#include <stdexcept>

namespace Export
{
	static void Write(std::string& bytes, unsigned int value, int size) // the small end first
	{
		for (int i = 0; i < size; ++i)
			bytes.push_back(static_cast<char>((value >> (8 * i)) & 0xFF));
	}

	// Old format, understood everywhere: a header, the colors from the bottom to the top, and a mask
	static std::string ToBitmap(const Resources::Pixels& image)
	{
		const unsigned int size = static_cast<unsigned int>(image.m_width);
		std::string bytes;
		Write(bytes, 40, 4); // size of the header
		Write(bytes, size, 4);
		Write(bytes, size * 2, 4); // colors and mask
		Write(bytes, 1, 2);
		Write(bytes, 32, 2); // bits for each pixel
		for (int i = 0; i < 6; ++i)
			Write(bytes, 0, 4);

		for (int y = image.m_height - 1; y >= 0; --y)
		{
			for (int x = 0; x < image.m_width; ++x)
			{
				const unsigned char* pixel = image.Get(x, y);
				for (const int channel : { 2, 1, 0, 3 })
					bytes.push_back(static_cast<char>(pixel[channel]));
			}
		}

		const unsigned int maskRow = (size + 31) / 32 * 4;
		bytes.append(static_cast<size_t>(maskRow) * size, '\0'); // not used with a transparent image
		return bytes;
	}

	std::vector<IconImage> MakeIconImages(const Resources::Pixels& icon)
	{
		std::vector<IconImage> images;
		for (const int size : { 16, 24, 32, 48, 64, 128 })
			images.push_back({ size, ToBitmap(Resources::ResizeIcon(icon, size)) });
		images.push_back({ 256, Resources::EncodePng(Resources::ResizeIcon(icon, 256)) });
		return images;
	}

	std::string MakeIconDirectory(const std::vector<IconImage>& images, int firstId)
	{
		std::string bytes;
		Write(bytes, 0, 2);
		Write(bytes, 1, 2); // icon
		Write(bytes, static_cast<unsigned int>(images.size()), 2);

		unsigned int offset = 6 + 16 * static_cast<unsigned int>(images.size()); // only in a .ico
		for (size_t i = 0; i < images.size(); ++i)
		{
			const unsigned int size = static_cast<unsigned int>(images[i].m_size) % 256; // 0 means 256
			Write(bytes, size, 1);
			Write(bytes, size, 1);
			Write(bytes, 0, 2);
			Write(bytes, 1, 2);
			Write(bytes, 32, 2);
			Write(bytes, static_cast<unsigned int>(images[i].m_bytes.size()), 4);
			if (firstId > 0)
				Write(bytes, static_cast<unsigned int>(firstId) + static_cast<unsigned int>(i), 2);
			else
				Write(bytes, offset, 4);
			offset += static_cast<unsigned int>(images[i].m_bytes.size());
		}
		return bytes;
	}

	void SetProgramIcon(const std::filesystem::path& executable, const Resources::Pixels& icon)
	{
		static constexpr int FIRST_ID = 1;
		const std::vector<IconImage> images = MakeIconImages(icon);

		std::vector<std::string> contents;
		for (const IconImage& image : images)
			contents.push_back(image.m_bytes);
		if (!Core::Platform::SetIconResources(executable, MakeIconDirectory(images, FIRST_ID), contents, FIRST_ID))
			throw std::runtime_error("the icon could not be put in the .exe. An antivirus may be reading it: try again");
	}
}
