#include "UI/Fonts.h"

#include "Core/Files.h"
#include "Core/Paths.h"

#include <imgui.h>

#include <cstring>
#include <iostream>
#include <optional>
#include <string>

namespace UI
{
	// They belong to ImGui. nullptr if the file is missing.
	static ImFont* s_titleFont = nullptr;
	static ImFont* s_gameFont = nullptr;

	static ImFont* LoadFont(const char* name)
	{
		const std::optional<std::string> file = Core::ReadFile(Core::GetResourcesDir() / name);
		if (!file)
		{
			std::cerr << "[UI] resources/" << name << " is missing" << std::endl;
			return nullptr;
		}

		void* copy = ImGui::MemAlloc(file->size()); // ImGui frees it
		std::memcpy(copy, file->data(), file->size());
		return ImGui::GetIO().Fonts->AddFontFromMemoryTTF(copy, static_cast<int>(file->size()));
	}

	void LoadFonts()
	{
		ImGui::GetIO().Fonts->AddFontDefault(); // the first one is the one of the editor
		s_titleFont = LoadFont(TITLE_FONT_FILE);
		s_gameFont = LoadFont(GAME_FONT_FILE);
	}

	ImFont* GetTitleFont()
	{
		return s_titleFont != nullptr ? s_titleFont : ImGui::GetFont();
	}

	ImFont* GetGameFont()
	{
		return s_gameFont != nullptr ? s_gameFont : ImGui::GetFont();
	}
}
