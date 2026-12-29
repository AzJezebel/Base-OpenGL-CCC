#pragma once

#include "States/AppState.h"

namespace States
{
	// The player controls the character
	class PlayingState : public AppStateBase
	{
	public:
		using AppStateBase::AppStateBase;

		void OnEnter(std::optional<AppState> from) override;
		void Update(float deltaTime) override;
		void DrawUI() override;

	private:
		void SetRoomOpen(bool open);
		bool DrawReading() const;

		bool m_roomOpen = false;    // the player changes the room while walking
		bool m_lookingAround = false; // mouse captured only while the button is held
	};
}
