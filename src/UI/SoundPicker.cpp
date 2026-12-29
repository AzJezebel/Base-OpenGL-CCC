#include "UI/SoundPicker.h"

#include "Audio/AudioManager.h"

#include <imgui.h>

namespace UI
{
	void DrawSoundPicker(const char* label, std::string& file)
	{
		const std::string shown = file.empty() ? "(none)" : file.substr(file.rfind('/') + 1);
		if (!ImGui::BeginCombo(label, shown.c_str(), ImGuiComboFlags_HeightLarge))
			return;

		if (ImGui::Selectable("(none)", file.empty()))
			file.clear();
		const std::vector<std::string> sounds = Audio::FindSounds();
		for (const std::string& sound : sounds)
		{
			if (ImGui::Selectable(sound.substr(sound.rfind('/') + 1).c_str(), sound == file))
				file = sound;
		}
		ImGui::TextDisabled("From resources/sounds: wav, mp3, flac, ogg");
		ImGui::EndCombo();
	}
}
