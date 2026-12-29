#pragma once

#include "LowRenderer/Gpu.h"
#include "LowRenderer/Halo.h"
#include "Resources/Shader.h"

#include <memory>

namespace Resources { class ResourcesManager; }

namespace LowRenderer
{
	class Camera;

	// The shapes are computed in HaloVertex.glsl from the time: there is nothing to update or to store
	class HaloRenderer
	{
	public:
		explicit HaloRenderer(Resources::ResourcesManager& resources);
		~HaloRenderer();

		HaloRenderer(const HaloRenderer&) = delete;
		HaloRenderer& operator=(const HaloRenderer&) = delete;

		// After the scene, in the same image: the walls hide it. "feet": position of the player.
		void Draw(const Halo& halo, const glm::vec3& feet, const Camera& camera, float aspectRatio) const;

	private:
		std::shared_ptr<Resources::Shader> m_shader;
		Gpu::Geometry m_noVertices; // the shaders make them
	};
}
