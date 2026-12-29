#pragma once

#include "Resources/Scene.h"

#include <memory>
#include <string>
#include <vector>

namespace Resources
{
	class ResourcesManager;

	// Owns the current scene, and the files of resources/scenes.
	// A scene is designated by its file name without ".json".
	class SceneManager
	{
	public:
		explicit SceneManager(ResourcesManager& resources);

		Scene& GetCurrent() { return *m_current; }
		// Puts the file in the recycle bin. If it is the current scene, another one is loaded.
		// "withPlayData": and what was made while playing it. The last scene cannot be deleted.
		bool Delete(const std::string& file, bool withPlayData);

		static bool Exists(const std::string& file);

		// Pictures, titles, added blocks... made while playing a level. They are in saves/, not in the scene.
		static bool HasPlayData(const std::string& file);
		bool ClearPlayData(const std::string& file); // to the recycle bin

		// As it was when it was loaded or saved, but with the current prefabs. The objects have the same handles.
		const Scene& GetSaved();

		const std::string& GetCurrentFile() const { return m_currentFile; }
		const std::vector<std::string>& GetFiles() const { return m_files; }
		void RefreshFiles();

		// The change happens at the next ApplyRequest, never in the middle of a frame
		void RequestLoad(const std::string& file) { m_requestedFile = file; }

		// Call between two frames. True if there is a new scene.
		// If the file has an error, the current scene stays and GetStatus() explains why.
		bool ApplyRequest();

		bool Save();
		bool SaveAs(const std::string& file);      // fails if the file already exists
		bool CreateNew(const std::string& file);   // ground and spawn point, then requests it
		bool HasUnsavedChanges() const;

		const std::string& GetStatus() const { return m_status; } // last result, for the panel
		bool IsStatusError() const { return m_statusIsError; }

	private:
		void RememberSaved();
		bool Write(const std::string& file, const std::string& text);
		bool IsNewFileName(const std::string& file);
		void SetStatus(const std::string& status, bool isError);

		ResourcesManager& m_resources;
		std::unique_ptr<Scene> m_current;
		Scene m_saved;
		std::string m_currentFile;
		std::string m_requestedFile;
		std::string m_savedText; // to know if something changed since, without the copies of the prefabs
		std::vector<std::string> m_files;
		std::string m_status;
		bool m_statusIsError = false;
	};
}
