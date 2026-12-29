#pragma once

#include "States/AppState.h"

namespace States
{
	// Fly around and edit the level
	class EditorState : public AppStateBase
	{
	public:
		using AppStateBase::AppStateBase;

		void OnEnter(std::optional<AppState> from) override;
		void OnExit(AppState to) override;
		void Update(float deltaTime) override;

	private:
		float m_editorFov = 45.f; // kept while playing: the game has its own
	};
}
