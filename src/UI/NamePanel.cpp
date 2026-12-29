#include "UI/NamePanel.h"

#include "Gameplay/Showroom.h"
#include "UI/GameStyle.h"
#include "UI/ReadingPanel.h"

#include <imgui.h>
#include <imgui_stdlib.h>

namespace UI
{
	void NamePanel::Open()
	{
		m_mustFocus = true;
	}

	bool NamePanel::Draw(Gameplay::Showroom& showroom, const std::string& plate, const std::string& label, bool isPlate)
	{
		bool close = false;
		PlaceNextToObject();
		BeginPanel((label + "###name").c_str(), ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove);
		if (m_mustFocus)
		{
			ImGui::SetKeyboardFocusHere();
			m_mustFocus = false;
		}

		std::string name = showroom.GetName(plate);
		ImGui::SetNextItemWidth(Scaled(370.f));
		const bool enter = ImGui::InputTextWithHint("##text", isPlate ? "Name of the painting" : "Your text", &name, ImGuiInputTextFlags_EnterReturnsTrue);
		if (ImGui::IsItemEdited())
			showroom.SetName(plate, name);
		if (ImGui::IsItemDeactivatedAfterEdit())
			showroom.SaveNames();
		if (isPlate)
			ImGui::TextDisabled("About 50 letters fit on the plate.");

		if (showroom.IsStatusError())
			ImGui::TextColored({ 1.f, 0.45f, 0.4f, 1.f }, "%s", showroom.GetStatus().c_str());
		if (ImGui::Button("Done", { Scaled(370.f), Scaled(40.f) }) || enter)
			close = true;
		EndPanel();
		return close;
	}
}
