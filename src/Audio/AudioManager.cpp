#include "Audio/AudioManager.h"

#include "Core/Files.h"
#include "Core/JsonFields.h"
#include "Core/JsonFile.h"
#include "Core/Paths.h"

#include <miniaudio.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <exception>
#include <iostream>
#include <map>
#include <optional>

namespace Audio
{
	namespace fs = std::filesystem;

	static constexpr int CHANNELS = 2;

	struct AudioManager::Clip
	{
		std::vector<float> m_samples; // left, right, left, right...
		std::vector<Hit> m_hits;
		size_t m_firstSound = 0; // frames of silence at the beginning

		size_t GetFrames() const { return m_samples.size() / CHANNELS; }
	};

	// The addresses are given to miniaudio: a voice never moves in memory
	struct AudioManager::Voice
	{
		VoiceId m_id = 0;
		std::shared_ptr<Clip> m_clip;
		ma_audio_buffer_ref m_buffer{};
		ma_sound m_sound{};

		~Voice()
		{
			ma_sound_uninit(&m_sound);
			ma_audio_buffer_ref_uninit(&m_buffer);
		}
	};

	struct AudioManager::Engine
	{
		ma_engine m_engine{};
		ma_sound_group m_group{}; // every voice, to pause them together
		std::map<std::string, std::shared_ptr<Clip>> m_clips; // nullptr: cannot be read
		std::vector<std::unique_ptr<Voice>> m_voices;
		bool m_ready = false;

		~Engine()
		{
			if (!m_ready)
				return;
			m_voices.clear();
			ma_sound_group_uninit(&m_group);
			ma_engine_uninit(&m_engine);
		}
	};

	AudioManager::AudioManager() = default;
	AudioManager::~AudioManager() = default;

	bool AudioManager::Init(bool withDevice)
	{
		ma_engine_config config = ma_engine_config_init();
		config.channels = CHANNELS;
		config.sampleRate = SAMPLE_RATE;
		config.noDevice = withDevice ? MA_FALSE : MA_TRUE;

		auto created = std::make_unique<Engine>();
		if (const ma_result result = ma_engine_init(&config, &created->m_engine); result != MA_SUCCESS)
		{
			std::cerr << "[Audio] No sound: " << ma_result_description(result) << std::endl;
			return false;
		}
		created->m_ready = true;
		ma_sound_group_init(&created->m_engine, 0, nullptr, &created->m_group);
		m_engine = std::move(created);
		SetVolume(m_volume);
		return true;
	}

	void AudioManager::Shutdown()
	{
		m_engine.reset();
	}

	// ---- Files -------------------------------------------------------------

	static constexpr size_t WINDOW = AudioManager::SAMPLE_RATE / 200; // 5 ms

	// How loud each window is
	static std::vector<float> GetLevels(const std::vector<float>& samples)
	{
		std::vector<float> levels;
		for (size_t start = 0; start < samples.size(); start += WINDOW * CHANNELS)
		{
			const size_t end = std::min(start + WINDOW * CHANNELS, samples.size());
			float sum = 0.f;
			for (size_t i = start; i < end; ++i)
				sum += samples[i] * samples[i];
			levels.push_back(std::sqrt(sum / static_cast<float>(end - start)));
		}
		return levels;
	}

	// The silence before the sound, with the part that is too quiet to be noticed. In frames.
	static size_t FindFirstSound(const std::vector<float>& levels)
	{
		static constexpr float HEARD = 0.15f; // of the loudest moment
		if (levels.empty())
			return 0;
		const float threshold = *std::max_element(levels.begin(), levels.end()) * HEARD;
		const auto first = std::find_if(levels.begin(), levels.end(), [threshold](float level) { return level >= threshold; });
		return static_cast<size_t>(first - levels.begin()) * WINDOW;
	}

	// A hit starts when the sound becomes loud after a calmer moment. The second contact of a step (heel, then toes)
	// comes too soon to be another one.
	static std::vector<Hit> FindHits(const std::vector<float>& samples, const std::vector<float>& levels)
	{
		static constexpr float LOUD = 0.25f;         // of the loudest moment
		static constexpr double SHORTEST = 0.25;     // seconds between two hits
		static constexpr double MARGIN = 0.005;      // kept before each one
		const double windowTime = static_cast<double>(WINDOW) / AudioManager::SAMPLE_RATE;

		if (levels.empty())
			return {};
		const float threshold = *std::max_element(levels.begin(), levels.end()) * LOUD;

		std::vector<Hit> hits;
		for (size_t i = 0; i < levels.size() && threshold > 0.f; ++i)
		{
			const double time = static_cast<double>(i) * windowTime;
			const bool begins = levels[i] >= threshold && (i == 0 || levels[i - 1] < threshold);
			if (begins && (hits.empty() || time - hits.back().m_start >= SHORTEST))
				hits.push_back({ std::max(time - MARGIN, 0.0), 0.0, 0.0 });
		}

		const double total = static_cast<double>(samples.size() / CHANNELS) / AudioManager::SAMPLE_RATE;
		for (size_t i = 0; i < hits.size(); ++i)
		{
			hits[i].m_length = (i + 1 < hits.size() ? hits[i + 1].m_start : total) - hits[i].m_start;

			const size_t first = static_cast<size_t>(hits[i].m_start / windowTime);
			const size_t last = std::min(first + static_cast<size_t>(0.1 / windowTime), levels.size());
			const auto loudest = std::max_element(levels.begin() + static_cast<std::ptrdiff_t>(first), levels.begin() + static_cast<std::ptrdiff_t>(last));
			hits[i].m_attack = (static_cast<double>(loudest - levels.begin()) + 0.5) * windowTime - hits[i].m_start;
		}
		return hits;
	}

	std::shared_ptr<AudioManager::Clip> AudioManager::GetClip(const std::string& file)
	{
		if (m_engine == nullptr || file.empty())
			return nullptr;
		const auto it = m_engine->m_clips.find(file);
		if (it != m_engine->m_clips.end())
			return it->second;
		std::shared_ptr<Clip>& result = m_engine->m_clips[file];

		const std::optional<std::string> data = Core::ReadFile(Core::GetResourcesDir() / fs::u8path(file));
		if (!data)
		{
			std::cerr << "[Audio] resources/" << file << " is missing" << std::endl;
			return nullptr;
		}

		ma_decoder_config config = ma_decoder_config_init(ma_format_f32, CHANNELS, SAMPLE_RATE);
		ma_uint64 frames = 0;
		void* samples = nullptr;
		if (ma_decode_memory(data->data(), data->size(), &config, &frames, &samples) != MA_SUCCESS)
		{
			std::cerr << "[Audio] resources/" << file << " cannot be read. Use wav, mp3, flac or ogg." << std::endl;
			return nullptr;
		}

		auto clip = std::make_shared<Clip>();
		const float* first = static_cast<const float*>(samples);
		clip->m_samples.assign(first, first + frames * CHANNELS);
		ma_free(samples, nullptr);

		// Some files go above the maximum: they would crackle
		float peak = 0.f;
		for (const float sample : clip->m_samples)
			peak = std::max(peak, std::abs(sample));
		if (peak > 1.f)
		{
			for (float& sample : clip->m_samples)
				sample /= peak;
		}

		const std::vector<float> levels = GetLevels(clip->m_samples);
		clip->m_hits = FindHits(clip->m_samples, levels);
		clip->m_firstSound = FindFirstSound(levels);
		result = clip;
		return result;
	}

	void AudioManager::Preload(const std::string& file)
	{
		GetClip(file);
	}

	const std::vector<Hit>& AudioManager::GetHits(const std::string& file)
	{
		static const std::vector<Hit> NONE;
		const std::shared_ptr<Clip> clip = GetClip(file);
		return clip != nullptr ? clip->m_hits : NONE; // the clip stays in m_clips
	}

	std::vector<std::string> FindSounds()
	{
		std::vector<std::string> files;
		std::error_code code;
		for (const auto& entry : fs::directory_iterator(Core::GetResourcesDir() / "sounds", code))
		{
			std::string extension = entry.path().extension().u8string();
			std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if (extension == ".wav" || extension == ".mp3" || extension == ".flac" || extension == ".ogg")
				files.push_back("sounds/" + entry.path().filename().u8string());
		}
		std::sort(files.begin(), files.end());
		return files;
	}

	// ---- Playing -----------------------------------------------------------

	VoiceId AudioManager::Play(const std::string& file, const PlayOptions& options)
	{
		const std::shared_ptr<Clip> clip = GetClip(file);
		if (clip == nullptr)
			return 0;

		size_t start = std::min(static_cast<size_t>(std::max(options.m_start, 0.0) * SAMPLE_RATE), clip->GetFrames());
		if (options.m_skipSilence)
			start = std::max(start, std::min(clip->m_firstSound, clip->GetFrames()));
		size_t count = clip->GetFrames() - start;
		if (options.m_length > 0.0)
			count = std::min(count, static_cast<size_t>(options.m_length * SAMPLE_RATE));
		if (count == 0)
			return 0;

		auto voice = std::make_unique<Voice>();
		voice->m_clip = clip;
		ma_audio_buffer_ref_init(ma_format_f32, CHANNELS, clip->m_samples.data() + start * CHANNELS, count, &voice->m_buffer);
		voice->m_buffer.sampleRate = SAMPLE_RATE;
		if (ma_sound_init_from_data_source(&m_engine->m_engine, &voice->m_buffer, MA_SOUND_FLAG_NO_SPATIALIZATION, &m_engine->m_group, &voice->m_sound) != MA_SUCCESS)
			return 0;

		ma_sound_set_volume(&voice->m_sound, options.m_volume);
		ma_sound_set_pitch(&voice->m_sound, std::clamp(options.m_pitch, 0.1f, 10.f));
		ma_sound_set_pan(&voice->m_sound, options.m_pan);
		ma_sound_set_looping(&voice->m_sound, options.m_loop ? MA_TRUE : MA_FALSE);
		if (options.m_skipSilence)
			ma_sound_set_fade_in_milliseconds(&voice->m_sound, 0.f, 1.f, 5); // no click where the file is cut
		ma_sound_start(&voice->m_sound);

		voice->m_id = ++m_lastId;
		m_engine->m_voices.push_back(std::move(voice));
		return m_lastId;
	}

	AudioManager::Voice* AudioManager::FindVoice(VoiceId id) const
	{
		if (m_engine == nullptr || id == 0)
			return nullptr;
		for (const std::unique_ptr<Voice>& voice : m_engine->m_voices)
		{
			if (voice->m_id == id)
				return voice.get();
		}
		return nullptr;
	}

	void AudioManager::SetVoice(VoiceId id, float volume, float pan)
	{
		if (Voice* voice = FindVoice(id))
		{
			ma_sound_set_volume(&voice->m_sound, volume);
			ma_sound_set_pan(&voice->m_sound, pan);
		}
	}

	void AudioManager::Stop(VoiceId id, float fade)
	{
		if (Voice* voice = FindVoice(id)) // freed by Update once it is silent
			ma_sound_stop_with_fade_in_milliseconds(&voice->m_sound, static_cast<ma_uint64>(std::max(fade, 0.f) * 1000.f));
	}

	void AudioManager::StopAll()
	{
		if (m_engine != nullptr)
			m_engine->m_voices.clear();
	}

	bool AudioManager::IsPlaying(VoiceId id) const
	{
		const Voice* voice = FindVoice(id);
		return voice != nullptr && ma_sound_is_playing(&voice->m_sound) && !ma_sound_at_end(&voice->m_sound);
	}

	size_t AudioManager::GetVoiceCount() const
	{
		return m_engine != nullptr ? m_engine->m_voices.size() : 0;
	}

	void AudioManager::Update()
	{
		if (m_engine == nullptr)
			return;
		auto& voices = m_engine->m_voices;
		voices.erase(std::remove_if(voices.begin(), voices.end(), [](const std::unique_ptr<Voice>& voice)
		{
			return !ma_sound_is_playing(&voice->m_sound) || ma_sound_at_end(&voice->m_sound);
		}), voices.end());
	}

	void AudioManager::SetPaused(bool paused)
	{
		if (m_engine == nullptr || (ma_sound_group_is_playing(&m_engine->m_group) == MA_FALSE) == paused)
			return;
		if (paused)
			ma_sound_group_stop(&m_engine->m_group);
		else
			ma_sound_group_start(&m_engine->m_group);
	}

	std::vector<float> AudioManager::Mix(size_t frames)
	{
		std::vector<float> samples(frames * CHANNELS, 0.f);
		if (m_engine != nullptr)
			ma_engine_read_pcm_frames(&m_engine->m_engine, samples.data(), frames, nullptr);
		return samples;
	}

	// ---- Volume ------------------------------------------------------------

	void AudioManager::SetVolume(float volume)
	{
		m_volume = std::clamp(volume, 0.f, 1.f);
		if (m_engine != nullptr)
			ma_engine_set_volume(&m_engine->m_engine, m_volume * m_volume); // the ear needs much more power to hear "twice as loud"
	}

	void AudioManager::Load(const fs::path& path, const fs::path& defaults)
	{
		m_path = path;
		std::optional<std::string> text = Core::ReadTextFile(path);
		if (!text)
			text = Core::ReadTextFile(defaults);
		if (!text)
			return;
		try
		{
			float volume = m_volume;
			Core::Read(Core::JsonFromText(*text), "volume", volume);
			SetVolume(volume);
		}
		catch (const std::exception& error)
		{
			std::cerr << "[Audio] " << path.filename().u8string() << ": " << error.what() << std::endl;
		}
	}

	bool AudioManager::Save() const
	{
		Core::Json json;
		json["version"] = 1;
		json["volume"] = Core::Round(m_volume);
		std::string error;
		if (Core::WriteTextFile(m_path, Core::JsonToText(json), error))
			return true;
		std::cerr << "[Audio] Couldn't save the volume: " << error << std::endl;
		return false;
	}
}
