#include "Resources/ImageImport.h"

#include "Core/JsonFile.h"

#ifdef _MSC_VER
#pragma warning(push, 0)
#pragma warning(disable : 4996)
#endif
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include <stb_image.h>
#include <stb_image_write.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif

#include <algorithm>
#include <cctype>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace Resources
{
	static constexpr long long MAX_PIXELS = 200'000'000;   // before the reduction
	static constexpr std::uintmax_t MAX_BYTES = 300'000'000;
	static constexpr int JPG_QUALITY = 92;

	struct Image
	{
		int m_width = 0;
		int m_height = 0;
		std::vector<unsigned char> m_pixels; // RGBA
	};

	// ---- Orientation -------------------------------------------------------

	// Cameras often save a photo as it is on the sensor, with a number that says how to turn it.
	// 1 is upright. The number is in the "Exif" part of a jpg.
	static int ReadOrientation(const std::string& bytes)
	{
		const auto byte = [&bytes](size_t i) -> unsigned int { return i < bytes.size() ? static_cast<unsigned char>(bytes[i]) : 0u; };

		if (byte(0) != 0xFF || byte(1) != 0xD8) // not a jpg
			return 1;

		for (size_t part = 2; part + 4 < bytes.size() && byte(part) == 0xFF && byte(part + 1) != 0xDA;)
		{
			const size_t length = byte(part + 2) * 256 + byte(part + 3);
			if (length < 2)
				return 1;

			if (byte(part + 1) == 0xE1 && bytes.compare(part + 4, 4, "Exif") == 0)
			{
				const size_t start = part + 10;
				const bool little = byte(start) == 'I';
				const auto read16 = [&](size_t i) { return little ? byte(i) + byte(i + 1) * 256 : byte(i) * 256 + byte(i + 1); };
				const auto read32 = [&](size_t i) { return little ? read16(i) + read16(i + 2) * 65536 : read16(i) * 65536 + read16(i + 2); };

				const size_t directory = start + read32(start + 4);
				const unsigned int count = read16(directory);
				for (unsigned int i = 0; i < count; ++i)
				{
					const size_t entry = directory + 2 + static_cast<size_t>(i) * 12;
					if (entry + 12 > bytes.size())
						return 1;
					if (read16(entry) == 0x0112)
					{
						const int orientation = static_cast<int>(read16(entry + 8));
						return orientation >= 1 && orientation <= 8 ? orientation : 1;
					}
				}
				return 1;
			}

			part += 2 + length;
		}

		return 1;
	}

	static Image PutUpright(const Image& image, int orientation)
	{
		const bool turned = orientation >= 5; // width and height are exchanged
		Image result;
		result.m_width = turned ? image.m_height : image.m_width;
		result.m_height = turned ? image.m_width : image.m_height;
		result.m_pixels.resize(image.m_pixels.size());

		for (int y = 0; y < result.m_height; ++y)
		{
			for (int x = 0; x < result.m_width; ++x)
			{
				// Where this pixel is in the original
				const int right = image.m_width - 1;
				const int bottom = image.m_height - 1;
				int fromX = x;
				int fromY = y;
				switch (orientation)
				{
				case 2: fromX = right - x; break;
				case 3: fromX = right - x; fromY = bottom - y; break;
				case 4: fromY = bottom - y; break;
				case 5: fromX = y; fromY = x; break;
				case 6: fromX = y; fromY = bottom - x; break;
				case 7: fromX = right - y; fromY = bottom - x; break;
				case 8: fromX = right - y; fromY = x; break;
				default: break;
				}

				const size_t from = (static_cast<size_t>(fromY) * static_cast<size_t>(image.m_width) + static_cast<size_t>(fromX)) * 4;
				const size_t to = (static_cast<size_t>(y) * static_cast<size_t>(result.m_width) + static_cast<size_t>(x)) * 4;
				std::copy_n(&image.m_pixels[from], 4, &result.m_pixels[to]);
			}
		}

		return result;
	}

	// ---- Size --------------------------------------------------------------

	// Each new pixel is the average of the ones it replaces
	static Image Reduce(const Image& image, int width, int height)
	{
		Image result;
		result.m_width = width;
		result.m_height = height;
		result.m_pixels.resize(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);

		for (int y = 0; y < height; ++y)
		{
			const int firstY = static_cast<int>(static_cast<long long>(y) * image.m_height / height);
			const int lastY = std::max(static_cast<int>(static_cast<long long>(y + 1) * image.m_height / height), firstY + 1);

			for (int x = 0; x < width; ++x)
			{
				const int firstX = static_cast<int>(static_cast<long long>(x) * image.m_width / width);
				const int lastX = std::max(static_cast<int>(static_cast<long long>(x + 1) * image.m_width / width), firstX + 1);

				unsigned int sums[4] = {};
				for (int fromY = firstY; fromY < lastY; ++fromY)
				{
					const unsigned char* pixel = &image.m_pixels[(static_cast<size_t>(fromY) * static_cast<size_t>(image.m_width) + static_cast<size_t>(firstX)) * 4];
					for (int fromX = firstX; fromX < lastX; ++fromX, pixel += 4)
					{
						for (int channel = 0; channel < 4; ++channel)
							sums[channel] += pixel[channel];
					}
				}

				const unsigned int count = static_cast<unsigned int>((lastX - firstX) * (lastY - firstY));
				unsigned char* to = &result.m_pixels[(static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)) * 4];
				for (int channel = 0; channel < 4; ++channel)
					to[channel] = static_cast<unsigned char>((sums[channel] + count / 2) / count);
			}
		}

		return result;
	}

	// ---- Files -------------------------------------------------------------

	static std::string Encode(const Image& image, bool asPng)
	{
		std::string bytes;
		const auto append = [](void* context, void* data, int size)
		{
			static_cast<std::string*>(context)->append(static_cast<const char*>(data), static_cast<size_t>(size));
		};

		const int written = asPng
			? stbi_write_png_to_func(append, &bytes, image.m_width, image.m_height, 4, image.m_pixels.data(), image.m_width * 4)
			: stbi_write_jpg_to_func(append, &bytes, image.m_width, image.m_height, 4, image.m_pixels.data(), JPG_QUALITY);
		if (written == 0)
			throw std::runtime_error("the image could not be converted");
		return bytes;
	}

	// A name that is not used yet, or the one of an identical file
	static std::string FindName(const std::filesystem::path& folder, std::string name, const std::string& extension, const std::string& bytes)
	{
		for (char& c : name)
		{
			if (static_cast<unsigned char>(c) < 32 || std::string("\\/:*?\"<>|").find(c) != std::string::npos)
				c = '_';
		}
		if (name.empty())
			name = "image";

		std::string candidate = name + extension;
		for (int number = 2;; ++number)
		{
			const std::optional<std::string> existing = Core::ReadTextFile(folder / std::filesystem::u8path(candidate));
			if (!existing || *existing == bytes)
				return candidate;
			candidate = name + "_" + std::to_string(number) + extension;
		}
	}

	// ---- Reading -----------------------------------------------------------

	// The bytes of an image file, after a few checks. Also gives its extension in small letters.
	static std::string ReadSource(const std::filesystem::path& source, std::string& extension)
	{
		extension = source.extension().u8string();
		std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		if (extension != ".png" && extension != ".jpg" && extension != ".jpeg" && extension != ".bmp")
			throw std::runtime_error("only png, jpg, jpeg and bmp images can be used");

		std::error_code code;
		if (std::filesystem::file_size(source, code) > MAX_BYTES && !code)
			throw std::runtime_error("this file is too big");
		std::optional<std::string> bytes = Core::ReadTextFile(source);
		if (!bytes)
			throw std::runtime_error("the file cannot be read");
		return std::move(*bytes);
	}

	// Upright, and not bigger than MAX_IMAGE_SIZE
	static Image Decode(const std::string& bytes, int& channels)
	{
		const auto* data = reinterpret_cast<const unsigned char*>(bytes.data());
		const int size = static_cast<int>(bytes.size());
		int width = 0;
		int height = 0;
		if (!stbi_info_from_memory(data, size, &width, &height, &channels))
			throw std::runtime_error("this file is not an image that can be read");
		if (static_cast<long long>(width) * height > MAX_PIXELS)
			throw std::runtime_error("this image is too big");

		stbi_set_flip_vertically_on_load(false);
		const std::unique_ptr<unsigned char, void (*)(void*)> pixels(
			stbi_load_from_memory(data, size, &width, &height, &channels, STBI_rgb_alpha), stbi_image_free);
		if (!pixels)
			throw std::runtime_error("this image is damaged");

		Image image;
		image.m_width = width;
		image.m_height = height;
		image.m_pixels.assign(pixels.get(), pixels.get() + static_cast<size_t>(width) * static_cast<size_t>(height) * 4);

		const int biggest = std::max(width, height);
		if (biggest > MAX_IMAGE_SIZE)
		{
			image = Reduce(image, std::max(static_cast<int>(static_cast<long long>(width) * MAX_IMAGE_SIZE / biggest), 1),
				std::max(static_cast<int>(static_cast<long long>(height) * MAX_IMAGE_SIZE / biggest), 1));
		}
		const int orientation = ReadOrientation(bytes);
		return orientation != 1 ? PutUpright(image, orientation) : image;
	}

	// ---- Icon --------------------------------------------------------------

	Pixels ResizeIcon(const Pixels& image, int size)
	{
		Pixels result;
		result.m_width = size;
		result.m_height = size;
		result.m_rgba.resize(static_cast<size_t>(size) * static_cast<size_t>(size) * 4);

		// Average of the pixels that are replaced. The transparent ones have no color.
		for (int y = 0; y < size; ++y)
		{
			const int firstY = y * image.m_height / size;
			const int lastY = std::max((y + 1) * image.m_height / size, firstY + 1);
			for (int x = 0; x < size; ++x)
			{
				const int firstX = x * image.m_width / size;
				const int lastX = std::max((x + 1) * image.m_width / size, firstX + 1);

				unsigned long long sums[4] = {};
				for (int fromY = firstY; fromY < lastY; ++fromY)
				{
					for (int fromX = firstX; fromX < lastX; ++fromX)
					{
						const unsigned char* pixel = image.Get(fromX, fromY);
						for (int channel = 0; channel < 3; ++channel)
							sums[channel] += static_cast<unsigned long long>(pixel[channel]) * pixel[3];
						sums[3] += pixel[3];
					}
				}

				unsigned char* to = result.Get(x, y);
				const unsigned long long count = static_cast<unsigned long long>(lastX - firstX) * static_cast<unsigned long long>(lastY - firstY);
				for (int channel = 0; channel < 3; ++channel)
					to[channel] = static_cast<unsigned char>(sums[3] > 0 ? (sums[channel] + sums[3] / 2) / sums[3] : 0);
				to[3] = static_cast<unsigned char>((sums[3] + count / 2) / count);
			}
		}
		return result;
	}

	Pixels LoadIcon(const std::filesystem::path& source)
	{
		std::string extension;
		const std::string bytes = ReadSource(source, extension);
		int channels = 0;
		const Image image = Decode(bytes, channels);

		// Whole, in the middle of a transparent square
		Pixels square;
		square.m_width = square.m_height = std::max(image.m_width, image.m_height);
		square.m_rgba.resize(static_cast<size_t>(square.m_width) * static_cast<size_t>(square.m_width) * 4);
		const int left = (square.m_width - image.m_width) / 2;
		const int top = (square.m_height - image.m_height) / 2;
		const size_t rowSize = static_cast<size_t>(image.m_width) * 4;
		for (int y = 0; y < image.m_height; ++y)
			std::copy_n(&image.m_pixels[static_cast<size_t>(y) * rowSize], rowSize, square.Get(left, top + y));
		return ResizeIcon(square, ICON_SIZE);
	}

	std::string EncodePng(const Pixels& pixels)
	{
		return Encode({ pixels.m_width, pixels.m_height, pixels.m_rgba }, true);
	}

	// ---- Import ------------------------------------------------------------

	std::string ImportImage(const std::filesystem::path& source, const std::filesystem::path& folder)
	{
		std::string extension;
		std::string bytes = ReadSource(source, extension);
		int channels = 0;
		int width = 0;
		int height = 0;
		stbi_info_from_memory(reinterpret_cast<const unsigned char*>(bytes.data()), static_cast<int>(bytes.size()), &width, &height, &channels);
		const Image image = Decode(bytes, channels);

		// The original file is kept if it can be used as it is
		if (ReadOrientation(bytes) != 1 || std::max(width, height) > MAX_IMAGE_SIZE)
		{
			const bool hasAlpha = channels == 2 || channels == 4;
			extension = hasAlpha ? ".png" : ".jpg";
			bytes = Encode(image, hasAlpha);
		}

		const std::string name = FindName(folder, source.stem().u8string(), extension, bytes);
		std::string error;
		if (!Core::WriteTextFile(folder / std::filesystem::u8path(name), bytes, error))
			throw std::runtime_error(error);
		return name;
	}
}
