#include "UI/GameStyle.h"

#include "UI/Fonts.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace UI
{
	static constexpr float TEXT_SIZE = 18.f;
	static constexpr float PANEL_TITLE_SIZE = 21.f;
	static constexpr float MENU_TITLE_SIZE = 34.f;
	static constexpr float MENU_WIDTH = 340.f;

	static constexpr ImVec4 White(float opacity)
	{
		return { 1.f, 1.f, 1.f, opacity };
	}

	static constexpr ImVec4 GLASS(0.015f, 0.015f, 0.02f, 0.7f);
	static constexpr ImVec4 DARK(0.03f, 0.03f, 0.035f, 0.96f); // lists above a panel: they must hide it
	static constexpr ImVec4 NONE(0.f, 0.f, 0.f, 0.f);

	static constexpr struct { ImGuiCol m_index; ImVec4 m_color; } COLORS[] = {
		{ ImGuiCol_Text, { 0.94f, 0.94f, 0.94f, 1.f } },
		{ ImGuiCol_TextDisabled, { 0.62f, 0.62f, 0.64f, 1.f } },
		{ ImGuiCol_TextSelectedBg, White(0.25f) },
		{ ImGuiCol_WindowBg, GLASS },
		{ ImGuiCol_TitleBg, GLASS },
		{ ImGuiCol_TitleBgActive, GLASS },
		{ ImGuiCol_PopupBg, DARK },
		{ ImGuiCol_ModalWindowDimBg, { 0.f, 0.f, 0.f, 0.5f } },
		{ ImGuiCol_Border, White(0.1f) },
		{ ImGuiCol_Separator, White(0.14f) },
		{ ImGuiCol_FrameBg, White(0.07f) },
		{ ImGuiCol_FrameBgHovered, White(0.12f) },
		{ ImGuiCol_FrameBgActive, White(0.16f) },
		{ ImGuiCol_Button, White(0.08f) },
		{ ImGuiCol_ButtonHovered, White(0.18f) },
		{ ImGuiCol_ButtonActive, White(0.28f) },
		{ ImGuiCol_Header, White(0.1f) },
		{ ImGuiCol_HeaderHovered, White(0.16f) },
		{ ImGuiCol_HeaderActive, White(0.24f) },
		{ ImGuiCol_SliderGrab, White(0.7f) },
		{ ImGuiCol_SliderGrabActive, White(1.f) },
		{ ImGuiCol_CheckMark, White(0.95f) },
		{ ImGuiCol_ScrollbarBg, NONE },
		{ ImGuiCol_ScrollbarGrab, White(0.16f) },
		{ ImGuiCol_ScrollbarGrabHovered, White(0.26f) },
		{ ImGuiCol_ScrollbarGrabActive, White(0.36f) },
		{ ImGuiCol_Tab, NONE },
		{ ImGuiCol_TabHovered, White(0.16f) },
		{ ImGuiCol_TabSelected, White(0.1f) },
		{ ImGuiCol_TabSelectedOverline, White(0.85f) },
		{ ImGuiCol_ResizeGrip, NONE },
		{ ImGuiCol_ResizeGripHovered, White(0.2f) },
		{ ImGuiCol_ResizeGripActive, White(0.3f) },
	};

	static constexpr struct { ImGuiStyleVar m_index; float m_size; } SIZES[] = {
		{ ImGuiStyleVar_WindowRounding, 8.f },
		{ ImGuiStyleVar_PopupRounding, 6.f },
		{ ImGuiStyleVar_FrameRounding, 4.f },
		{ ImGuiStyleVar_GrabRounding, 4.f },
		{ ImGuiStyleVar_TabRounding, 4.f },
		{ ImGuiStyleVar_ScrollbarRounding, 4.f },
		{ ImGuiStyleVar_ScrollbarSize, 10.f },
		{ ImGuiStyleVar_GrabMinSize, 12.f },
	};

	static constexpr struct { ImGuiStyleVar m_index; ImVec2 m_size; } SPACES[] = {
		{ ImGuiStyleVar_WindowPadding, { 20.f, 18.f } },
		{ ImGuiStyleVar_FramePadding, { 11.f, 7.f } },
		{ ImGuiStyleVar_ItemSpacing, { 10.f, 10.f } },
		{ ImGuiStyleVar_ItemInnerSpacing, { 9.f, 6.f } },
	};

	float Scaled(float pixels)
	{
		return std::round(ScaledExactly(pixels));
	}

	float ScaledExactly(float pixels)
	{
		const ImVec2 screen = ImGui::GetIO().DisplaySize;
		return pixels * std::clamp(std::min(screen.y / 1080.f, screen.x / 1440.f), 0.6f, 4.f);
	}

	GameStyle::GameStyle()
	{
		ImGui::PushFont(GetGameFont(), Scaled(TEXT_SIZE));
		for (const auto& [index, color] : COLORS)
			ImGui::PushStyleColor(index, color);
		for (const auto& [index, size] : SIZES)
			ImGui::PushStyleVar(index, Scaled(size));
		for (const auto& [index, size] : SPACES)
			ImGui::PushStyleVar(index, ImVec2(Scaled(size.x), Scaled(size.y)));
	}

	GameStyle::~GameStyle()
	{
		ImGui::PopStyleVar(static_cast<int>(std::size(SIZES) + std::size(SPACES)));
		ImGui::PopStyleColor(static_cast<int>(std::size(COLORS)));
		ImGui::PopFont();
	}

	void DimScreen()
	{
		ImGui::GetBackgroundDrawList()->AddRectFilled({ 0.f, 0.f }, ImGui::GetIO().DisplaySize, IM_COL32(0, 0, 0, 85));
	}

	void BeginMenu(const char* title)
	{
		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, { 0.5f, 0.5f });
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Scaled(28.f), Scaled(26.f)));
		ImGui::Begin(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove
			| ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNavInputs);
		ImGui::PopStyleVar();

		const float width = Scaled(MENU_WIDTH);
		ImGui::PushFont(GetTitleFont(), Scaled(MENU_TITLE_SIZE));
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max((width - ImGui::CalcTextSize(title).x) * 0.5f, 0.f));
		ImGui::TextUnformatted(title);
		ImGui::PopFont();

		// A thin line that fades at both ends
		const ImVec2 corner = ImGui::GetCursorScreenPos();
		const float middle = corner.x + width * 0.5f;
		const float height = std::max(Scaled(1.f), 1.f);
		const ImU32 none = IM_COL32(255, 255, 255, 0);
		const ImU32 light = IM_COL32(255, 255, 255, 110);
		ImGui::GetWindowDrawList()->AddRectFilledMultiColor(corner, { middle, corner.y + height }, none, light, light, none);
		ImGui::GetWindowDrawList()->AddRectFilledMultiColor({ middle, corner.y }, { corner.x + width, corner.y + height }, light, none, none, light);
		ImGui::Dummy({ width, Scaled(8.f) });
	}

	void EndMenu()
	{
		ImGui::End();
	}

	bool DrawMenuButton(const char* label, const std::string& key)
	{
		const ImVec2 size(Scaled(MENU_WIDTH), Scaled(42.f));
		const ImVec2 corner = ImGui::GetCursorScreenPos();
		const bool pressed = ImGui::InvisibleButton(label, size);

		// The light comes and goes softly
		float& light = *ImGui::GetStateStorage()->GetFloatRef(ImGui::GetItemID(), 0.f);
		const float target = ImGui::IsItemActive() ? 1.f : ImGui::IsItemHovered() ? 0.7f : 0.f;
		light += (target - light) * std::min(ImGui::GetIO().DeltaTime * 16.f, 1.f);

		ImDrawList* draw = ImGui::GetWindowDrawList();
		const ImVec2 end(corner.x + size.x, corner.y + size.y);
		const auto white = [](float opacity) { return ImGui::ColorConvertFloat4ToU32(White(opacity)); };
		draw->AddRectFilled(corner, end, white(0.04f + 0.13f * light), Scaled(4.f));
		draw->AddRectFilled({ corner.x, corner.y + size.y * 0.22f }, { corner.x + Scaled(3.f), end.y - size.y * 0.22f }, white(light), Scaled(2.f));

		const float y = corner.y + (size.y - ImGui::GetFontSize()) * 0.5f;
		draw->AddText({ corner.x + ScaledExactly(18.f + 5.f * light), y }, white(0.85f + 0.15f * light), label);
		if (!key.empty())
			draw->AddText({ end.x - Scaled(16.f) - ImGui::CalcTextSize(key.c_str()).x, y }, white(0.4f), key.c_str());
		return pressed;
	}

	bool DrawMenuSlider(const char* label, float& value)
	{
		const ImVec2 size(Scaled(MENU_WIDTH), Scaled(42.f));
		const ImVec2 corner = ImGui::GetCursorScreenPos();
		ImGui::InvisibleButton(label, size);

		const float left = corner.x + Scaled(130.f);
		const float right = corner.x + size.x - Scaled(68.f);
		const bool changed = ImGui::IsItemActive();
		if (changed)
			value = std::clamp((ImGui::GetIO().MousePos.x - left) / (right - left), 0.f, 1.f);

		ImDrawList* draw = ImGui::GetWindowDrawList();
		const auto white = [](float opacity) { return ImGui::ColorConvertFloat4ToU32(White(opacity)); };
		const bool isLit = changed || ImGui::IsItemHovered();
		draw->AddRectFilled(corner, { corner.x + size.x, corner.y + size.y }, white(isLit ? 0.12f : 0.04f), Scaled(4.f));

		const float textY = corner.y + (size.y - ImGui::GetFontSize()) * 0.5f;
		draw->AddText({ corner.x + Scaled(18.f), textY }, white(0.85f), label);
		const std::string percent = std::to_string(static_cast<int>(std::lround(value * 100.f))) + "%";
		draw->AddText({ corner.x + size.x - Scaled(16.f) - ImGui::CalcTextSize(percent.c_str()).x, textY }, white(0.4f), percent.c_str());

		const float middle = std::round(corner.y + size.y * 0.5f);
		const float half = Scaled(2.f);
		const float x = left + (right - left) * value;
		draw->AddRectFilled({ left, middle - half }, { right, middle + half }, white(0.18f), half);
		draw->AddRectFilled({ left, middle - half }, { x, middle + half }, white(0.75f), half);
		draw->AddCircleFilled({ x, middle }, Scaled(7.f), white(1.f));
		return changed;
	}

	void BeginPanel(const char* title, int windowFlags, bool* open)
	{
		// Never bigger than the screen: the rest scrolls
		const ImVec2 screen = ImGui::GetIO().DisplaySize;
		ImGui::SetNextWindowSizeConstraints({ 0.f, 0.f }, { screen.x * 0.95f, screen.y * 0.92f });

		ImGui::PushFont(GetTitleFont(), Scaled(PANEL_TITLE_SIZE));
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(Scaled(20.f), Scaled(10.f))); // of the title bar
		ImGui::Begin(title, open, windowFlags | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNavInputs);
		ImGui::PopStyleVar();
		ImGui::PushFont(GetGameFont(), Scaled(TEXT_SIZE));
	}

	void EndPanel()
	{
		ImGui::PopFont();
		ImGui::End();
		ImGui::PopFont();
	}
}
