#include "UI/Crosshair.h"

#include "UI/GameStyle.h"
#include "UI/RevertButton.h"

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include <algorithm>

namespace UI
{
	using Resources::CrosshairSettings;

	void DrawCrosshair(ImDrawList& draw, const ImVec2& center, const CrosshairSettings& crosshair)
	{
		const glm::vec3& rgb = crosshair.m_color;
		const ImU32 color = ImGui::ColorConvertFloat4ToU32({ rgb.r, rgb.g, rgb.b, crosshair.m_opacity });
		const ImU32 dark = ImGui::ColorConvertFloat4ToU32({ 0.f, 0.f, 0.f, crosshair.m_outline ? crosshair.m_opacity * 0.5f : 0.f });
		const float radius = ScaledExactly(crosshair.m_size) * 0.5f;
		const float thickness = std::max(ScaledExactly(crosshair.m_thickness), 1.f);

		switch (crosshair.m_shape)
		{
		case CrosshairSettings::Shape::DOT:
			draw.AddCircle(center, radius + 0.5f, dark, 0, 1.f);
			draw.AddCircleFilled(center, radius, color);
			break;
		case CrosshairSettings::Shape::CIRCLE:
			draw.AddCircle(center, radius, dark, 0, thickness + 2.f);
			draw.AddCircle(center, radius, color, 0, thickness);
			break;
		case CrosshairSettings::Shape::CROSS:
		{
			// Without gap, it is one horizontal line and two halves of a vertical one: the middle is not drawn twice
			const float half = thickness * 0.5f;
			const float gap = ScaledExactly(crosshair.m_gap) * 0.5f;
			const float side = std::max(gap, half);
			const auto bar = [&](float left, float top, float right, float bottom)
			{
				const ImVec2 start(center.x + left, center.y + top);
				const ImVec2 end(center.x + right, center.y + bottom);
				draw.AddRect({ start.x - 1.f, start.y - 1.f }, { end.x + 1.f, end.y + 1.f }, dark);
				draw.AddRectFilled(start, end, color);
			};
			if (gap <= 0.f)
				bar(-radius, -half, radius, half);
			else if (radius > gap)
			{
				bar(-radius, -half, -gap, half);
				bar(gap, -half, radius, half);
			}
			if (radius > side)
			{
				bar(-half, -radius, half, -side);
				bar(-half, side, half, radius);
			}
			break;
		}
		case CrosshairSettings::Shape::NONE:
			break;
		}
	}

	void DrawCrosshairEditor(CrosshairSettings& crosshair, const CrosshairSettings& saved)
	{
		using Shape = CrosshairSettings::Shape;
		static constexpr const char* NAMES[] = { "Dot", "Cross", "Circle", "None" }; // same order as Shape
		const Reverter<CrosshairSettings> revert(crosshair, &saved);

		// On a dark and on a light wall
		const ImVec2 corner = ImGui::GetCursorScreenPos();
		const ImVec2 size(ImGui::GetContentRegionAvail().x, 60.f);
		ImGui::Dummy(size);
		ImDrawList& draw = *ImGui::GetWindowDrawList();
		const float half = size.x * 0.5f;
		draw.PushClipRect(corner, { corner.x + size.x, corner.y + size.y }, true);
		draw.AddRectFilled(corner, { corner.x + half, corner.y + size.y }, IM_COL32(60, 38, 24, 255));
		draw.AddRectFilled({ corner.x + half, corner.y }, { corner.x + size.x, corner.y + size.y }, IM_COL32(214, 210, 200, 255));
		DrawCrosshair(draw, { corner.x + half * 0.5f, corner.y + size.y * 0.5f }, crosshair);
		DrawCrosshair(draw, { corner.x + half * 1.5f, corner.y + size.y * 0.5f }, crosshair);
		draw.PopClipRect();

		int shape = static_cast<int>(crosshair.m_shape);
		if (ImGui::Combo("Shape", &shape, NAMES, IM_ARRAYSIZE(NAMES)))
		{
			// The size of a dot makes a cross invisible
			crosshair.m_shape = static_cast<Shape>(shape);
			if (crosshair.m_shape == Shape::DOT)
				crosshair.m_size = CrosshairSettings().m_size;
			else
				crosshair.m_size = std::max(crosshair.m_size, 22.f);
		}
		if (crosshair.m_shape != saved.m_shape && DrawRevertButton(NAMES[static_cast<int>(saved.m_shape)]))
			crosshair = saved;
		if (crosshair.m_shape == Shape::NONE)
			return;

		ImGui::SliderFloat("Size", &crosshair.m_size, 1.f, 80.f, "%.1f");
		ImGui::SetItemTooltip("In pixels, on a screen of 1080 lines.");
		revert(&CrosshairSettings::m_size);
		if (crosshair.m_shape != Shape::DOT)
		{
			ImGui::SliderFloat("Thickness", &crosshair.m_thickness, 1.f, 10.f, "%.1f");
			revert(&CrosshairSettings::m_thickness);
		}
		if (crosshair.m_shape == Shape::CROSS)
		{
			ImGui::SliderFloat("Gap", &crosshair.m_gap, 0.f, 60.f, "%.1f");
			revert(&CrosshairSettings::m_gap);
		}
		ImGui::ColorEdit3("Color", glm::value_ptr(crosshair.m_color));
		revert(&CrosshairSettings::m_color);
		ImGui::SliderFloat("Opacity", &crosshair.m_opacity, 0.f, 1.f);
		revert(&CrosshairSettings::m_opacity);
		ImGui::Checkbox("Dark outline", &crosshair.m_outline);
		ImGui::SetItemTooltip("To see it on a white wall.");
		revert(&CrosshairSettings::m_outline);
	}
}
