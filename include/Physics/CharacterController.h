#pragma once

#include "Physics/CollisionWorld.h"

#include <glm/glm.hpp>

namespace Physics
{
	// 1 Source engine unit = 1 inch
	constexpr float SOURCE_UNIT = 0.0254f;

	// In meters and seconds. The defaults are the CS:GO values.
	struct MovementSettings
	{
		float m_maxSpeed = 250.f * SOURCE_UNIT;     // running with the knife
		float m_walkFactor = 0.52f;
		float m_sprintFactor = 1.4f;                // not in CS:GO
		float m_crouchFactor = 0.34f;
		float m_groundAccel = 5.5f;
		float m_friction = 5.2f;
		float m_stopSpeed = 80.f * SOURCE_UNIT;     // below this speed, friction stops shrinking

		float m_airAccel = 12.f;
		float m_airSpeedCap = 30.f * SOURCE_UNIT;   // the secret of air strafing, see Accelerate()

		float m_gravity = 800.f * SOURCE_UNIT;
		float m_jumpSpeed = 302.f * SOURCE_UNIT;
		float m_stepHeight = 18.f * SOURCE_UNIT;

		// Bunny hopping
		bool m_strictBhop = true;           // false: speed is never limited, like community bhop servers
		bool m_autoBhop = false;            // hold the jump key instead of timing each jump
		float m_strictSpeedLimit = 1.1f;    // strict: maximum speed when jumping, relative to m_maxSpeed
		float m_landingFatigue = 0.2f;      // strict: speed and jump lost right after a landing
		float m_fatigueDuration = 0.4f;     // strict: time to recover
	};

	// What the player asks for during one tick
	struct PlayerInput
	{
		float m_forward = 0.f;      // -1 to 1
		float m_right = 0.f;        // -1 to 1
		float m_yaw = -90.f;        // same convention as the camera, in degrees
		bool m_jumpPressed = false; // pressed since the last tick
		bool m_jumpHeld = false;
		bool m_crouch = false;
		bool m_walk = false;
		bool m_sprint = false;      // only forward, and not while walking or crouching
	};

	// Player movement in the style of the Source engine. Call Tick() at a fixed rate.
	class CharacterController
	{
	public:
		void Teleport(const glm::vec3& feetPosition);
		void Tick(const PlayerInput& input, const CollisionWorld& world, float dt);

		// Between the last two ticks (alpha from 0 to 1), so the view is smooth at any FPS
		glm::vec3 GetEyePosition(float alpha) const { return glm::mix(m_previousEye, m_eye, alpha); }

		const glm::vec3& GetPosition() const { return m_position; } // feet
		AABB GetBounds() const { return GetBox(m_position, m_crouched); }
		const glm::vec3& GetVelocity() const { return m_velocity; }
		float GetHorizontalSpeed() const { return glm::length(glm::vec2(m_velocity.x, m_velocity.z)); }
		bool IsGrounded() const { return m_grounded; }
		bool IsCrouched() const { return m_crouched; }
		bool IsSprinting() const { return m_sprinting; }
		float GetRunSpeed() const { return m_settings.m_maxSpeed * (m_sprinting ? m_settings.m_sprintFactor : 1.f) + m_speedBonus; } // m/s, without walking or crouching

		// Fall speed of the last landing, only once (0 if there was none)
		float ConsumeLandingSpeed();

		MovementSettings m_settings;
		float m_speedBonus = 0.f; // m/s, for example a blessing

		static constexpr float WIDTH = 32.f * SOURCE_UNIT;
		static constexpr float STAND_HEIGHT = 72.f * SOURCE_UNIT;
		static constexpr float CROUCH_HEIGHT = 54.f * SOURCE_UNIT;
		static constexpr float STAND_EYE = 64.f * SOURCE_UNIT;
		static constexpr float CROUCH_EYE = 46.f * SOURCE_UNIT;

	private:
		AABB GetBox(const glm::vec3& feet, bool crouched) const;
		bool IsFree(const CollisionWorld& world, const glm::vec3& feet, bool crouched) const;

		void UpdateCrouch(bool wantsCrouch, const CollisionWorld& world);
		void TryJump(const PlayerInput& input, float dt);
		void ApplyFriction(float dt);
		void Accelerate(const glm::vec3& wishDir, float wishSpeed, float accelSpeed, float accel, float dt);

		void GroundMove(const CollisionWorld& world, float dt);
		void SlideMove(const CollisionWorld& world, float dt);
		void UpdateGrounded(const CollisionWorld& world);
		void PushOut(const CollisionWorld& world);
		void UpdateEye(float dt);

		glm::vec3 m_position{ 0.f };
		glm::vec3 m_velocity{ 0.f };
		bool m_grounded = false;
		bool m_crouched = false;
		bool m_sprinting = false;
		float m_fatigue = 0.f;
		float m_landingSpeed = 0.f;

		glm::vec3 m_eye{ 0.f };
		glm::vec3 m_previousEye{ 0.f };
		float m_eyeHeight = STAND_EYE;
		float m_stepOffset = 0.f; // hides the sudden height change of a step
	};
}
