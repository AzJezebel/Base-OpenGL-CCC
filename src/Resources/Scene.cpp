#include "Resources/Scene.h"

#include "Resources/ResourcesManager.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace Resources
{
	// ---- SceneObject -------------------------------------------------------

	glm::mat4 SceneObject::GetMatrix(const ObjectState* state) const
	{
		if (state == nullptr)
			return m_transform.GetMatrix();

		Physics::Transform moved = m_transform;
		moved.m_position += state->m_offset;
		moved.m_scale *= state->m_scale;
		moved.m_rotation.y += state->m_spin;
		return moved.GetMatrix();
	}

	Physics::AABB SceneObject::GetBounds(const ObjectState* state) const
	{
		const Model& model = state != nullptr && state->m_model ? *state->m_model : *m_model;
		return model.GetBounds().Transformed(GetMatrix(state));
	}

	bool SceneObject::IsObstacle() const
	{
		return m_solid && std::none_of(m_behaviours.begin(), m_behaviours.end(),
			[](const Gameplay::BehaviourList::Entry& entry) { return entry.m_behaviour->IsPassable(); });
	}

	bool SceneObject::IsZone() const
	{
		return std::any_of(m_behaviours.begin(), m_behaviours.end(),
			[](const Gameplay::BehaviourList::Entry& entry) { return entry.m_behaviour->IsZone(); });
	}

	std::optional<Gameplay::Usage> SceneObject::GetUsage() const
	{
		for (const Gameplay::BehaviourList::Entry& entry : m_behaviours)
		{
			if (std::optional<Gameplay::Usage> usage = entry.m_behaviour->GetUsage())
				return usage;
		}
		return std::nullopt;
	}

	const ObjectState* FindState(const LevelState* level, const SceneObject& object)
	{
		if (level == nullptr)
			return nullptr;

		const auto it = level->m_objects.find(object.m_handle);
		return it != level->m_objects.end() ? &it->second : nullptr;
	}

	// ---- Editing -----------------------------------------------------------

	SceneObject& Scene::Add(ResourcesManager& resources, const std::string& name, const std::string& modelSource)
	{
		SceneObject object;
		object.m_name = name;
		object.m_modelSource = modelSource;
		object.m_model = resources.GetModel(modelSource);
		object.m_handle = m_nextHandle++;

		m_objects.push_back(object);
		return m_objects.back();
	}

	SceneObject& Scene::Insert(const SceneObject& object)
	{
		SceneObject copy = object;
		copy.m_handle = m_nextHandle++;
		if (!copy.m_id.empty())
			copy.m_id = MakeUniqueId(copy.m_id);

		m_objects.push_back(copy);
		return m_objects.back();
	}

	SceneObject* Scene::AddModelFile(ResourcesManager& resources, const std::filesystem::path& path, const glm::vec3& position)
	{
		const std::shared_ptr<Model> model = resources.LoadModel(path);
		if (!model)
			return nullptr;

		SceneObject& object = Add(resources, path.stem().u8string(), ResourcesManager::MakeSource(path));

		object.m_transform.m_position = position;

		const glm::vec3 size = model->GetSize();
		const float biggestSide = std::max({ size.x, size.y, size.z });
		if (biggestSide > 0.f)
		{
			const float scale = 2.f / biggestSide;
			object.m_transform.m_scale = glm::vec3(scale);
			object.m_transform.m_position = position - model->GetCenter() * scale;
		}

		return &object;
	}

	void Scene::Remove(size_t index)
	{
		if (index < m_objects.size())
			m_objects.erase(m_objects.begin() + static_cast<std::ptrdiff_t>(index));
	}

	const SceneObject* Scene::FindByHandle(unsigned int handle) const
	{
		const auto it = std::find_if(m_objects.begin(), m_objects.end(),
			[handle](const SceneObject& object) { return object.m_handle == handle; });
		return it != m_objects.end() ? &*it : nullptr;
	}

	std::string Scene::MakeUniqueId(const std::string& base) const
	{
		const auto isUsed = [this](const std::string& id)
		{
			return std::any_of(m_objects.begin(), m_objects.end(),
				[&id](const SceneObject& object) { return object.m_id == id; });
		};

		std::string id = base;
		for (int number = 2; isUsed(id); ++number)
			id = base + "_" + std::to_string(number);
		return id;
	}

	void Scene::RenameId(size_t index, const std::string& newId)
	{
		const std::string oldId = m_objects[index].m_id;
		if (newId == oldId)
			return;

		m_objects[index].m_id.clear(); // so it does not count as "already used"
		const std::string id = newId.empty() ? newId : MakeUniqueId(newId);
		m_objects[index].m_id = id;

		if (oldId.empty())
			return;

		class TargetRenamer : public Gameplay::FieldVisitor
		{
		public:
			TargetRenamer(const std::string& from, const std::string& to) : m_from(from), m_to(to) {}

			void AddTargets(const Gameplay::Field& /*field*/, std::vector<std::string>& ids) override
			{
				if (m_to.empty())
					ids.erase(std::remove(ids.begin(), ids.end(), m_from), ids.end());
				else
					std::replace(ids.begin(), ids.end(), m_from, m_to);
			}

		private:
			std::string m_from;
			std::string m_to;
		};

		TargetRenamer renamer(oldId, id);
		for (const SceneObject& object : m_objects)
		{
			for (const Gameplay::BehaviourList::Entry& entry : object.m_behaviours)
				entry.m_behaviour->Describe(renamer);
		}
	}

	// ---- Use ---------------------------------------------------------------

	void Scene::BuildCollision(Physics::CollisionWorld& world, const LevelState* level) const
	{
		world.Clear();

		const auto add = [&](const SceneObject& object)
		{
			if (object.IsObstacle() && object.m_visible)
				world.Add(object.GetBounds(FindState(level, object)));
		};

		std::for_each(m_objects.begin(), m_objects.end(), add);
		if (level != nullptr)
			std::for_each(level->m_spawned.begin(), level->m_spawned.end(), add);
	}

	void Scene::Draw(const Shader& shader, const LowRenderer::Camera& camera, float aspectRatio,
		const LevelState* level, bool wireframe) const
	{
		shader.Use();

		// Same for every object
		shader.SetMat4("viewProjection", camera.GetProjectionMatrix(aspectRatio) * camera.GetViewMatrix());
		shader.SetVec3("viewPos", camera.GetPosition());
		shader.SetVec3("light.direction", m_light.m_direction);
		shader.SetVec3("light.color", m_light.m_color);
		shader.SetFloat("light.ambient", m_light.m_ambient);
		shader.SetFloat("light.diffuse", m_light.m_diffuse);
		shader.SetFloat("light.specular", m_light.m_specular);
		shader.SetInt("material.diffuseMap", 0);

		SendLamps(shader, camera.GetPosition(), level);

		for (const SceneObject& object : m_objects)
			DrawObject(object, shader, level, wireframe);
		if (level != nullptr)
		{
			for (const SceneObject& object : level->m_spawned)
				DrawObject(object, shader, level, wireframe);
		}

		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	}

	void Scene::SendLamps(const Shader& shader, const glm::vec3& viewPosition, const LevelState* level) const
	{
		using LowRenderer::Lamp;
		std::vector<Lamp> lamps;

		const auto add = [&](const SceneObject& object)
		{
			const ObjectState* state = FindState(level, object);
			if (!object.m_visible || (state != nullptr && state->m_gone))
				return;

			for (const Gameplay::BehaviourList::Entry& entry : object.m_behaviours)
			{
				std::optional<Lamp> lamp = entry.m_behaviour->GetLamp();
				if (!lamp)
					continue;

				const glm::mat4 matrix = object.GetMatrix(state);
				const glm::vec3 direction = glm::mat3(matrix) * lamp->m_direction;
				const float length = glm::length(direction);
				lamp->m_position = glm::vec3(matrix[3]);
				lamp->m_direction = length > 0.f ? direction / length : glm::vec3(0.f, -1.f, 0.f);
				if (state != nullptr)
					lamp->m_color *= state->m_lampPower;
				lamps.push_back(*lamp);
			}
		};
		std::for_each(m_objects.begin(), m_objects.end(), add);
		if (level != nullptr)
			std::for_each(level->m_spawned.begin(), level->m_spawned.end(), add);

		if (level != nullptr)
			lamps.insert(lamps.end(), level->m_lamps.begin(), level->m_lamps.end());

		if (lamps.size() > static_cast<size_t>(Lamp::MAX_COUNT))
		{
			const auto distance = [&](const Lamp& lamp) { return glm::distance(lamp.m_position, viewPosition); };
			std::nth_element(lamps.begin(), lamps.begin() + Lamp::MAX_COUNT, lamps.end(),
				[&](const Lamp& a, const Lamp& b) { return distance(a) < distance(b); });
			lamps.resize(static_cast<size_t>(Lamp::MAX_COUNT));
		}

		// Packed: position + range, direction + cosine of the edge of the cone, color
		std::vector<glm::vec4> positions, directions, colors;
		for (const Lamp& lamp : lamps)
		{
			positions.emplace_back(lamp.m_position, std::max(lamp.m_range, 0.01f));
			directions.emplace_back(lamp.m_direction, std::cos(glm::radians(lamp.m_angle * 0.5f)));
			colors.emplace_back(lamp.m_color, 0.f);
		}
		shader.SetInt("lampCount", static_cast<int>(lamps.size()));
		shader.SetVec4Array("lampPosition", positions);
		shader.SetVec4Array("lampDirection", directions);
		shader.SetVec4Array("lampColor", colors);
	}

	void Scene::DrawObject(const SceneObject& object, const Shader& shader, const LevelState* level, bool wireframe)
	{
		const ObjectState* state = FindState(level, object);
		if (!object.m_visible || (state != nullptr && state->m_gone))
			return;

		// Zones: outlines while editing, nothing while playing
		const bool isZone = object.IsZone();
		if (isZone && level != nullptr)
			return;

		const glm::mat4 model = object.GetMatrix(state);
		const bool highlighted = state != nullptr && state->m_highlighted;
		const bool replaced = state != nullptr && state->m_texture != nullptr;
		const Texture* texture = replaced ? state->m_texture.get() : object.m_texture.get();

		shader.SetMat4("model", model);
		shader.SetMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
		shader.SetVec3("objectColor", highlighted ? object.m_color * 1.6f : object.m_color);
		shader.SetBool("showGrid", object.m_grid);

		shader.SetBool("hasOwnTexture", texture != nullptr);
		shader.SetVec3("ownTextureColor", replaced ? glm::vec3(1.f) : object.m_color); // the images of the player keep their colors
		shader.SetFloat("tiling", texture != nullptr ? object.m_tiling : 0.f);
		shader.SetVec3("tilingOrigin", texture != nullptr && object.m_tiling > 0.f ? object.GetBounds(state).m_min : glm::vec3(0.f));
		shader.SetVec2("texCoordScale", state != nullptr ? state->m_texCoordScale : glm::vec2(1.f));
		const bool glows = std::any_of(object.m_behaviours.begin(), object.m_behaviours.end(),
			[](const Gameplay::BehaviourList::Entry& entry) { return entry.m_behaviour->IsGlowing(); });
		shader.SetFloat("flameTime", state != nullptr ? state->m_flameTime : 0.f);
		shader.SetBool("isLamp", glows);
		shader.SetBool("fullBright", glows || (state != nullptr && state->m_fullBright));

		glPolygonMode(GL_FRONT_AND_BACK, wireframe || isZone ? GL_LINE : GL_FILL);
		const Model& shape = state != nullptr && state->m_model ? *state->m_model : *object.m_model;
		shape.Draw(shader, texture, state != nullptr ? state->m_detailTexture.get() : nullptr);
	}
}
