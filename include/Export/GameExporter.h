#pragma once

#include "Resources/Pixels.h"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <future>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Resources { class Scene; }

namespace Export
{
	struct Options
	{
		bool m_windows = true; // the system of this computer
		bool m_mac = false;
		float m_volume = 0.8f; // 0 to 1, until the player changes it
	};

	// The program for a Mac, compiled by GitHub: mac/Game in the project. See README.md.
	std::filesystem::path GetMacProgram();
	bool IsMacProgramOld(); // the code changed since. Reads the date of all the source files.

	// Makes a game that runs without the project: one .exe, with everything inside.
	//
	// It is the Release version of the same program, followed by one scene and the files it uses.
	// When it finds them at its end, it starts directly in that scene, without the editor (see Core::Pack).
	// The files that the player adds are next to the .exe.
	// For a Mac it makes a .zip with the app, see Export::MacApp.
	class GameExporter
	{
	public:
		// Takes a copy of the scene as it is now, saved or not, then works in the background.
		// "title" is the name of the folder, of the .exe and of the window.
		// "withMuseum": the paintings, textures, books and blocks added in the level are the start of the game.
		// "icon": of the .exe and of the window, see Resources::LoadIcon. Empty: the default one of Windows.
		void Start(const Resources::Scene& scene, const std::string& sceneFile, const std::string& title, bool withMuseum,
			const Resources::Pixels& icon = {}, const Options& options = {});

		void Update(); // once per frame
		bool IsBusy() const { return m_result.valid(); }

		const std::string& GetStatus() const { return m_status; }
		bool IsStatusError() const { return m_statusIsError; }
		float GetProgress() const { return m_progress; } // 0 to 1 while it is busy, negative if it is not known yet
		const std::filesystem::path& GetLastFolder() const { return m_lastFolder; } // empty before the first success

	private:
		struct Job
		{
			std::string m_title;
			std::string m_sceneFile;
			std::filesystem::path m_folder;
			std::map<std::string, std::filesystem::path> m_files; // path inside the .exe -> file to add
			Resources::Pixels m_icon;
			Options m_options;
			std::map<std::string, std::string> m_texts;           // path inside the .exe -> content
		};

		// Written by the other thread, read by Update
		struct Shared
		{
			std::atomic<int> m_filesToCompile{ 0 };
			std::atomic<bool> m_isBuilt{ false };
			std::atomic<int> m_copied{ 0 };
		};

		static void AddMuseum(Job& job);
		static std::string Execute(const Job& job, Shared& shared); // in another thread. Returns the error, empty if it worked.
		static std::filesystem::path GetProgram(const Job& job); // the exported one
		static std::filesystem::path BuildRelease(Shared& shared);
		static void Fill(const Job& job, const std::filesystem::path& executable, const std::map<std::string, std::string>& contents);
		static void FillMac(const Job& job, const std::map<std::string, std::string>& contents);
		static std::map<std::string, std::string> ReadContents(const Job& job, Shared& shared);
		void UpdateProgress(double seconds);
		void SetStatus(const std::string& status, bool isError);

		std::shared_ptr<Shared> m_shared;
		size_t m_filesToCopy = 0;
		float m_progress = -1.f;
		double m_nextRead = 0.0; // seconds after the start, when the log is read again
		std::chrono::steady_clock::time_point m_startTime;
		std::filesystem::path m_pendingFolder;
		std::filesystem::path m_lastFolder;
		std::string m_status;
		bool m_statusIsError = false;
		std::future<std::string> m_result; // last: it waits for the thread, which uses the others
	};
}
