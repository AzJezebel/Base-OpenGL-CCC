#include "Gameplay/Behaviours/Blessing.h"

#include "Gameplay/GameSession.h"

#include <algorithm>

namespace Gameplay
{
	struct BlessingState
	{
		float m_wait = 0.f; // seconds before the next one
	};

	void Blessing::Describe(FieldVisitor& fields)
	{
		fields.Add({ "prompt", "Prompt" }, m_prompt);
		fields.Add({ "text", "Big text", "In the middle of the screen when the player receives it." }, m_text);
		fields.Add({ "cooldown", "Cooldown", "Seconds before the player can receive it again.", 0.f, 3600.f }, m_cooldown);
		static const std::vector<Choice> EFFECTS = // same order as Halo::Shape
		{
			{ "pillar", "Light pillar" },
			{ "concave", "Concave pillar" },
			{ "cup", "Opening flower" },
			{ "spiral", "Spiral tube" },
			{ "rings", "Golden rings (first version)" }
		};
		int effect = static_cast<int>(m_effect);
		fields.AddChoice({ "effect", "Halo effect", "Light around the player." }, EFFECTS, effect);
		m_effect = static_cast<LowRenderer::Halo::Shape>(effect);
		fields.Add({ "duration", "Halo duration", "Seconds until the halo has completely faded.", 0.f, 60.f }, m_duration);
		fields.Add({ "range", "Range", "The player must be closer than this and turned towards the object, in meters.", 0.5f, 30.f }, m_range);
		fields.Add({ "color", "Halo color", "Red, green, blue, from 0 to 1." }, m_color);
		fields.Add({ "speedBonus", "Speed bonus (m/s)", "Added to the speed of the player, in meters per second, as \"Run speed\". 0: none.", 0.f, 100.f }, m_speedBonus);
		fields.Add({ "speedDuration", "Speed duration (s)", "How long the player is faster.", 0.f, 3600.f }, m_speedDuration);

		static const std::vector<Choice> SOUND_MODES = // same order as SoundMode
		{
			{ "once", "Once" },
			{ "loopHalo", "In a loop, during the halo" },
			{ "loopSpeed", "In a loop, while faster" }
		};
		fields.Add(Field::Sound("sound", "Sound", "When the player receives it."), m_sound);
		fields.Add(Field::Slider("soundVolume", "Sound volume", "", 0.f, 2.f), m_soundVolume);
		int mode = static_cast<int>(m_soundMode);
		fields.AddChoice({ "soundMode", "Sound plays" }, SOUND_MODES, mode);
		m_soundMode = static_cast<SoundMode>(mode);
	}

	std::optional<Usage> Blessing::GetUsage() const
	{
		return Usage{ m_prompt, m_range, true };
	}

	void Blessing::OnStart(GameSession& game, const Resources::SceneObject& /*object*/) const
	{
		game.PrepareSound(m_sound);
	}

	void Blessing::OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const
	{
		float& wait = game.GetState<BlessingState>(object).m_wait;
		wait = std::max(wait - dt, 0.f);
		std::optional<float>& progress = game.GetObjectState(object).m_waitProgress;
		progress.reset();
		if (wait > 0.f)
			progress = 1.f - wait / std::max(m_cooldown, wait);
	}

	void Blessing::OnUse(GameSession& game, const Resources::SceneObject& object) const
	{
		float& wait = game.GetState<BlessingState>(object).m_wait;
		if (wait > 0.f)
			return;

		wait = m_cooldown;
		game.ShowBanner(m_text);
		game.StartHalo(m_effect, m_color, m_duration);
		game.GiveSpeed(m_speedBonus, m_speedDuration);

		SoundRequest sound;
		sound.m_file = m_sound;
		sound.m_volume = m_soundVolume;
		sound.m_skipSilence = true;
		sound.m_loop = m_soundMode != SoundMode::ONCE;
		if (sound.m_loop)
			sound.m_duration = std::max(m_soundMode == SoundMode::LOOP_HALO ? m_duration : m_speedDuration, 0.1f);
		game.PlaySound(object, sound);
	}
}
