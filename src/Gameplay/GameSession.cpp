#include "Gameplay/GameSession.h"

#include "Gameplay/Behaviours/Repeat.h"
#include "Gameplay/Showroom.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace Gameplay
{
	static constexpr float MESSAGE_DURATION = 2.5f;
	static constexpr float BANNER_DURATION = 3.5f;
	static constexpr float DETAIL_MARGIN = 0.12f; // meters around a small part, to aim at it easily

	void GameSession::Start(const Resources::Scene& scene, Showroom* showroom)
	{
		*this = GameSession();
		m_running = true;
		m_restarted = true;
		m_showroom = showroom;
		m_respawnPosition = scene.m_spawnPosition;

		for (const Resources::SceneObject& object : scene.m_objects)
		{
			for (const BehaviourList::Entry& entry : object.m_behaviours)
				entry.m_behaviour->OnStart(*this, object);
		}
		SpawnExpansions(scene);
		DeliverSignals(scene);
	}

	void GameSession::Stop()
	{
		*this = GameSession();
	}

	void GameSession::Update(const Resources::Scene& scene, const Physics::AABB& player,
		const glm::vec3& eye, const glm::vec3& viewDirection, float dt)
	{
		m_scene = &scene;
		m_player = player;
		if (!m_complete)
			m_time += dt;
		m_animationTime = std::fmod(m_animationTime + dt, 3600.f);

		m_banner.m_time += dt;
		m_halo.m_time += dt;
		m_speedTime = std::max(m_speedTime - dt, 0.f);
		UpdateHaloLight();

		m_messageTime -= dt;
		if (m_messageTime <= 0.f)
			m_message.clear();

		SpawnExpansions(scene);
		ForEachObject(scene, [&](const Resources::SceneObject& object)
		{
			for (const BehaviourList::Entry& entry : object.m_behaviours)
				entry.m_behaviour->OnUpdate(*this, object, dt);
		});
		DeliverSignals(scene);

		UpdateFocus(scene, eye, viewDirection);
	}

	bool GameSession::Touch(const Resources::Scene& scene, const Physics::AABB& player)
	{
		m_player = player;
		m_mustRespawn = false;
		m_zone = 0;

		ForEachObject(scene, [&](const Resources::SceneObject& object)
		{
			if (!object.m_visible || object.m_behaviours.IsEmpty())
				return;

			// Where the object is now, but without the small animation of the collectibles
			const Resources::ObjectState* state = Resources::FindState(&m_level, object);
			const bool isMoved = state != nullptr && object.IsZone();
			if ((state != nullptr && state->m_gone) || !object.GetBounds(isMoved ? state : nullptr).Overlaps(player))
				return;

			for (const BehaviourList::Entry& entry : object.m_behaviours)
				entry.m_behaviour->OnTouch(*this, object);
		});
		DeliverSignals(scene);

		return m_mustRespawn;
	}

	// Finds the first thing in front of the player. A wall hides what is behind it.
	void GameSession::UpdateFocus(const Resources::Scene& scene, const glm::vec3& eye, const glm::vec3& viewDirection)
	{
		if (m_focused != 0)
			m_level.m_objects[m_focused].m_highlighted = false;
		m_focused = 0;
		m_waitProgress.reset();
		m_prompt.clear();

		const Resources::SceneObject* closest = nullptr;
		std::optional<Usage> closestUsage;
		float closestDistance = std::numeric_limits<float>::max();

		ForEachObject(scene, [&](const Resources::SceneObject& object)
		{
			const Resources::ObjectState* state = Resources::FindState(&m_level, object);
			const std::optional<Usage> usage = object.GetUsage();
			if (!object.m_visible || (state != nullptr && state->m_gone) || (!usage && !object.IsObstacle()))
				return;

			// With its normal size: a narrow picture is used from anywhere in its frame
			Resources::ObjectState place = state != nullptr ? *state : Resources::ObjectState();
			place.m_scale = glm::vec3(1.f);

			const bool isDetail = usage && usage->m_onlyDetail;
			const Physics::AABB bounds = isDetail
				? (place.m_model ? place.m_model : object.m_model)->GetDetailBounds().Transformed(object.GetMatrix(&place)).Expanded(glm::vec3(DETAIL_MARGIN))
				: object.GetBounds(&place);

			float distance = 0.f;
			if (bounds.Raycast(eye, viewDirection, distance) && distance < closestDistance)
			{
				closest = &object;
				closestUsage = usage;
				closestDistance = distance;
			}
		});

		if (!closestUsage || closestDistance > closestUsage->m_distance)
		{
			if (m_zone != 0)
			{
				m_prompt = m_zonePrompt;
				return;
			}

			closest = FindFacingObject(scene, eye, viewDirection);
			if (closest == nullptr)
				return;
			closestUsage = closest->GetUsage();
		}

		m_focused = closest->m_handle;
		Resources::ObjectState& state = m_level.m_objects[m_focused];
		m_waitProgress = state.m_waitProgress;
		state.m_highlighted = !m_waitProgress;
		if (!m_waitProgress)
			m_prompt = closestUsage->m_prompt;
	}

	// The closest object that can be used without looking exactly at it
	const Resources::SceneObject* GameSession::FindFacingObject(const Resources::Scene& scene, const glm::vec3& eye, const glm::vec3& viewDirection) const
	{
		static constexpr float FACING = 0.6f; // cosine, about 50 degrees on each side

		const Resources::SceneObject* closest = nullptr;
		float closestDistance = std::numeric_limits<float>::max();
		const glm::vec2 view(viewDirection.x, viewDirection.z);

		ForEachObject(scene, [&](const Resources::SceneObject& object)
		{
			const std::optional<Usage> usage = object.GetUsage();
			const Resources::ObjectState* state = Resources::FindState(&m_level, object);
			if (!usage || !usage->m_facingIsEnough || !object.m_visible || (state != nullptr && state->m_gone))
				return;

			const Physics::AABB bounds = object.GetBounds(state);
			const glm::vec3 center = (bounds.m_min + bounds.m_max) * 0.5f;
			const glm::vec2 way(center.x - eye.x, center.z - eye.z);
			const float distance = glm::length(way);
			if (distance <= usage->m_distance && distance < closestDistance && glm::dot(way, view) >= FACING * distance * glm::length(view))
			{
				closest = &object;
				closestDistance = distance;
			}
		});
		return closest;
	}

	// The closest text shown because the player is near
	std::pair<const Resources::SceneObject*, Reading> GameSession::FindNearReading(const Resources::Scene& scene) const
	{
		const glm::vec3 player = (m_player.m_min + m_player.m_max) * 0.5f;
		std::pair<const Resources::SceneObject*, Reading> closest{ nullptr, {} };
		float closestDistance = std::numeric_limits<float>::max();

		ForEachObject(scene, [&](const Resources::SceneObject& object)
		{
			const Resources::ObjectState* state = Resources::FindState(&m_level, object);
			if (!object.m_visible || (state != nullptr && state->m_gone))
				return;

			for (const BehaviourList::Entry& entry : object.m_behaviours)
			{
				const std::optional<Reading> reading = entry.m_behaviour->Read(*this, object);
				if (!reading || reading->m_range <= 0.f)
					continue;

				const float distance = glm::length(glm::vec2(reading->m_place.x - player.x, reading->m_place.z - player.z));
				if (distance <= reading->m_range && distance < closestDistance)
				{
					closest = { &object, *reading };
					closestDistance = distance;
				}
			}
		});
		return closest;
	}

	std::optional<Reading> GameSession::GetReading(const Resources::Scene& scene) const
	{
		if (const Resources::SceneObject* focused = GetFocusedObject(scene))
		{
			for (const BehaviourList::Entry& entry : focused->m_behaviours)
			{
				if (std::optional<Reading> reading = entry.m_behaviour->Read(*this, *focused))
					return reading;
			}
		}

		auto [object, reading] = FindNearReading(scene);
		if (object == nullptr)
			return std::nullopt;
		reading.m_prompt.clear(); // the use key is for something else
		return reading;
	}

	void GameSession::Interact(const Resources::Scene& scene)
	{
		const Resources::SceneObject* used = FindObject(scene, m_focused != 0 ? m_focused : m_zone);
		if (used == nullptr)
			return;

		for (const BehaviourList::Entry& entry : used->m_behaviours)
			entry.m_behaviour->OnUse(*this, *used);
		DeliverSignals(scene);
	}

	// ---- For the behaviours ------------------------------------------------

	int GameSession::GetCollected(const std::string& kind) const
	{
		const auto it = m_counts.find(kind);
		return it != m_counts.end() ? it->second.m_collected : 0;
	}

	void GameSession::SendSignal(const std::vector<std::string>& targets)
	{
		m_signals.insert(m_signals.end(), targets.begin(), targets.end());
	}

	void GameSession::DeliverSignals(const Resources::Scene& scene)
	{
		// A receiver can send another signal: it is delivered in the next event,
		// so two objects that target each other cannot loop forever
		std::vector<std::string> signals;
		signals.swap(m_signals);
		if (signals.empty())
			return;

		ForEachObject(scene, [&](const Resources::SceneObject& object)
		{
			if (object.m_id.empty())
				return;

			const auto count = std::count(signals.begin(), signals.end(), object.m_id);
			for (std::ptrdiff_t i = 0; i < count; ++i)
			{
				for (const BehaviourList::Entry& entry : object.m_behaviours)
					entry.m_behaviour->OnSignal(*this, object);
			}
		});
	}

	const Resources::SceneObject* GameSession::FindObject(const Resources::Scene& scene, unsigned int handle) const
	{
		for (const Resources::SceneObject& object : m_level.m_spawned)
		{
			if (object.m_handle == handle)
				return &object;
		}
		return scene.FindByHandle(handle);
	}

	// ---- Expansions --------------------------------------------------------

	int GameSession::GetExpansions() const
	{
		return m_showroom != nullptr ? m_showroom->GetExpansions() : 0;
	}

	// Copies the objects of the repeated block, once for each expansion
	void GameSession::SpawnExpansions(const Resources::Scene& scene)
	{
		static constexpr unsigned int FIRST_HANDLE = 0x80000000u; // never used by a scene
		static constexpr unsigned int MAX_EXPANSIONS = 256;

		const int wanted = std::min(GetExpansions(), static_cast<int>(MAX_EXPANSIONS) - 1);
		if (m_spawnedExpansions >= wanted)
			return;

		const size_t firstNew = m_level.m_spawned.size();
		for (int expansion = m_spawnedExpansions + 1; expansion <= wanted; ++expansion)
		{
			for (const Resources::SceneObject& object : scene.m_objects)
			{
				const Repeat* repeat = object.m_behaviours.Get<Repeat>();
				if (repeat == nullptr || repeat->m_role != Repeat::Role::COPY || expansion % repeat->m_every != 0)
					continue;

				const int number = repeat->GetCount(expansion);
				Resources::SceneObject copy = object;
				copy.m_handle = FIRST_HANDLE + object.m_handle * MAX_EXPANSIONS + static_cast<unsigned int>(expansion);
				copy.m_transform.m_position += repeat->m_step * static_cast<float>(number);
				if (!copy.m_id.empty())
					copy.m_id += "+" + std::to_string(number); // always the same, so the saved images find it again
				m_level.m_spawned.push_back(copy);
			}
		}
		m_spawnedExpansions = wanted;

		for (size_t i = firstNew; i < m_level.m_spawned.size(); ++i)
		{
			const Resources::SceneObject& object = m_level.m_spawned[i];
			for (const BehaviourList::Entry& entry : object.m_behaviours)
				entry.m_behaviour->OnStart(*this, object);
		}
	}

	void GameSession::SetCheckpoint(const Resources::SceneObject& zone)
	{
		if (m_checkpoint == zone.m_handle)
			return;

		// On the floor of the zone, in its center
		const Physics::AABB bounds = zone.GetBounds();
		m_respawnPosition = glm::vec3((bounds.m_min.x + bounds.m_max.x) * 0.5f, bounds.m_min.y, (bounds.m_min.z + bounds.m_max.z) * 0.5f);
		m_checkpoint = zone.m_handle;
		ShowMessage("Checkpoint");
	}

	void GameSession::OfferUse(const Resources::SceneObject& zone, const std::string& prompt)
	{
		m_zone = zone.m_handle;
		m_zonePrompt = prompt;
	}

	void GameSession::ShowMessage(const std::string& message)
	{
		m_message = message;
		m_messageTime = MESSAGE_DURATION;
	}

	void GameSession::ShowBanner(const std::string& text)
	{
		m_banner = { text, 0.f, BANNER_DURATION };
	}

	void GameSession::GiveSpeed(float bonus, float duration)
	{
		m_speedBonus = bonus;
		m_speedTime = duration;
	}

	void GameSession::PlaySound(const Resources::SceneObject& object, SoundRequest request)
	{
		request.m_object = object.m_handle;
		request.m_position = object.m_transform.m_position;
		m_sounds.push_back(std::move(request));
	}

	void GameSession::StartHalo(LowRenderer::Halo::Shape shape, const glm::vec3& color, float duration)
	{
		m_halo = { shape, color, 0.f, duration };
	}

	// The halo also lights the room
	void GameSession::UpdateHaloLight()
	{
		m_level.m_lamps.clear();
		const float strength = m_halo.GetStrength();
		if (strength <= 0.f)
			return;

		LowRenderer::Lamp lamp;
		lamp.m_position = (m_player.m_min + m_player.m_max) * 0.5f;
		lamp.m_color = m_halo.m_color * strength * 0.5f;
		lamp.m_range = 7.f;
		lamp.m_angle = 360.f;
		m_level.m_lamps.push_back(lamp);
	}
}
