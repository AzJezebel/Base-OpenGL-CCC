#pragma once

#include "States/AppState.h"

#include <string>

namespace States
{
	// The game is frozen, with a menu on top
	class PausedState : public AppStateBase
	{
	public:
		using AppStateBase::AppStateBase;

		void OnEnter(std::optional<AppState> from) override;
		void Update(float deltaTime) override;
		void DrawUI() override;

	private:
		void SaveConfiguration();

		std::string m_saveMessage;
		bool m_saveFailed = false;
	};
}
