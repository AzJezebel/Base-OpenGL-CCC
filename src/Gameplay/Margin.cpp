#include "Gameplay/Margin.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace Gameplay
{
	Margin Margin::FromText(const std::string& text)
	{
		Margin margin;
		unsigned int red = 0;
		unsigned int green = 0;
		unsigned int blue = 0;
		if (text == "edges")
			margin.m_kind = Kind::EDGES;
		else if (text.size() == 7 && std::sscanf(text.c_str(), "#%2x%2x%2x", &red, &green, &blue) == 3)
		{
			margin.m_kind = Kind::COLOR;
			margin.m_color = glm::vec3(red, green, blue) / 255.f;
		}
		return margin;
	}

	std::string Margin::ToText() const
	{
		if (m_kind == Kind::NORMAL)
			return "normal";
		if (m_kind == Kind::EDGES)
			return "edges";

		const glm::ivec3 color = glm::ivec3(glm::clamp(m_color, 0.f, 1.f) * 255.f + 0.5f);
		char text[8];
		std::snprintf(text, sizeof(text), "#%02x%02x%02x", static_cast<unsigned int>(color.r) & 0xFFu, static_cast<unsigned int>(color.g) & 0xFFu, static_cast<unsigned int>(color.b) & 0xFFu);
		return text;
	}

	// The border of an image as a closed line of colors: top, right, bottom, left
	class BorderColors
	{
	public:
		explicit BorderColors(const Resources::Pixels& image)
		{
			for (int i = 0; i < COUNT; ++i)
			{
				const glm::vec2 place = GetPlace((static_cast<float>(i) + 0.5f) / static_cast<float>(COUNT));
				const int x = std::min(static_cast<int>(place.x * static_cast<float>(image.m_width)), image.m_width - 1);
				const int y = std::min(static_cast<int>(place.y * static_cast<float>(image.m_height)), image.m_height - 1);
				const unsigned char* pixel = image.Get(x, y);
				const float opacity = static_cast<float>(pixel[3]) / 255.f + 0.001f;
				m_colors[static_cast<size_t>(i)] = glm::vec4(glm::vec3(pixel[0], pixel[1], pixel[2]) * opacity, opacity);
			}
			Smooth();
		}

		// Color of the closest point of the border. "point" is relative to the image: 0 to 1 is inside.
		glm::vec3 GetColor(const glm::vec2& point) const
		{
			const glm::vec2 onImage = glm::clamp(point, 0.f, 1.f);
			const std::array<float, 4> distances{ onImage.y, 1.f - onImage.x, 1.f - onImage.y, onImage.x };
			const size_t side = static_cast<size_t>(std::min_element(distances.begin(), distances.end()) - distances.begin());
			const std::array<float, 4> along{ onImage.x, onImage.y, 1.f - onImage.x, 1.f - onImage.y };

			const float position = (static_cast<float>(side) + along[side]) * 0.25f * static_cast<float>(COUNT) - 0.5f;
			const float first = std::floor(position);
			const glm::vec4 color = glm::mix(Get(static_cast<int>(first)), Get(static_cast<int>(first) + 1), position - first);
			return glm::vec3(color) / color.a;
		}

	private:
		static constexpr int COUNT = 256;

		static glm::vec2 GetPlace(float turn)
		{
			const float side = turn * 4.f;
			const float along = side - std::floor(side);
			switch (static_cast<int>(side))
			{
			case 0: return { along, 0.f };
			case 1: return { 1.f, along };
			case 2: return { 1.f - along, 1.f };
			default: return { 0.f, 1.f - along };
			}
		}

		const glm::vec4& Get(int index) const { return m_colors[static_cast<size_t>((index % COUNT + COUNT) % COUNT)]; }

		// Without it, each small detail at the edge would become a line across the board
		void Smooth()
		{
			static constexpr int REACH = 12;
			std::array<glm::vec4, COUNT> result{};
			for (int i = 0; i < COUNT; ++i)
			{
				float total = 0.f;
				for (int offset = -REACH; offset <= REACH; ++offset)
				{
					const float distance = static_cast<float>(offset) / (static_cast<float>(REACH) * 0.5f);
					const float weight = std::exp(-distance * distance * 0.5f);
					result[static_cast<size_t>(i)] += Get(i + offset) * weight;
					total += weight;
				}
				result[static_cast<size_t>(i)] /= total;
			}
			m_colors = result;
		}

		std::array<glm::vec4, COUNT> m_colors{}; // multiplied by their opacity
	};

	std::shared_ptr<Resources::Texture> CreateMargin(const Margin& margin, const Resources::Texture* image, const glm::vec2& inside)
	{
		Resources::Pixels board;
		const auto setSize = [&board](int size)
		{
			board.m_width = size;
			board.m_height = size;
			board.m_rgba.assign(static_cast<size_t>(size) * static_cast<size_t>(size) * 4, 255);
		};
		const auto setColor = [&board](int x, int y, const glm::vec3& color) // 0 to 255
		{
			for (int channel = 0; channel < 3; ++channel)
				board.Get(x, y)[channel] = static_cast<unsigned char>(std::clamp(color[channel] + 0.5f, 0.f, 255.f));
		};

		if (margin.m_kind == Margin::Kind::COLOR)
		{
			setSize(1);
			setColor(0, 0, margin.m_color * 255.f);
			return std::make_shared<Resources::Texture>(board);
		}

		const Resources::Pixels small = margin.m_kind == Margin::Kind::EDGES && image != nullptr ? image->ReadSmall(96) : Resources::Pixels();
		if (small.m_width == 0)
			return nullptr;

		static constexpr int SIZE = 128;
		const BorderColors border(small);
		setSize(SIZE);
		for (int y = 0; y < SIZE; ++y)
		{
			for (int x = 0; x < SIZE; ++x)
			{
				const glm::vec2 onBoard = (glm::vec2(x, y) + 0.5f) / static_cast<float>(SIZE);
				setColor(x, y, border.GetColor((onBoard - 0.5f) / glm::max(inside, glm::vec2(0.01f)) + 0.5f));
			}
		}
		auto texture = std::make_shared<Resources::Texture>(board);
		texture->SetRepeat(false);
		return texture;
	}
}
