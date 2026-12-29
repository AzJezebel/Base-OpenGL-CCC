#include "Physics/CharacterController.h"

#include <algorithm>
#include <cmath>

namespace Physics
{
	static constexpr int MAX_SLIDES = 4;
	static constexpr float GROUND_CHECK = 2.f * SOURCE_UNIT;
	static constexpr float LEAVE_GROUND_SPEED = 140.f * SOURCE_UNIT; // going up faster than this is never "on the ground"
	static constexpr float WALKABLE_NORMAL_Y = 0.7f;                 // steepest slope, about 45 degrees
	static constexpr float CROUCH_EYE_SPEED = 3.f;                   // m/s
	static constexpr float STEP_SMOOTHING = 14.f;                    // higher is faster

	void CharacterController::Teleport(const glm::vec3& feetPosition)
	{
		m_position = feetPosition;
		m_velocity = glm::vec3(0.f);
		m_grounded = false;
		m_crouched = false;
		m_sprinting = false;
		m_fatigue = 0.f;
		m_landingSpeed = 0.f;
		m_eyeHeight = STAND_EYE;
		m_stepOffset = 0.f;
		m_eye = m_position + glm::vec3(0.f, m_eyeHeight, 0.f);
		m_previousEye = m_eye;
	}

	float CharacterController::ConsumeLandingSpeed()
	{
		const float speed = m_landingSpeed;
		m_landingSpeed = 0.f;
		return speed;
	}

	// The order matters. Jumping before friction is what makes bunny hopping possible:
	// a jump on the first tick after landing loses no speed.
	void CharacterController::Tick(const PlayerInput& input, const CollisionWorld& world, float dt)
	{
		m_previousEye = m_eye;

		PushOut(world);
		UpdateCrouch(input.m_crouch, world);

		// It starts on the ground, and continues during a jump
		const bool canSprint = input.m_sprint && input.m_forward > 0.f && !input.m_walk && !m_crouched;
		m_sprinting = canSprint && (m_grounded || m_sprinting);

		m_fatigue = std::max(m_fatigue - m_settings.m_landingFatigue / m_settings.m_fatigueDuration * dt, 0.f);

		// Half of the gravity before the move, half after: jumps are the same height at any tick rate
		if (!m_grounded)
			m_velocity.y -= m_settings.m_gravity * dt * 0.5f;

		TryJump(input, dt);

		const float yaw = glm::radians(input.m_yaw);
		const glm::vec3 forward(std::cos(yaw), 0.f, std::sin(yaw));
		const glm::vec3 right(-forward.z, 0.f, forward.x);

		glm::vec3 wishDir = forward * input.m_forward + right * input.m_right;
		const float inputLength = glm::length(wishDir);
		if (inputLength > 0.f)
			wishDir /= inputLength;
		float wishSpeed = GetRunSpeed() * std::min(inputLength, 1.f); // diagonals are not faster

		const bool wasGrounded = m_grounded;
		const float fallSpeed = -m_velocity.y;

		if (m_grounded)
		{
			if (m_crouched)
				wishSpeed *= m_settings.m_crouchFactor;
			else if (input.m_walk)
				wishSpeed *= m_settings.m_walkFactor;
			wishSpeed *= 1.f - m_fatigue;

			m_velocity.y = 0.f;
			ApplyFriction(dt);
			// Accelerating from the run speed keeps slow walks stronger than friction
			Accelerate(wishDir, wishSpeed, GetRunSpeed(), m_settings.m_groundAccel, dt);
			GroundMove(world, dt);
		}
		else
		{
			Accelerate(wishDir, std::min(wishSpeed, m_settings.m_airSpeedCap), wishSpeed, m_settings.m_airAccel, dt);
			SlideMove(world, dt);
		}

		UpdateGrounded(world);

		if (m_grounded)
		{
			m_velocity.y = 0.f;

			if (!wasGrounded)
			{
				m_landingSpeed = std::max(m_landingSpeed, fallSpeed);
				if (m_settings.m_strictBhop)
				{
					// A full jump costs everything, a small drop almost nothing
					const float impact = std::clamp(fallSpeed / m_settings.m_jumpSpeed, 0.f, 1.f);
					m_fatigue = std::max(m_fatigue, m_settings.m_landingFatigue * impact);
				}
			}
		}
		else
		{
			m_velocity.y -= m_settings.m_gravity * dt * 0.5f;
		}

		UpdateEye(dt);
	}

	// ---- Velocity ----------------------------------------------------------

	void CharacterController::TryJump(const PlayerInput& input, float dt)
	{
		const bool wantsJump = input.m_jumpPressed || (m_settings.m_autoBhop && input.m_jumpHeld);
		if (!m_grounded || !wantsJump)
			return;

		float jumpSpeed = m_settings.m_jumpSpeed;

		if (m_settings.m_strictBhop)
		{
			const float limit = GetRunSpeed() * m_settings.m_strictSpeedLimit;
			const float speed = GetHorizontalSpeed();
			if (speed > limit)
			{
				m_velocity.x *= limit / speed;
				m_velocity.z *= limit / speed;
			}

			jumpSpeed *= 1.f - m_fatigue;
		}

		m_velocity.y = jumpSpeed - m_settings.m_gravity * dt * 0.5f;
		m_grounded = false;
	}

	void CharacterController::ApplyFriction(float dt)
	{
		const float speed = GetHorizontalSpeed();
		if (speed < 0.005f)
		{
			m_velocity = glm::vec3(0.f);
			return;
		}

		const float drop = std::max(speed, m_settings.m_stopSpeed) * m_settings.m_friction * dt;
		m_velocity *= std::max(speed - drop, 0.f) / speed;
	}

	// Only the speed along wishDir is limited, not the total speed. In the air wishSpeed is tiny,
	// so pressing forward does almost nothing, but pushing sideways while turning the view keeps
	// "missing" above 0: the velocity turns with you and grows. That is air strafing.
	void CharacterController::Accelerate(const glm::vec3& wishDir, float wishSpeed, float accelSpeed, float accel, float dt)
	{
		const float missing = wishSpeed - glm::dot(m_velocity, wishDir);
		if (missing > 0.f)
			m_velocity += wishDir * std::min(accel * accelSpeed * dt, missing);
	}

	// ---- Movement and collision --------------------------------------------

	AABB CharacterController::GetBox(const glm::vec3& feet, bool crouched) const
	{
		const float half = WIDTH * 0.5f;
		const float height = crouched ? CROUCH_HEIGHT : STAND_HEIGHT;
		return { feet - glm::vec3(half, 0.f, half), feet + glm::vec3(half, height, half) };
	}

	bool CharacterController::IsFree(const CollisionWorld& world, const glm::vec3& feet, bool crouched) const
	{
		glm::vec3 push;
		return !world.FindPushOut(GetBox(feet, crouched), push);
	}

	// Moves with the velocity and slides along what it hits
	void CharacterController::SlideMove(const CollisionWorld& world, float dt)
	{
		float timeLeft = dt;

		for (int i = 0; i < MAX_SLIDES && timeLeft > 0.f; ++i)
		{
			const glm::vec3 delta = m_velocity * timeLeft;
			const SweepHit hit = world.Sweep(GetBox(m_position, m_crouched), delta);

			m_position += delta * hit.m_fraction;
			if (!hit.m_hit)
				break;

			// Removes the part of the velocity that goes into the surface
			m_velocity -= hit.m_normal * glm::dot(m_velocity, hit.m_normal);
			timeLeft *= 1.f - hit.m_fraction;
		}
	}

	void CharacterController::GroundMove(const CollisionWorld& world, float dt)
	{
		const glm::vec3 startPosition = m_position;
		const glm::vec3 startVelocity = m_velocity;
		const glm::vec3 up(0.f, m_settings.m_stepHeight, 0.f);

		// 1. Without climbing
		SlideMove(world, dt);
		const glm::vec3 flatPosition = m_position;
		const glm::vec3 flatVelocity = m_velocity;

		// 2. If something blocked us, the same move from one step higher, then back down
		if (flatVelocity != startVelocity)
		{
			m_position = startPosition;
			m_velocity = startVelocity;

			m_position += up * world.Sweep(GetBox(m_position, m_crouched), up).m_fraction;
			const float climbed = m_position.y - startPosition.y;
			SlideMove(world, dt);
			const glm::vec3 down(0.f, -climbed, 0.f);
			m_position += down * world.Sweep(GetBox(m_position, m_crouched), down).m_fraction;

			// Keeps the one that went further
			const auto distance = [&startPosition](const glm::vec3& position)
			{
				return glm::length(glm::vec2(position.x - startPosition.x, position.z - startPosition.z));
			};
			if (distance(m_position) <= distance(flatPosition) + 1e-5f)
			{
				m_position = flatPosition;
				m_velocity = flatVelocity;
			}
		}

		// 3. Stay on the ground when walking down stairs
		const SweepHit ground = world.Sweep(GetBox(m_position, m_crouched), -up);
		if (ground.m_hit && ground.m_normal.y >= WALKABLE_NORMAL_Y)
			m_position -= up * ground.m_fraction;

		m_stepOffset -= m_position.y - startPosition.y;
	}

	void CharacterController::UpdateGrounded(const CollisionWorld& world)
	{
		m_grounded = false;
		if (m_velocity.y > LEAVE_GROUND_SPEED)
			return;

		const glm::vec3 down(0.f, -GROUND_CHECK, 0.f);
		const SweepHit hit = world.Sweep(GetBox(m_position, m_crouched), down);
		if (hit.m_hit && hit.m_normal.y >= WALKABLE_NORMAL_Y)
		{
			m_position += down * hit.m_fraction;
			m_grounded = true;
		}
	}

	// Only useful when an object is moved onto the player, or when starting inside a wall
	void CharacterController::PushOut(const CollisionWorld& world)
	{
		glm::vec3 push;
		for (int i = 0; i < 4 && world.FindPushOut(GetBox(m_position, m_crouched), push); ++i)
			m_position += push;
	}

	// ---- Crouch and view ---------------------------------------------------

	void CharacterController::UpdateCrouch(bool wantsCrouch, const CollisionWorld& world)
	{
		if (wantsCrouch == m_crouched)
			return;

		// In the air the legs are pulled up instead of lowering the head: that is the crouch jump
		const float legs = m_grounded ? 0.f : STAND_HEIGHT - CROUCH_HEIGHT;
		const glm::vec3 offset(0.f, wantsCrouch ? legs : -legs, 0.f);

		if (!wantsCrouch && !IsFree(world, m_position + offset, false))
		{
			// Not enough room below: try to stand up from here (or stay crouched under a ceiling)
			if (m_grounded || !IsFree(world, m_position, false))
				return;
			m_crouched = false;
			return;
		}

		m_position += offset;
		m_eyeHeight -= offset.y; // the eyes do not move
		m_crouched = wantsCrouch;
	}

	void CharacterController::UpdateEye(float dt)
	{
		const float target = m_crouched ? CROUCH_EYE : STAND_EYE;
		const float maxChange = CROUCH_EYE_SPEED * dt;
		m_eyeHeight += std::clamp(target - m_eyeHeight, -maxChange, maxChange);

		m_stepOffset *= std::exp(-STEP_SMOOTHING * dt);
		m_stepOffset = std::clamp(m_stepOffset, -m_settings.m_stepHeight, m_settings.m_stepHeight);

		m_eye = m_position + glm::vec3(0.f, m_eyeHeight + m_stepOffset, 0.f);
	}
}
