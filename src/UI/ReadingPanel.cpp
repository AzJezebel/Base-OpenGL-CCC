#include "UI/ReadingPanel.h"

#include "Gameplay/Reading.h"
#include "UI/GameStyle.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <vector>

namespace UI
{
	void PlaceNextToObject()
	{
		const ImVec2 display = ImGui::GetIO().DisplaySize;
		ImGui::SetNextWindowPos({ display.x * 0.67f, display.y * 0.5f }, ImGuiCond_Always, { 0.f, 0.5f });
	}

	// Drawn once at a fixed size, then stretched and moved by its corners. Another size of letters at each
	// frame would jump from one whole number of pixels to the next, and create the letters again each time.
	static void DrawHungPanel(const Gameplay::Reading& reading, const std::string& useKey, const LowRenderer::ScreenPoint& place)
	{
		static constexpr float TEXT_HEIGHT = 0.065f; // meters, one line
		static constexpr float SMALLEST = 13.f;      // pixels: still readable from far away

		const ImVec2 display = ImGui::GetIO().DisplaySize;
		ImFont* font = ImGui::GetFont();
		const float fontSize = std::max(std::round(display.y / 45.f), 16.f);
		const float wrap = fontSize * 21.f;
		const float margin = fontSize * 0.5f;
		const float gap = fontSize * 0.35f;

		struct Block
		{
			std::string m_text;
			ImU32 m_color;
			float m_height;
		};
		std::vector<Block> blocks;
		float width = 0.f;
		float height = 0.f;
		const auto add = [&](const std::string& text, ImU32 color)
		{
			const ImVec2 size = font->CalcTextSizeA(fontSize, FLT_MAX, wrap, text.c_str());
			blocks.push_back({ text, color, size.y });
			width = std::max(width, size.x);
			height += size.y;
		};

		add(reading.m_title, IM_COL32(255, 236, 205, 255));
		for (const std::string& line : reading.m_lines)
			add(line, IM_COL32_WHITE);
		if (reading.m_lines.empty())
			add(reading.m_emptyText, IM_COL32(150, 150, 150, 255));
		if (!reading.m_prompt.empty())
			add("[" + useKey + "] " + reading.m_prompt, IM_COL32_WHITE);
		width += 2.f * margin;
		height += 2.f * margin + gap * static_cast<float>(blocks.size() - 1);

		ImDrawList* draw = ImGui::GetBackgroundDrawList();
		const int first = draw->VtxBuffer.Size;
		draw->AddRectFilled({ 0.f, 0.f }, { width, height }, IM_COL32(4, 4, 5, 125));
		draw->AddRect({ 0.f, 0.f }, { width, height }, IM_COL32(255, 255, 255, 40));
		float y = margin;
		for (size_t i = 0; i < blocks.size(); ++i)
		{
			draw->AddText(font, fontSize, { margin, y }, blocks[i].m_color, blocks[i].m_text.c_str(), nullptr, wrap);
			y += blocks[i].m_height + gap;
			if (i == 0)
				draw->AddLine({ margin, y - gap * 0.5f }, { width - margin, y - gap * 0.5f }, IM_COL32(255, 255, 255, 40));
		}

		// The middle of the bottom side goes to its place, or as close as the sides of the screen allow
		const float scale = std::max(place.m_meter * TEXT_HEIGHT * display.y, SMALLEST) / fontSize;
		const float half = width * scale * 0.5f + 10.f;
		const float middle = std::max(std::min(place.m_position.x * display.x, display.x - half), half);
		for (int i = first; i < draw->VtxBuffer.Size; ++i)
		{
			ImVec2& corner = draw->VtxBuffer[i].pos;
			corner.x = middle + (corner.x - width * 0.5f) * scale;
			corner.y = place.m_position.y * display.y + (corner.y - height) * scale;
		}
	}

	void DrawReadingPanel(const Gameplay::Reading& reading, const std::string& useKey, const std::optional<LowRenderer::ScreenPoint>& place)
	{
		if (place)
		{
			DrawHungPanel(reading, useKey, *place);
			return;
		}

		PlaceNextToObject();
		ImGui::SetNextWindowBgAlpha(0.45f); // the player still walks
		if (ImGui::Begin("##reading", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_AlwaysAutoResize
			| ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBringToFrontOnFocus))
		{
			ImGui::PushFont(nullptr, Scaled(20.f));
			ImGui::TextColored({ 1.f, 0.925f, 0.8f, 1.f }, "%s", reading.m_title.c_str());
			ImGui::Separator();
			if (reading.m_lines.empty())
				ImGui::TextDisabled("%s", reading.m_emptyText.c_str());

			ImGui::PushTextWrapPos(ImGui::GetIO().DisplaySize.x * 0.3f);
			for (const std::string& line : reading.m_lines)
				ImGui::TextUnformatted(line.c_str());
			ImGui::PopTextWrapPos();
			if (!reading.m_prompt.empty())
			{
				ImGui::Separator();
				ImGui::Text("[%s] %s", useKey.c_str(), reading.m_prompt.c_str());
			}
			ImGui::PopFont();
		}
		ImGui::End();
	}
}
