#include "LowRenderer/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace LowRenderer
{
	Camera::Camera()
	{
		UpdateVectors();
	}

	void Camera::Move(const glm::vec3& direction, float deltaTime)
	{
		m_position += (m_right * direction.x + m_worldUp * direction.y + m_front * direction.z) * m_speed * deltaTime;
	}

	void Camera::Rotate(const glm::vec2& degrees)
	{
		SetRotation(m_yaw + degrees.x, m_pitch + degrees.y);
	}

	void Camera::SetRotation(float yaw, float pitch)
	{
		m_yaw = yaw;
		m_pitch = std::clamp(pitch, -89.f, 89.f); // no flip at the poles

		UpdateVectors();
	}

	void Camera::Zoom(float offset)
	{
		m_fov = std::clamp(m_fov - offset * 2.f, 10.f, 90.f);
	}

	glm::mat4 Camera::GetViewMatrix() const
	{
		const glm::vec3 up = glm::cross(m_right, m_front);
		const glm::vec3 eye = m_position + m_right * m_viewOffset.m_right + up * m_viewOffset.m_up;

		const glm::mat4 roll = glm::rotate(glm::mat4(1.f), glm::radians(-m_viewOffset.m_roll), { 0.f, 0.f, -1.f });
		return roll * glm::lookAt(eye, eye + m_front, m_worldUp);
	}

	glm::mat4 Camera::GetProjectionMatrix(float aspectRatio) const
	{
		return glm::perspective(glm::radians(m_fov + m_viewOffset.m_fov), aspectRatio, NEAR_PLANE, FAR_PLANE);
	}

	std::optional<ScreenPoint> Camera::GetScreenPoint(const glm::vec3& point, float aspectRatio) const
	{
		static constexpr float MARGIN = 1.6f; // 1 is the edge of the screen

		const glm::mat4 projection = GetProjectionMatrix(aspectRatio);
		const glm::vec4 position = projection * GetViewMatrix() * glm::vec4(point, 1.f);
		if (position.w <= NEAR_PLANE)
			return std::nullopt;

		const glm::vec2 centered = glm::vec2(position) / position.w;
		if (std::abs(centered.x) > MARGIN || std::abs(centered.y) > MARGIN)
			return std::nullopt;
		return ScreenPoint{ { centered.x * 0.5f + 0.5f, 0.5f - centered.y * 0.5f }, projection[1][1] * 0.5f / position.w };
	}

	void Camera::UpdateVectors()
	{
		const float yaw = glm::radians(m_yaw);
		const float pitch = glm::radians(m_pitch);

		m_front = glm::normalize(glm::vec3(
			std::cos(yaw) * std::cos(pitch),
			std::sin(pitch),
			std::sin(yaw) * std::cos(pitch)));
		m_right = glm::normalize(glm::cross(m_front, m_worldUp));
	}
}
