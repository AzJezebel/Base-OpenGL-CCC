#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace Audio
{
	// One hit inside a sound that has several, such as footsteps. In seconds.
	struct Hit
	{
		double m_start = 0.0;
		double m_length = 0.0;
		double m_attack = 0.0; // from the start to the loudest moment
	};

	struct PlayOptions
	{
		float m_volume = 1.f;
		float m_pitch = 1.f;
		float m_pan = 0.f;      // -1: left, 1: right
		bool m_loop = false;
		bool m_skipSilence = false; // starts where the file becomes loud
		double m_start = 0.0;   // to play only a part, in seconds
		double m_length = 0.0;  // 0: until the end
	};

	using VoiceId = unsigned int; // a sound that is playing, 0: none

	// Loads and plays sounds. It knows nothing about the game, see GameAudio.
	// Without sound card everything still works, in silence.
	class AudioManager
	{
	public:
		AudioManager();
		~AudioManager();
		AudioManager(const AudioManager&) = delete;
		AudioManager& operator=(const AudioManager&) = delete;

		// "withDevice" is false to get the samples with Mix instead of hearing them
		bool Init(bool withDevice = true);
		void Shutdown();
		void Update(); // once per frame: frees the sounds that are finished

		// "file" is relative to resources/, for example "sounds/step.mp3": wav, mp3, flac or ogg
		void Preload(const std::string& file); // reading a long file takes a moment
		VoiceId Play(const std::string& file, const PlayOptions& options = {});
		void SetVoice(VoiceId voice, float volume, float pan);
		void Stop(VoiceId voice, float fade = 0.1f); // seconds
		void StopAll();
		bool IsPlaying(VoiceId voice) const;
		size_t GetVoiceCount() const;
		void SetPaused(bool paused);

		const std::vector<Hit>& GetHits(const std::string& file); // found from the silences between them

		// ---- Volume of everything, a preference of the person ----
		void Load(const std::filesystem::path& path, const std::filesystem::path& defaults = {}); // "defaults": for the first launch
		bool Save() const;
		float GetVolume() const { return m_volume; } // 0 to 1
		void SetVolume(float volume);

		std::vector<float> Mix(size_t frames); // left, right, left, right...
		static constexpr int SAMPLE_RATE = 48000;

	private:
		struct Clip;
		struct Voice;
		struct Engine;

		std::shared_ptr<Clip> GetClip(const std::string& file); // nullptr if it cannot be read
		Voice* FindVoice(VoiceId id) const;

		std::unique_ptr<Engine> m_engine; // nullptr: silence
		std::filesystem::path m_path;     // of the preferences
		float m_volume = 0.8f;
		VoiceId m_lastId = 0;
	};

	// The files of resources/sounds, as "sounds/name.mp3"
	std::vector<std::string> FindSounds();
}
