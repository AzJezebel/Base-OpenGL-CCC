#include "Gameplay/GameAudio.h"

#include "Gameplay/GameSimulation.h"
#include "LowRenderer/Camera.h"
#include "Resources/Scene.h"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

namespace Gameplay
{
	static constexpr float FADE = 0.8f; // seconds, for a sound that is stopped

	void GameAudio::Stop()
	{
		if (m_audio.GetVoiceCount() > 0)
			m_audio.StopAll();
		m_sounds.clear();
	}

	void GameAudio::Update(GameSimulation& game, const Resources::Scene& scene, const LowRenderer::Camera& camera, float dt)
	{
		if (game.m_session.TakeRestarted())
		{
			Stop();
			m_audio.Preload(scene.m_settings.m_footsteps.m_file);
		}
		for (const std::string& file : game.m_session.TakeSoundFiles())
			m_audio.Preload(file);

		UpdateObjects(game, camera, dt);
		UpdateSteps(game, scene);
	}

	// ---- Objects -----------------------------------------------------------

	// Quieter with the distance, and from the side where the object is
	static std::pair<float, float> GetVolumeAndPan(const LowRenderer::Camera& camera, const glm::vec3& position, float volume, float distance)
	{
		if (distance <= 0.f)
			return { volume, 0.f };

		const glm::vec3 way = position - camera.GetPosition();
		const float length = glm::length(way);
		const float closeness = std::clamp(1.f - length / distance, 0.f, 1.f);
		const float side = glm::dot(way, camera.GetRight()) / std::max(length, 1.f); // less than 1 m away: from everywhere
		return { volume * closeness * closeness, side * 0.6f };
	}

	void GameAudio::UpdateObjects(GameSimulation& game, const LowRenderer::Camera& camera, float dt)
	{
		for (const SoundRequest& request : game.m_session.TakeSounds())
		{
			const auto old = std::find_if(m_sounds.begin(), m_sounds.end(), [&](const ObjectSound& sound) { return sound.m_object == request.m_object; });
			if (old != m_sounds.end())
			{
				m_audio.Stop(old->m_voice, request.m_file.empty() ? FADE : 0.1f);
				m_sounds.erase(old);
			}
			if (request.m_file.empty())
				continue;

			Audio::PlayOptions options;
			std::tie(options.m_volume, options.m_pan) = GetVolumeAndPan(camera, request.m_position, request.m_volume, request.m_distance);
			options.m_pitch = request.m_pitch;
			options.m_loop = request.m_loop;
			options.m_skipSilence = request.m_skipSilence;
			if (const Audio::VoiceId voice = m_audio.Play(request.m_file, options))
				m_sounds.push_back({ request.m_object, voice, request.m_volume, request.m_distance, request.m_duration, request.m_position });
		}

		for (ObjectSound& sound : m_sounds)
		{
			if (sound.m_distance > 0.f)
			{
				const auto [volume, pan] = GetVolumeAndPan(camera, sound.m_position, sound.m_volume, sound.m_distance);
				m_audio.SetVoice(sound.m_voice, volume, pan);
			}
			if (sound.m_timeLeft > 0.f)
			{
				sound.m_timeLeft -= dt;
				if (sound.m_timeLeft <= 0.f)
				{
					m_audio.Stop(sound.m_voice, FADE);
					sound.m_voice = 0;
				}
			}
		}
		m_sounds.erase(std::remove_if(m_sounds.begin(), m_sounds.end(),
			[this](const ObjectSound& sound) { return !m_audio.IsPlaying(sound.m_voice); }), m_sounds.end());
	}

	// ---- Steps -------------------------------------------------------------

	void GameAudio::UpdateSteps(GameSimulation& game, const Resources::Scene& scene)
	{
		const std::vector<LowRenderer::Step> steps = game.m_cameraEffects.TakeSteps();
		const FootstepSettings& settings = scene.m_settings.m_footsteps;
		const std::vector<Audio::Hit>& hits = m_audio.GetHits(settings.m_file);
		if (hits.empty())
			return;

		for (const LowRenderer::Step& step : steps)
		{
			// Never twice the same in a row
			std::uniform_int_distribution<size_t> others(1, std::max<size_t>(hits.size() - 1, 1));
			m_lastStep = (m_lastStep + (hits.size() > 1 ? others(m_random) : 0)) % hits.size();
			const Audio::Hit& hit = hits[m_lastStep];

			// 1: the normal run of the level
			const float speed = step.m_speed / std::max(scene.m_settings.m_movement.m_maxSpeed, 0.1f);
			std::uniform_real_distribution<float> variation(-settings.m_pitchVariation, settings.m_pitchVariation);

			Audio::PlayOptions options;
			options.m_start = hit.m_start;
			options.m_length = hit.m_length;
			options.m_volume = settings.m_volume;
			options.m_pitch = 1.f + variation(m_random);
			if (settings.m_followSpeed)
			{
				options.m_volume *= speed < 1.f ? std::pow(std::max(speed, 0.1f), 0.8f) : std::min(1.f + 0.15f * (speed - 1.f), 1.35f);
				options.m_pitch *= 1.f + 0.04f * std::clamp(speed - 1.f, -1.f, 3.f);
			}
			if (step.m_landing > 0.f)
				options.m_volume = settings.m_volume * std::clamp(step.m_landing / 6.f, 0.5f, 1.5f);
			m_audio.Play(settings.m_file, options);
		}

		// The next one is announced early enough for its loudest moment to be at the lowest point of the head
		double attack = 0.0;
		for (const Audio::Hit& hit : hits)
			attack += hit.m_attack;
		game.m_cameraEffects.m_stepLead = static_cast<float>(attack / static_cast<double>(hits.size()));
	}
}
