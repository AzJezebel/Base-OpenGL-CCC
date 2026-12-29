#pragma once

#include "Core/JsonFile.h"
#include "Gameplay/BehaviourList.h"
#include "LowRenderer/Camera.h"
#include "LowRenderer/Lamp.h"
#include "LowRenderer/Light.h"
#include "Physics/CollisionWorld.h"
#include "Physics/Transform.h"
#include "Resources/GameSettings.h"
#include "Resources/Model.h"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace Resources
{
	class ResourcesManager;

	// What a game in progress changes on an object, without touching the object itself
	struct ObjectState
	{
		glm::vec3 m_offset{ 0.f };
		glm::vec3 m_scale{ 1.f };  // multiplied with the one of the object
		float m_spin = 0.f;        // degrees, around the vertical axis
		bool m_gone = false;       // until the level restarts
		bool m_highlighted = false;
		std::shared_ptr<Model> m_model;     // instead of the one of the object
		std::shared_ptr<Texture> m_texture; // instead of the one of the object
		std::shared_ptr<Texture> m_detailTexture; // for the materials that keep their own texture, see Model::Draw
		glm::vec2 m_texCoordScale{ 1.f };   // smaller than 1: only the middle of the texture
		bool m_fullBright = false; // not darkened by the light
		std::optional<float> m_waitProgress; // 0 to 1, if the object cannot be used again yet
		float m_flameTime = 0.f;   // seconds, bends the object like a flame. 0: still
		float m_lampPower = 1.f;   // multiplied with the light of the object, if it is a lamp
	};
	using ObjectStates = std::unordered_map<unsigned int, ObjectState>; // by SceneObject::m_handle

	// Link between an object and the prefab it comes from
	struct PrefabLink
	{
		std::string m_file;                         // empty: not linked
		std::shared_ptr<const Core::Json> m_parent; // the prefab as it was when the object was last updated
	};

	// A shape, plus the gameplay parts it needs
	struct SceneObject
	{
		std::string m_id;          // only needed to be the target of another object, unique
		std::string m_name;
		std::string m_modelSource; // "cube", "sphere", "plane", or a file in resources/
		std::shared_ptr<Model> m_model;
		Physics::Transform m_transform;
		glm::vec3 m_color{ 1.f };  // multiplied with the material color
		std::string m_textureSource; // file in resources/, empty: the texture of the model
		std::shared_ptr<Texture> m_texture;
		float m_tiling = 0.f;      // size of the texture in meters, 0: stretched on the shape
		bool m_visible = true;
		bool m_solid = true;       // blocks the player, with a box around the object
		bool m_grid = false;       // draws a line every meter

		Gameplay::BehaviourList m_behaviours;
		PrefabLink m_prefab;

		unsigned int m_handle = 0; // given by the scene, different for each object, never saved

		bool IsObstacle() const; // blocks the player: solid, and no behaviour makes it passable
		bool IsZone() const;     // only visible in the editor
		std::optional<Gameplay::Usage> GetUsage() const;

		glm::mat4 GetMatrix(const ObjectState* state = nullptr) const;
		Physics::AABB GetBounds(const ObjectState* state = nullptr) const;
	};

	// Everything a game in progress changes in the level
	struct LevelState
	{
		ObjectStates m_objects;
		std::vector<LowRenderer::Lamp> m_lamps; // lights of the effects
		std::vector<SceneObject> m_spawned; // objects that are not in the scene, added during the game
	};

	// The state of an object, or nullptr if nothing changed
	const ObjectState* FindState(const LevelState* level, const SceneObject& object);

	// The content of a level. Saved and loaded by SceneSerializer.
	class Scene
	{
	public:
		// The returned references are valid until the list changes
		SceneObject& Add(ResourcesManager& resources, const std::string& name, const std::string& modelSource);
		SceneObject& Insert(const SceneObject& object); // a copy, with a new id if it is already used
		SceneObject& Duplicate(size_t index) { return Insert(SceneObject(m_objects[index])); }

		// Loads a file and scales it to about 2 units, whatever its original size. nullptr if it fails.
		SceneObject* AddModelFile(ResourcesManager& resources, const std::filesystem::path& path, const glm::vec3& position);

		void Remove(size_t index);

		const SceneObject* FindByHandle(unsigned int handle) const;
		std::string MakeUniqueId(const std::string& base) const; // door, door_2, door_3...
		void RenameId(size_t index, const std::string& newId);   // also updates the objects that target it

		// "level" is nullptr while editing
		void BuildCollision(Physics::CollisionWorld& world, const LevelState* level) const;
		void Draw(const Shader& shader, const LowRenderer::Camera& camera, float aspectRatio,
			const LevelState* level, bool wireframe) const;

		std::string m_name = "New scene";
		glm::vec3 m_spawnPosition{ 0.f }; // feet of the player
		float m_spawnYaw = -90.f;         // degrees, -90 looks towards -Z
		float m_killHeight = -30.f;       // falling below this respawns the player
		LowRenderer::Light m_light;
		glm::vec3 m_backgroundColor{ 0.13f, 0.14f, 0.18f };
		GameSettings m_settings;
		std::vector<SceneObject> m_objects;

	private:
		void SendLamps(const Shader& shader, const glm::vec3& viewPosition, const LevelState* level) const;
		static void DrawObject(const SceneObject& object, const Shader& shader, const LevelState* level, bool wireframe);

		unsigned int m_nextHandle = 1;
	};
}
