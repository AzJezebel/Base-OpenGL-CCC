#include "LowRenderer/HaloRenderer.h"

#include "Core/Paths.h"
#include "LowRenderer/Camera.h"
#include "Resources/ResourcesManager.h"

#include <glad/glad.h>

namespace LowRenderer
{
	static constexpr int SPARKS = 220;
	static constexpr int RING_PARTS = 96;
	static constexpr int TUBE_ROWS = 96; // same as in HaloVertex.glsl

	HaloRenderer::HaloRenderer(Resources::ResourcesManager& resources)
	{
		const std::filesystem::path shaders = Core::GetResourcesDir() / "shaders";
		m_shader = resources.LoadShader(shaders / "HaloVertex.glsl", shaders / "HaloFragment.glsl");
		m_noVertices = Gpu::CreateEmptyGeometry();
	}

	HaloRenderer::~HaloRenderer()
	{
		Gpu::DeleteGeometry(m_noVertices);
	}

	void HaloRenderer::Draw(const Halo& halo, const glm::vec3& feet, const Camera& camera, float aspectRatio) const
	{
		const float strength = halo.GetStrength();
		if (strength <= 0.f)
			return;

		m_shader->Use();
		m_shader->SetMat4("viewProjection", camera.GetProjectionMatrix(aspectRatio) * camera.GetViewMatrix());
		m_shader->SetVec3("cameraRight", camera.GetRight());
		m_shader->SetVec3("cameraUp", glm::cross(camera.GetRight(), camera.GetFront()));
		m_shader->SetVec3("feet", feet);
		m_shader->SetVec3("eye", camera.GetPosition());
		m_shader->SetVec3("color", halo.m_color);
		m_shader->SetFloat("time", halo.m_time);
		m_shader->SetFloat("strength", strength);

		// Light is mostly added to the image, so the order does not matter
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
		glBindVertexArray(m_noVertices.m_vertexArray);

		m_shader->SetInt("shape", 0);
		glDrawArraysInstanced(GL_TRIANGLES, 0, 6, SPARKS);
		m_shader->SetInt("shape", 2); // on the floor
		glDrawArrays(GL_TRIANGLES, 0, 6 * RING_PARTS);
		if (halo.m_shape == Halo::Shape::RINGS)
		{
			m_shader->SetInt("shape", 1); // rings that go up
			glDrawArraysInstanced(GL_TRIANGLES, 0, 6 * RING_PARTS, 3);
		}
		else
		{
			m_shader->SetInt("shape", 3); // tube
			m_shader->SetInt("tube", static_cast<int>(halo.m_shape));
			m_shader->SetVec3("facing", glm::cross(glm::vec3(0.f, 1.f, 0.f), camera.GetRight())); // always horizontal
			glDrawArraysInstanced(GL_TRIANGLES, 0, 6 * RING_PARTS, TUBE_ROWS);
		}

		glBindVertexArray(0);
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
	}
}
