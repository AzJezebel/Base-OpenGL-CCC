#include "UI/BookPanel.h"

#include "Gameplay/BookSpines.h"
#include "Gameplay/Showroom.h"
#include "UI/GameStyle.h"
#include "UI/ReadingPanel.h"

#include <imgui.h>
#include <imgui_stdlib.h>

#include <vector>

namespace UI
{
	static constexpr int MAX_BOOKS = Gameplay::BookGrid::COUNT;

	void BookPanel::Open()
	{
		m_newTitle.clear();
		m_mustFocus = true;
	}

	bool BookPanel::Draw(Gameplay::Showroom& showroom, const std::string& shelf, const std::string& label)
	{
		bool close = false;
		PlaceNextToObject();
		BeginPanel((label + "###books").c_str(), ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove);
		const std::vector<std::string> titles = showroom.GetBooks(shelf); // a copy: the list changes below
		const int count = static_cast<int>(titles.size());
		ImGui::TextDisabled("%d / %d books. They are written on the shelf.", count, MAX_BOOKS);

		const ImGuiStyle& style = ImGui::GetStyle();
		const float titleWidth = Scaled(370.f) - ImGui::CalcTextSize("Add").x - 2.f * style.FramePadding.x - style.ItemSpacing.x;
		ImGui::BeginDisabled(count >= MAX_BOOKS);
		if (m_mustFocus)
		{
			ImGui::SetKeyboardFocusHere();
			m_mustFocus = false;
		}
		ImGui::SetNextItemWidth(titleWidth);
		const bool enter = ImGui::InputTextWithHint("##new", count >= MAX_BOOKS ? "The shelf is full" : "Title of a book", &m_newTitle, ImGuiInputTextFlags_EnterReturnsTrue);
		ImGui::SameLine();
		if ((ImGui::Button("Add") || enter) && !m_newTitle.empty())
		{
			showroom.AddBook(shelf, m_newTitle);
			m_newTitle.clear();
			m_mustFocus = true; // for the next one
		}
		ImGui::EndDisabled();

		ImGui::Separator();
		for (int i = 0; i < count; ++i)
		{
			ImGui::PushID(i);
			std::string title = titles[static_cast<size_t>(i)];
			ImGui::SetNextItemWidth(titleWidth);
			ImGui::InputText("##title", &title);
			if (ImGui::IsItemEdited())
				showroom.SetBook(shelf, static_cast<size_t>(i), title);
			if (ImGui::IsItemDeactivatedAfterEdit())
				showroom.SaveBooks();
			ImGui::SameLine();
			if (ImGui::Button("x"))
				showroom.RemoveBook(shelf, static_cast<size_t>(i));
			ImGui::SetItemTooltip("Remove this book");
			ImGui::PopID();
		}

		ImGui::Spacing();
		if (showroom.IsStatusError())
			ImGui::TextColored({ 1.f, 0.45f, 0.4f, 1.f }, "%s", showroom.GetStatus().c_str());
		if (ImGui::Button("Done", { Scaled(370.f), Scaled(40.f) }))
			close = true;
		EndPanel();
		return close;
	}
}
