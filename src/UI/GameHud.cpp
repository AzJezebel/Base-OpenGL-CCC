#include "UI/GameHud.h"

#include "UI/Fonts.h"
#include "UI/GameStyle.h"

#include <imgui.h>

#include <algorithm>
#include <optional>
#include <string>

namespace UI
{
	static void DrawCentered(const std::string& text, float y, float fontSize, ImU32 color)
	{
		ImDrawList* draw = ImGui::GetBackgroundDrawList();
		const float width = ImGui::CalcTextSize(text.c_str()).x * fontSize / ImGui::GetFontSize();
		const float x = (ImGui::GetIO().DisplaySize.x - width) * 0.5f;

		// A shadow, to stay readable on any background
		draw->AddText(ImGui::GetFont(), fontSize, { x + 2.f, y + 2.f }, IM_COL32(0, 0, 0, 200), text.c_str());
		draw->AddText(ImGui::GetFont(), fontSize, { x, y }, color, text.c_str());
	}

	void DrawCollectedCounts(const Gameplay::GameSession& session)
	{
		std::string counts;
		for (const auto& [kind, count] : session.GetCounts())
		{
			if (!counts.empty())
				counts += "    ";
			counts += kind + " " + std::to_string(count.m_collected) + "/" + std::to_string(count.m_total);
		}
		DrawCentered(counts, Scaled(20.f), Scaled(26.f), IM_COL32(255, 215, 80, 255));
	}

	// Circle around the crosshair, filled from the top like a clock
	static void DrawWait(float progress)
	{
		static constexpr float RADIUS = 18.f; // the crosshair is inside
		static constexpr float TOP = -1.5707963f;
		static constexpr float TURN = 6.2831853f;

		ImDrawList* draw = ImGui::GetBackgroundDrawList();
		const ImVec2 center(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
		draw->AddCircle(center, RADIUS, IM_COL32(0, 0, 0, 90), 48, 4.f);
		draw->AddCircle(center, RADIUS, IM_COL32(255, 255, 255, 50), 48, 2.f);
		draw->PathArcTo(center, RADIUS, TOP, TOP + TURN * std::clamp(progress, 0.f, 1.f), 48);
		draw->PathStroke(IM_COL32(255, 255, 255, 235), 2.5f);
	}

	// Big white text on a dark band. It appears, grows slowly, and fades.
	static void DrawBanner(const Gameplay::GameSession::Banner& banner)
	{
		if (!banner.IsVisible())
			return;

		static constexpr float APPEAR = 0.3f; // seconds
		static constexpr float FADE = 1.1f;
		const float alpha = std::min(std::min(banner.m_time / APPEAR, (banner.m_duration - banner.m_time) / FADE), 1.f);

		ImDrawList* draw = ImGui::GetBackgroundDrawList();
		const ImVec2 screen = ImGui::GetIO().DisplaySize;
		const float middle = screen.y * 0.38f;

		// The band is transparent at its top and bottom
		const float half = screen.y * 0.085f;
		const ImU32 dark = IM_COL32(0, 0, 0, static_cast<int>(165.f * alpha));
		const ImU32 none = IM_COL32(0, 0, 0, 0);
		draw->AddRectFilledMultiColor({ 0.f, middle - half }, { screen.x, middle }, none, none, dark, dark);
		draw->AddRectFilledMultiColor({ 0.f, middle }, { screen.x, middle + half }, dark, dark, none, none);

		ImFont* font = GetTitleFont();
		const float grow = 1.f + 0.06f * banner.m_time / banner.m_duration;
		float size = screen.y * 0.09f;
		size *= std::min(screen.x * 0.8f / font->CalcTextSizeA(size, 1e6f, 0.f, banner.m_text.c_str()).x, 1.f); // a long text stays in the screen
		size *= grow;
		const ImVec2 area = font->CalcTextSizeA(size, 1e6f, 0.f, banner.m_text.c_str());
		const ImVec2 corner((screen.x - area.x) * 0.5f, middle - area.y * 0.5f);
		draw->AddText(font, size, { corner.x + size * 0.04f, corner.y + size * 0.04f }, IM_COL32(0, 0, 0, static_cast<int>(200.f * alpha)), banner.m_text.c_str());
		draw->AddText(font, size, corner, IM_COL32(255, 255, 255, static_cast<int>(255.f * alpha)), banner.m_text.c_str());
	}

	// The key in a small frame, then what it does
	static void DrawPrompt(const std::string& key, const std::string& text, float y)
	{
		ImDrawList* draw = ImGui::GetBackgroundDrawList();
		const ImVec2 keySize = ImGui::CalcTextSize(key.c_str());
		const float margin = Scaled(8.f);
		const float height = keySize.y + 2.f * margin;
		const float keyWidth = std::max(keySize.x + Scaled(12.f), keySize.y + Scaled(6.f));
		const float width = keyWidth + ImGui::CalcTextSize(text.c_str()).x + margin * 3.5f;

		const ImVec2 corner((ImGui::GetIO().DisplaySize.x - width) * 0.5f, y);
		const ImVec2 keyCorner(corner.x + margin, corner.y + margin - Scaled(2.f));
		const ImVec2 keyEnd(keyCorner.x + keyWidth, keyCorner.y + keySize.y + Scaled(4.f));
		draw->AddRectFilled(corner, { corner.x + width, corner.y + height }, IM_COL32(4, 4, 5, 150), Scaled(6.f));
		draw->AddRect(keyCorner, keyEnd, IM_COL32(255, 255, 255, 150), Scaled(4.f));
		draw->AddText({ keyCorner.x + (keyWidth - keySize.x) * 0.5f, corner.y + margin }, IM_COL32_WHITE, key.c_str());
		draw->AddText({ keyEnd.x + margin * 1.2f, corner.y + margin }, IM_COL32(255, 255, 255, 230), text.c_str());
	}

	void DrawGameHud(const Gameplay::GameSession& session, const std::string& useKey, bool withPrompt)
	{
		const float height = ImGui::GetIO().DisplaySize.y;
		const ImU32 white = IM_COL32(255, 255, 255, 240);

		DrawCollectedCounts(session);

		if (!session.GetMessage().empty())
			DrawCentered(session.GetMessage(), height * 0.3f, Scaled(28.f), white);
		if (withPrompt && !session.GetPrompt().empty())
			DrawPrompt(useKey, session.GetPrompt(), height * 0.5f + Scaled(44.f));
		if (const std::optional<float> progress = session.GetWaitProgress())
			DrawWait(*progress);
		DrawBanner(session.GetBanner());
	}
}
