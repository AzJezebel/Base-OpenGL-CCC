#include "UI/ControlsPanel.h"

#include "Input/InputManager.h"
#include "UI/GameStyle.h"

#include <imgui.h>

#include <string>

namespace UI
{
	using namespace Input;

	static void DrawAction(InputManager& input, const ActionInfo& info)
	{
		ImGui::PushID(info.m_id);
		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(info.m_label);
		ImGui::TableNextColumn();

		// Copy: a click can change the list
		const std::vector<Binding> bindings = input.GetBindings(info.m_action);
		for (size_t i = 0; i < bindings.size(); ++i)
		{
			const std::string label = input.IsListeningTo(info.m_action, i) ? "Press a key..." : ToLabel(bindings[i]);

			ImGui::PushID(static_cast<int>(i));
			if (ImGui::Button((label + "###binding").c_str()))
				input.ListenForBinding(info.m_action, i);
			if (ImGui::IsItemClicked(ImGuiMouseButton_Right) && !input.IsListening())
			{
				input.RemoveBinding(info.m_action, i);
				input.Save();
			}
			ImGui::PopID();
			ImGui::SameLine();
		}

		const bool adding = input.IsListeningTo(info.m_action, bindings.size());
		if (ImGui::Button(adding ? "Press a key...###add" : "+###add"))
			input.ListenForBinding(info.m_action, bindings.size());

		for (const Action other : input.FindConflicts(info.m_action))
			ImGui::TextColored({ 1.f, 0.65f, 0.3f, 1.f }, "Also used by: %s", GetInfo(other).m_label);

		ImGui::PopID();
	}

	void ControlsPanel::Draw(InputManager& input)
	{
		if (m_inMenu)
		{
			const GameStyle style;
			const ImVec2 screen = ImGui::GetIO().DisplaySize;
			ImGui::SetNextWindowPos({ screen.x * 0.5f - Scaled(215.f), screen.y * 0.5f }, ImGuiCond_Appearing, { 1.f, 0.5f }); // next to the menu
			ImGui::SetNextWindowSize({ Scaled(615.f), Scaled(720.f) }, ImGuiCond_Appearing);
			BeginPanel("Controls###GameControls", ImGuiWindowFlags_None, &m_inMenu);
			DrawContent(input, false);
			EndPanel();
			return;
		}
		if (!m_visible)
			return;

		ImGui::SetNextWindowPos({ 340.f, 36.f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize({ 480.f, 520.f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);
		if (ImGui::Begin("Controls", nullptr, ImGuiWindowFlags_NoNavInputs))
			DrawContent(input, true);
		ImGui::End();
	}

	void ControlsPanel::DrawContent(InputManager& input, bool withEditor)
	{
		ImGui::TextDisabled("Click to change, right-click to remove, + to add.");
		ImGui::TextDisabled("For the left button, click outside of the panels.");
		if (!input.GetStatus().empty())
			ImGui::TextWrapped("%s", input.GetStatus().c_str());

		ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11.f);
		ImGui::SliderFloat("Sensitivity (CS:GO)", &input.m_sensitivity, 0.1f, 8.f);
		if (ImGui::IsItemDeactivatedAfterEdit())
			input.Save();

		if (ImGui::Button("Default controls"))
		{
			input.ResetToDefaults();
			input.Save();
		}

		const std::pair<Context, const char*> sections[] = {
			{ Context::GAME, "Game" }, { Context::EDITOR, "Editor" }, { Context::MENU, "Menus" }, { Context::GLOBAL, "Everywhere" },
		};
		for (const auto& [context, title] : sections)
		{
			// An exported game does not have these actions
			if (!withEditor && (context == Context::EDITOR || context == Context::GLOBAL))
				continue;

			ImGui::SeparatorText(title);
			if (!ImGui::BeginTable(title, 2))
				continue;

			ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 13.f);
			for (const ActionInfo& info : GetActions())
			{
				if (info.m_context == context)
					DrawAction(input, info);
			}
			ImGui::EndTable();
		}
	}
}
