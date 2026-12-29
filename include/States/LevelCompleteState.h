#pragma once

#include "States/AppState.h"

namespace States
{
	// The exit was reached. The level keeps living behind the menu, without the player's control.
	class LevelCompleteState : public AppStateBase
	{
	public:
		using AppStateBase::AppStateBase;

		void OnEnter(std::optional<AppState> from) override;
		void Update(float deltaTime) override;
		void DrawUI() override;
	};
}
