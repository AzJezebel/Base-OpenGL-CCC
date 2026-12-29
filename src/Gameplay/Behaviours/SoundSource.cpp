#include "Gameplay/Behaviours/SoundSource.h"

#include "Gameplay/GameSession.h"

namespace Gameplay
{
	static constexpr float REACH = 2.6f; // meters

	struct SoundSourceState
	{
		bool m_isLooping = false;
	};

	void SoundSource::Describe(FieldVisitor& fields)
	{
		static const std::vector<Choice> MOMENTS = // same order as When
		{
			{ "start", "The level starts" },
			{ "use", "The player uses it" },
			{ "signal", "A button or a trigger" }
		};
		static const std::vector<Choice> MODES = { { "once", "Once" }, { "loop", "In a loop" } };

		fields.Add(Field::Sound("file", "Sound", ""), m_file);
		int when = static_cast<int>(m_when);
		fields.AddChoice({ "when", "Starts when" }, MOMENTS, when);
		m_when = static_cast<When>(when);
		int mode = m_loop ? 1 : 0;
		fields.AddChoice({ "mode", "Plays", "A loop started by the player or a signal stops the next time." }, MODES, mode);
		m_loop = mode == 1;
		fields.Add(Field::Slider("volume", "Volume", "", 0.f, 2.f), m_volume);
		fields.Add(Field::Slider("pitch", "Pitch", "Lower and slower, or higher and faster.", 0.25f, 3.f), m_pitch);
		fields.Add(Field::Slider("distance", "Distance (m)", "Quieter with the distance, silent from here. 0: the same everywhere.", 0.f, 60.f), m_distance);
		fields.Add({ "prompt", "Prompt", "If the player uses it." }, m_prompt);
	}

	std::optional<Usage> SoundSource::GetUsage() const
	{
		return m_when == When::USE ? std::optional<Usage>(Usage{ m_prompt, REACH, true }) : std::nullopt;
	}

	void SoundSource::Play(GameSession& game, const Resources::SceneObject& object) const
	{
		bool& isLooping = game.GetState<SoundSourceState>(object).m_isLooping;
		if (isLooping)
		{
			game.StopSound(object);
			isLooping = false;
			return;
		}

		SoundRequest sound;
		sound.m_file = m_file;
		sound.m_volume = m_volume;
		sound.m_pitch = m_pitch;
		sound.m_loop = m_loop;
		sound.m_distance = m_distance;
		game.PlaySound(object, sound);
		isLooping = m_loop;
	}

	void SoundSource::OnStart(GameSession& game, const Resources::SceneObject& object) const
	{
		game.PrepareSound(m_file);
		if (m_when == When::START)
			Play(game, object);
	}

	void SoundSource::OnUse(GameSession& game, const Resources::SceneObject& object) const
	{
		if (m_when == When::USE)
			Play(game, object);
	}

	void SoundSource::OnSignal(GameSession& game, const Resources::SceneObject& object) const
	{
		if (m_when == When::SIGNAL)
			Play(game, object);
	}
}
