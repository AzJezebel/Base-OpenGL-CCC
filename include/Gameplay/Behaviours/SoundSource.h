#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// Makes a sound: music, a fire, an object that is used...
	class SoundSource : public Behaviour
	{
	public:
		enum class When
		{
			START,  // of the level
			USE,    // the player uses the object. Again: stops a loop
			SIGNAL  // of a button or a trigger. Again: stops a loop
		};

		void Describe(FieldVisitor& fields) override;
		bool ReceivesSignals() const override { return m_when == When::SIGNAL; }
		std::optional<Usage> GetUsage() const override;

		void OnStart(GameSession& game, const Resources::SceneObject& object) const override;
		void OnUse(GameSession& game, const Resources::SceneObject& object) const override;
		void OnSignal(GameSession& game, const Resources::SceneObject& object) const override;

		std::string m_file;
		When m_when = When::START;
		bool m_loop = false;
		float m_volume = 0.6f;
		float m_pitch = 1.f;
		float m_distance = 0.f; // meters, 0: the same everywhere
		std::string m_prompt = "Listen";

	private:
		void Play(GameSession& game, const Resources::SceneObject& object) const;
	};
}
