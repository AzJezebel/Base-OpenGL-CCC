#pragma once

#include "States/AppState.h"
#include "UI/BookPanel.h"
#include "UI/NamePanel.h"

#include <string>

namespace States
{
	// An object of the level opened a panel. The game continues behind, without the player's control.
	class PanelState : public AppStateBase
	{
	public:
		using AppStateBase::AppStateBase;

		void OnEnter(std::optional<AppState> from) override;
		void OnExit(AppState to) override;
		void Update(float deltaTime) override;
		void DrawUI() override;

	private:
		UI::BookPanel m_bookPanel;
		UI::NamePanel m_namePanel;
		std::string m_dropSlot; // image that receives a file dropped on the window, empty: none
	};
}
