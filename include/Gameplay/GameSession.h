#pragma once

#include "Gameplay/Reading.h"
#include "Gameplay/SoundRequest.h"
#include "LowRenderer/Halo.h"
#include "Physics/AABB.h"
#include "Resources/Scene.h"

#include <glm/glm.hpp>

#include <any>
#include <map>
#include <optional>
#include <string>
#include <typeindex>
#include <utility>
#include <vector>

namespace Gameplay
{
	class Showroom;

	enum class Panel
	{
		NONE,
		EXPAND, // make the room longer
		IMAGES, // change the pictures and the textures
		BOOKS,  // write the titles of a shelf
		NAME,   // write on a plate
		TEXT    // change the text of an information panel
	};

	// One attempt at a level: runs the behaviours, and remembers what changed since the start.
	// It never changes the scene, so a level can be saved at any time, even while playing.
	class GameSession
	{
	public:
		// "showroom" keeps what the player makes in the level. It can be nullptr.
		void Start(const Resources::Scene& scene, Showroom* showroom = nullptr);
		void Stop();
		bool IsRunning() const { return m_running; }

		// Once per frame: doors, animations, and what the player is looking at
		void Update(const Resources::Scene& scene, const Physics::AABB& player,
			const glm::vec3& eye, const glm::vec3& viewDirection, float dt);

		// Once per physics tick: what the player is touching. Returns true if the player must respawn.
		bool Touch(const Resources::Scene& scene, const Physics::AABB& player);

		// Uses the object the player is looking at
		void Interact(const Resources::Scene& scene);

		// ---- For the behaviours ------------------------------------------------

		// Memory of a behaviour for one object, with its default values the first time
		template<class T>
		T& GetState(const Resources::SceneObject& object)
		{
			std::any& state = m_behaviourStates[{ object.m_handle, typeid(T) }];
			if (!state.has_value())
				state = T();
			return *std::any_cast<T>(&state);
		}

		// Position, visibility... of the object
		Resources::ObjectState& GetObjectState(const Resources::SceneObject& object) { return m_level.m_objects[object.m_handle]; }

		Resources::ObjectState& GetObjectState(unsigned int handle) { return m_level.m_objects[handle]; }

		void AddToTotal(const std::string& kind, int value) { m_counts[kind].m_total += value; }
		void Collect(const std::string& kind, int value) { m_counts[kind].m_collected += value; }
		int GetCollected(const std::string& kind) const;

		void SendSignal(const std::vector<std::string>& targets); // received at the end of the current event
		void SetCheckpoint(const Resources::SceneObject& zone);
		void RespawnPlayer() { m_mustRespawn = true; }
		void CompleteLevel() { m_complete = true; }
		void ShowMessage(const std::string& message);
		void ShowBanner(const std::string& text); // big, in the middle of the screen
		void GiveSpeed(float bonus, float duration); // m/s, seconds. Replaces the previous one.
		void StartHalo(LowRenderer::Halo::Shape shape, const glm::vec3& color, float duration); // light around the player

		// The sound of the object replaces the one it was making. It is not heard before the end of the frame.
		void PlaySound(const Resources::SceneObject& object, SoundRequest request);
		void StopSound(const Resources::SceneObject& object) { PlaySound(object, {}); }
		void PrepareSound(const std::string& file) { m_soundFiles.push_back(file); } // from OnStart, so that it starts without delay

		// From OnTouch: the player can use this zone, without looking at something precise
		void OfferUse(const Resources::SceneObject& zone, const std::string& prompt);

		// Opens a panel in front of the game. "slot" and "label" are the image to change.
		void OpenPanel(Panel panel, const std::string& slot = "", const std::string& label = "") { m_panel = { panel, slot, label }; }

		// The closest object that "accepts" returns true for, nullptr if there is none within "distance" (meters).
		// It goes through the whole level: once is enough, not at each frame.
		template<class Condition>
		const Resources::SceneObject* FindClosest(const glm::vec3& position, float distance, Condition&& accepts) const
		{
			const Resources::SceneObject* closest = nullptr;
			if (m_scene == nullptr)
				return closest;
			ForEachObject(*m_scene, [&](const Resources::SceneObject& object)
			{
				const float current = glm::length(object.m_transform.m_position - position);
				if (current <= distance && accepts(object))
				{
					closest = &object;
					distance = current;
				}
			});
			return closest;
		}

		Showroom* GetShowroom() const { return m_showroom; }
		int GetExpansions() const; // blocks added by the player

		const Physics::AABB& GetPlayerBounds() const { return m_player; }
		float GetAnimationTime() const { return m_animationTime; }

		// ---- For the rest of the game --------------------------------------------

		const Resources::LevelState& GetLevel() const { return m_level; }
		const glm::vec3& GetRespawnPosition() const { return m_respawnPosition; }
		bool IsComplete() const { return m_complete; }
		float GetTime() const { return m_time; }

		struct PanelRequest
		{
			Panel m_panel = Panel::NONE;
			std::string m_slot;
			std::string m_label;
		};
		const PanelRequest& GetPanel() const { return m_panel; }
		void ClosePanel() { m_panel = {}; }

		struct Banner
		{
			std::string m_text;
			float m_time = 0.f; // since it appeared
			float m_duration = 0.f;

			bool IsVisible() const { return m_time < m_duration && !m_text.empty(); }
		};

		struct Count
		{
			int m_collected = 0;
			int m_total = 0;
		};
		const std::map<std::string, Count>& GetCounts() const { return m_counts; }
		const Resources::SceneObject* GetFocusedObject(const Resources::Scene& scene) const { return m_focused != 0 ? FindObject(scene, m_focused) : nullptr; }
		std::optional<Reading> GetReading(const Resources::Scene& scene) const; // on the object in front of the player, or close to him
		// For GameAudio: what happened since the last call
		std::vector<SoundRequest> TakeSounds() { return std::exchange(m_sounds, {}); }
		std::vector<std::string> TakeSoundFiles() { return std::exchange(m_soundFiles, {}); }
		bool TakeRestarted() { return std::exchange(m_restarted, false); }
		const Banner& GetBanner() const { return m_banner; }
		const LowRenderer::Halo& GetHalo() const { return m_halo; }
		float GetSpeedBonus() const { return m_speedTime > 0.f ? m_speedBonus : 0.f; } // m/s
		// Part of the wait that is done, from 0 to 1, if the object in front of the player must wait before being used again
		std::optional<float> GetWaitProgress() const { return m_waitProgress; }
		const std::string& GetPrompt() const { return m_prompt; }   // empty when there is nothing to use
		const std::string& GetMessage() const { return m_message; } // empty after a few seconds

	private:
		void UpdateFocus(const Resources::Scene& scene, const glm::vec3& eye, const glm::vec3& viewDirection);
		const Resources::SceneObject* FindFacingObject(const Resources::Scene& scene, const glm::vec3& eye, const glm::vec3& viewDirection) const;
		void UpdateHaloLight();
		std::pair<const Resources::SceneObject*, Reading> FindNearReading(const Resources::Scene& scene) const;
		void DeliverSignals(const Resources::Scene& scene);
		void SpawnExpansions(const Resources::Scene& scene);
		const Resources::SceneObject* FindObject(const Resources::Scene& scene, unsigned int handle) const;

		// The objects of the scene, then the ones added during the game
		template<class Function>
		void ForEachObject(const Resources::Scene& scene, Function&& function) const
		{
			for (const Resources::SceneObject& object : scene.m_objects)
				function(object);
			for (const Resources::SceneObject& object : m_level.m_spawned)
				function(object);
		}

		Resources::LevelState m_level;
		const Resources::Scene* m_scene = nullptr; // only valid during the events of the behaviours
		Showroom* m_showroom = nullptr;
		int m_spawnedExpansions = 0;
		PanelRequest m_panel;
		std::map<std::pair<unsigned int, std::type_index>, std::any> m_behaviourStates;
		std::vector<std::string> m_signals; // ids waiting for DeliverSignals
		std::map<std::string, Count> m_counts;

		Physics::AABB m_player;
		glm::vec3 m_respawnPosition{ 0.f };
		unsigned int m_checkpoint = 0;
		unsigned int m_focused = 0;
		unsigned int m_zone = 0; // zone that can be used, see OfferUse
		std::string m_zonePrompt;
		std::string m_prompt;
		std::string m_message;
		Banner m_banner;
		LowRenderer::Halo m_halo;
		std::optional<float> m_waitProgress;
		float m_speedBonus = 0.f;
		float m_speedTime = 0.f; // seconds left
		float m_messageTime = 0.f;
		float m_time = 0.f;
		float m_animationTime = 0.f;
		std::vector<SoundRequest> m_sounds;
		std::vector<std::string> m_soundFiles;
		bool m_restarted = false;
		bool m_mustRespawn = false;
		bool m_complete = false;
		bool m_running = false;
	};
}
