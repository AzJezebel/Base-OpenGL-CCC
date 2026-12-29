#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// The object is a lamp. It turns with the object.
	class LampSource : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		std::optional<LowRenderer::Lamp> GetLamp() const override;
		bool IsGlowing() const override { return m_glow; }

		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;

		glm::vec3 m_color{ 1.f, 0.62f, 0.3f };
		float m_intensity = 1.f;
		float m_range = 10.f;
		glm::vec3 m_direction{ 0.f, -1.f, 0.f };
		float m_angle = 90.f;
		float m_flicker = 0.f;
		bool m_glow = false;
	};
}
