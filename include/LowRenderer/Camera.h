#pragma once

#include <glm/glm.hpp>

#include <optional>

namespace LowRenderer
{
	// Added to the view only: it does not change the direction of the camera
	struct ViewOffset
	{
		float m_right = 0.f; // meters
		float m_up = 0.f;    // meters
		float m_roll = 0.f;  // degrees, positive leans to the right
		float m_fov = 0.f;   // degrees
	};

	struct ScreenPoint
	{
		glm::vec2 m_position{ 0.f }; // from 0 to 1, from the top left corner
		float m_meter = 0.f;         // size of one meter at this place, relative to the height of the screen
	};

	// Flies freely, or follows the eyes of the player
	class Camera
	{
	public:
		static constexpr float NEAR_PLANE = 0.1f;
		static constexpr float FAR_PLANE = 200.f;

		Camera();

		void Move(const glm::vec3& direction, float deltaTime); // x: right, y: up, z: forward
		void Rotate(const glm::vec2& degrees);                  // x: yaw, y: pitch
		void Zoom(float offset);

		glm::mat4 GetViewMatrix() const;
		glm::mat4 GetProjectionMatrix(float aspectRatio) const;
		// Where a point of the world is. Nothing if it is behind the camera or far outside the screen.
		std::optional<ScreenPoint> GetScreenPoint(const glm::vec3& point, float aspectRatio) const;
		const glm::vec3& GetPosition() const { return m_position; }
		const glm::vec3& GetRight() const { return m_right; }
		const glm::vec3& GetFront() const { return m_front; }
		float GetYaw() const { return m_yaw; }

		void SetPosition(const glm::vec3& position) { m_position = position; }
		void SetRotation(float yaw, float pitch); // degrees
		void SetViewOffset(const ViewOffset& offset) { m_viewOffset = offset; }

		// Edited directly by the debug panel
		float m_speed = 4.f;
		float m_fov = 45.f;

	private:
		void UpdateVectors();

		glm::vec3 m_position{ -1.f, 1.2f, 9.f };
		glm::vec3 m_front{ 0.f, 0.f, -1.f };
		glm::vec3 m_right{ 1.f, 0.f, 0.f };
		glm::vec3 m_worldUp{ 0.f, 1.f, 0.f };

		ViewOffset m_viewOffset;
		float m_yaw = -90.f;
		float m_pitch = -10.f;

	};
}
