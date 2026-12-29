#include "UI/ValueClipboard.h"

#include <imgui.h>

#include <exception>

namespace UI
{
	static constexpr const char* KIND = "copied";
	static constexpr const char* VALUES = "values";

	void DrawCopyButton(const std::string& kind, const Core::Json& values)
	{
		if (ImGui::SmallButton("Copy"))
			ImGui::SetClipboardText(Core::JsonToText({ { KIND, kind }, { VALUES, values } }).c_str());
		ImGui::SetItemTooltip("Copies all the values below.");
	}

	std::optional<CopiedValues> ReadClipboard()
	{
		const char* text = ImGui::GetClipboardText();
		if (text == nullptr)
			return std::nullopt;
		try
		{
			const Core::Json json = Core::JsonFromText(text);
			if (json.is_object() && json.contains(KIND) && json[KIND].is_string() && json.contains(VALUES) && json[VALUES].is_object())
				return CopiedValues{ json[KIND].get<std::string>(), json[VALUES] };
		}
		catch (const std::exception&)
		{
			// Any other text
		}
		return std::nullopt;
	}

	std::optional<Core::Json> DrawPasteButton(const std::string& kind, const std::string& label)
	{
		// The clipboard is only read here: it can be long, or an image
		std::optional<Core::Json> pasted;
		if (ImGui::SmallButton("Paste"))
		{
			const std::optional<CopiedValues> copied = ReadClipboard();
			if (copied && copied->m_kind == kind)
				pasted = copied->m_values;
			else
				ImGui::OpenPopup("PasteError");
		}
		ImGui::SetItemTooltip("Replaces the values below with the ones you copied.");
		DrawPasteError("Copy the values of another \"" + label + "\" first.");
		return pasted;
	}

	void DrawPasteError(const std::string& text)
	{
		if (!ImGui::BeginPopup("PasteError"))
			return;
		ImGui::TextUnformatted(text.c_str());
		ImGui::EndPopup();
	}
}
