#pragma once

#include "Core/JsonFile.h"

#include <optional>
#include <string>

namespace UI
{
	// "Copy" and "Paste" buttons for a group of values. They are copied as text in the clipboard of the computer:
	// they can be pasted in another level, in another window of the program, or in a message.
	//
	// "kind" is what the values are for, for example "blessing": only the same kind can be pasted.
	void DrawCopyButton(const std::string& kind, const Core::Json& values);
	std::optional<Core::Json> DrawPasteButton(const std::string& kind, const std::string& label); // when the user pastes

	// What is in the clipboard, or nothing if it does not come from DrawCopyButton
	struct CopiedValues
	{
		std::string m_kind;
		Core::Json m_values;
	};
	std::optional<CopiedValues> ReadClipboard();
	void DrawPasteError(const std::string& text); // small window, after ImGui::OpenPopup("PasteError")
}
