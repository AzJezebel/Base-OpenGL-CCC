#pragma once

#include "Gameplay/GameSession.h"

#include <string>

namespace UI
{
	void DrawCollectedCounts(const Gameplay::GameSession& session);

	// Counts, messages, and what can be used. "useKey" is the key shown in the prompt.
	void DrawGameHud(const Gameplay::GameSession& session, const std::string& useKey, bool withPrompt = true);
}
