#include "UI/ExportPanel.h"

#include "Core/Platform.h"
#include "Export/GameExporter.h"
#include "Resources/ImageImport.h"
#include "Resources/SceneManager.h"

#include <imgui.h>
#include <imgui_stdlib.h>

#include <cstdio>
#include <exception>
#include <filesystem>

namespace UI
{
	void ExportPanel::Draw(Resources::SceneManager& scenes, Export::GameExporter& exporter)
	{
		ImGui::BeginDisabled(exporter.IsBusy());
		if (ImGui::Button("Export this level as a game..."))
		{
			m_title = scenes.GetCurrent().m_name;
			m_popupOpen = true;
		}
		ImGui::EndDisabled();

		if (exporter.IsBusy())
		{
			// Until the number of files is known, the bar only moves to show that it works
			const float progress = exporter.GetProgress();
			char percent[16];
			std::snprintf(percent, sizeof(percent), "%.0f %%", static_cast<double>(progress * 100.f));
			ImGui::ProgressBar(progress >= 0.f ? progress : static_cast<float>(-ImGui::GetTime()), { -1.f, 0.f }, progress >= 0.f ? percent : "");
		}

		if (!exporter.GetStatus().empty())
		{
			const ImVec4 color = exporter.IsStatusError() ? ImVec4(1.f, 0.45f, 0.4f, 1.f) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
			ImGui::PushStyleColor(ImGuiCol_Text, color);
			ImGui::TextWrapped("%s", exporter.GetStatus().c_str());
			ImGui::PopStyleColor();
		}

		if (!exporter.IsBusy() && !exporter.GetLastFolder().empty() && ImGui::Button("Open the exported folder"))
			Core::Platform::OpenFolder(exporter.GetLastFolder());
	}

	void ExportPanel::DrawPopup(Resources::SceneManager& scenes, Export::GameExporter& exporter)
	{
		if (!m_popupOpen)
			return;

		const char* title = "Export a game";
		if (!ImGui::IsPopupOpen(title))
			ImGui::OpenPopup(title);

		ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, { 0.5f, 0.5f });
		if (ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
		{
			if (ImGui::IsWindowAppearing())
				ImGui::SetKeyboardFocusHere();
			const bool enter = ImGui::InputText("Name of the game", &m_title, ImGuiInputTextFlags_EnterReturnsTrue);
			ImGui::Checkbox("With my paintings, textures, books and blocks", &m_withMuseum);
			ImGui::SetItemTooltip("What you added while playing this level is the start of the game.\nOff: the player starts with an empty museum.");
			ImGui::TextDisabled("Creates exports/%s, with only the .exe inside.\nA previous export with this name is replaced, but not what was added while playing it.", m_title.c_str());

			DrawIconChoice();
			ImGui::Separator();

			bool done = false;
			const bool isReady = m_noIcon || m_icon.m_width > 0;
			if (!isReady)
				ImGui::TextUnformatted("Choose an image for the icon, or check \"No icon\".");
			ImGui::BeginDisabled(!isReady);
			if (ImGui::Button("Export") || (enter && isReady))
			{
				exporter.Start(scenes.GetCurrent(), scenes.GetCurrentFile(), m_title, m_withMuseum, m_noIcon ? Resources::Pixels() : m_icon);
				done = true;
			}
			ImGui::EndDisabled();
			ImGui::SameLine();
			if (ImGui::Button("Cancel"))
				done = true;

			if (done)
			{
				m_popupOpen = false;
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
	}

	void ExportPanel::DrawIconChoice()
	{
		static constexpr float PREVIEW = 64.f;

		ImGui::SeparatorText("Icon of the .exe and of the window");
		ImGui::BeginDisabled(m_noIcon);
		if (m_iconTexture)
			ImGui::Image(static_cast<ImTextureID>(m_iconTexture->GetID()), { PREVIEW, PREVIEW }, { 0.f, 1.f }, { 1.f, 0.f }); // OpenGL starts at the bottom
		else
			ImGui::Button("?", { PREVIEW, PREVIEW });
		ImGui::SameLine();

		ImGui::BeginGroup();
		if (ImGui::Button(m_iconTexture ? "Choose another image..." : "Choose an image..."))
		{
			const std::filesystem::path file = Core::Platform::ChooseImage();
			if (!file.empty())
			{
				try
				{
					m_icon = Resources::LoadIcon(file);
					m_iconTexture = std::make_shared<Resources::Texture>(m_icon);
					m_iconName = file.filename().u8string();
					m_iconError.clear();
				}
				catch (const std::exception& error)
				{
					m_iconError = error.what();
				}
			}
		}
		ImGui::TextDisabled("%s", m_iconName.empty() ? "png, jpg or bmp. Best size: 256 x 256 px, square." : m_iconName.c_str());
		if (!m_iconError.empty())
			ImGui::TextColored({ 1.f, 0.45f, 0.4f, 1.f }, "%s", m_iconError.c_str());
		ImGui::EndGroup();
		ImGui::EndDisabled();

		ImGui::Checkbox("No icon (the default one of Windows)", &m_noIcon);
	}
}
