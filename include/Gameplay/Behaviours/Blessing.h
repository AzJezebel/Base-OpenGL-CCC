#pragma once

#include "Gameplay/Behaviour.h"
#include "LowRenderer/Halo.h"

namespace Gameplay
{
	// The player prays near the object: big text, a halo around him, and more speed for a while. Then he has to wait before the next one.
	class Blessing : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		std::optional<Usage> GetUsage() const override;
		void OnStart(GameSession& game, const Resources::SceneObject& object) const override;
		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;
		void OnUse(GameSession& game, const Resources::SceneObject& object) const override;

		std::string m_prompt = "Pray";
		std::string m_text = "! B L E S S E D !";
		float m_cooldown = 15.f; // seconds
		float m_duration = 4.f;  // seconds, of the halo
		float m_range = 2.6f;    // meters
		LowRenderer::Halo::Shape m_effect = LowRenderer::Halo::Shape::CONCAVE;
		glm::vec3 m_color{ 1.f, 0.78f, 0.3f };
		float m_speedBonus = 10.f; // m/s
		float m_speedDuration = 30.f;

		enum class SoundMode
		{
			ONCE,
			LOOP_HALO, // until the halo has faded
			LOOP_SPEED // while the player is faster
		};
		std::string m_sound = "sounds/Blessing_sound.mp3";
		float m_soundVolume = 0.6f;
		SoundMode m_soundMode = SoundMode::ONCE;
	};
}
