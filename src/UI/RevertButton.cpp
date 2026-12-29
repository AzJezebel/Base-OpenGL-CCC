#include "UI/RevertButton.h"

#include <imgui.h>

#include <cstdio>

namespace UI
{
	std::string GetValueText(bool value)
	{
		return value ? "on" : "off";
	}

	std::string GetValueText(int value)
	{
		return std::to_string(value);
	}

	std::string GetValueText(float value)
	{
		char text[32];
		std::snprintf(text, sizeof(text), "%.4g", static_cast<double>(value));
		return text;
	}

	std::string GetValueText(const std::string& value)
	{
		return value.empty() ? "(empty)" : value;
	}

	std::string GetValueText(const glm::vec3& value)
	{
		return GetValueText(value.x) + ", " + GetValueText(value.y) + ", " + GetValueText(value.z);
	}

	std::string GetValueText(const std::vector<std::string>& value)
	{
		std::string text;
		for (const std::string& element : value)
			text += (text.empty() ? "" : ", ") + element;
		return GetValueText(text);
	}

	bool DrawRevertButton(const std::string& savedText)
	{
		// The name of the last widget makes the button unique
		ImGui::PushID(static_cast<int>(ImGui::GetItemID()));
		ImGui::PushID(static_cast<int>(ImGui::GetCursorPosY()));
		ImGui::SameLine(0.f, 4.f);
		const float size = ImGui::GetFrameHeight();
		const ImVec2 corner = ImGui::GetCursorScreenPos();
		const bool clicked = ImGui::InvisibleButton("revert", { size * 0.8f, size });
		const ImU32 color = ImGui::GetColorU32(ImGui::IsItemHovered() ? ImVec4(1.f, 1.f, 1.f, 1.f) : ImVec4(1.f, 0.72f, 0.25f, 1.f));

		// The font has no "undo" symbol: three quarters of a circle, and an arrow
		ImDrawList* draw = ImGui::GetWindowDrawList();
		const ImVec2 center(corner.x + size * 0.4f, corner.y + size * 0.52f);
		const float radius = size * 0.25f;
		draw->PathArcTo(center, radius, -2.5f, 1.9f, 12);
		draw->PathStroke(color, 0, 1.6f);
		draw->AddTriangleFilled({ center.x - radius * 1.7f, center.y - radius * 0.2f }, { center.x - radius * 0.1f, center.y - radius * 0.2f },
			{ center.x - radius * 1.5f, center.y - radius * 1.6f }, color);

		ImGui::SetItemTooltip("Back to the saved value: %s", savedText.c_str());
		ImGui::PopID();
		ImGui::PopID();
		return clicked;
	}
}
