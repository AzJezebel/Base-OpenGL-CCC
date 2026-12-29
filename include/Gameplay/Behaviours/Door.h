#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// Slides open and closed each time it receives a signal
	class Door : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		bool ReceivesSignals() const override { return true; }

		void OnStart(GameSession& game, const Resources::SceneObject& object) const override;
		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;
		void OnSignal(GameSession& game, const Resources::SceneObject& object) const override;

		glm::vec3 m_openOffset{ 0.f, 3.f, 0.f };
		float m_speed = 3.f;
		bool m_startsOpen = false;

	private:
		// What changes during the game
		struct State
		{
			bool m_open = false; // or opening
		};
	};
}
