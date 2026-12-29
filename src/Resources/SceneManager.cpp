#include "Resources/SceneManager.h"

#include "Core/JsonFile.h"
#include "Core/Paths.h"
#include "Core/Platform.h"
#include "Resources/ResourcesManager.h"
#include "Resources/SceneSerializer.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>

namespace Resources
{
	static std::filesystem::path GetScenesDir()
	{
		return Core::GetResourcesDir() / "scenes";
	}

	static std::filesystem::path GetScenePath(const std::string& file)
	{
		return GetScenesDir() / std::filesystem::u8path(file + ".json");
	}

	SceneManager::SceneManager(ResourcesManager& resources)
		: m_resources(resources), m_current(std::make_unique<Scene>())
	{
		RememberSaved();
		RefreshFiles();
	}

	void SceneManager::RememberSaved()
	{
		m_savedText = SceneSerializer::ToText(*m_current, false);
		m_saved = *m_current;
	}

	const Scene& SceneManager::GetSaved()
	{
		// A change of a prefab is saved at once: it is not a change of the level
		m_resources.GetPrefabs().UpdateObjects(m_saved, m_resources);
		return m_saved;
	}

	void SceneManager::RefreshFiles()
	{
		m_files.clear();

		std::error_code error;
		for (const auto& entry : std::filesystem::directory_iterator(GetScenesDir(), error))
		{
			if (entry.path().extension() == ".json")
				m_files.push_back(entry.path().stem().u8string());
		}

		std::sort(m_files.begin(), m_files.end());
	}

	void SceneManager::SetStatus(const std::string& status, bool isError)
	{
		m_status = status;
		m_statusIsError = isError;
		(isError ? std::cerr : std::cout) << "[Scene] " << status << std::endl;
	}

	bool SceneManager::ApplyRequest()
	{
		if (m_requestedFile.empty())
			return false;

		const std::string file = m_requestedFile;
		m_requestedFile.clear();

		const std::optional<std::string> text = Core::ReadTextFile(GetScenePath(file));
		if (!text)
		{
			SetStatus("Couldn't open " + file + ".json", true);
			return false;
		}

		try
		{
			m_resources.GetPrefabs().Refresh(m_resources);

			// The old scene is replaced only once the new one is completely loaded
			m_current = SceneSerializer::FromText(*text, m_resources);
		}
		catch (const std::exception& error)
		{
			SetStatus(file + ".json: " + error.what(), true);
			return false;
		}

		m_currentFile = file;
		RememberSaved();
		m_resources.UnloadUnused();
		SetStatus("Loaded " + file + ".json", false);
		return true;
	}

	bool SceneManager::Write(const std::string& file, const std::string& text)
	{
		std::string error;
		if (Core::WriteTextFile(GetScenePath(file), text, error))
			return true;

		SetStatus("Couldn't save " + file + ".json: " + error, true);
		return false;
	}

	bool SceneManager::Save()
	{
		if (m_currentFile.empty())
		{
			SetStatus("This scene has no file yet: use Save as", true);
			return false;
		}

		const std::string text = SceneSerializer::ToText(*m_current);
		if (!Write(m_currentFile, text))
			return false;

		RememberSaved();
		SetStatus("Saved " + m_currentFile + ".json", false);
		return true;
	}

	bool SceneManager::IsNewFileName(const std::string& file)
	{
		if (!Core::IsValidFileName(file))
		{
			SetStatus(std::string("Choose a name ") + Core::FILE_NAME_RULE, true);
			return false;
		}

		std::error_code error;
		if (std::filesystem::exists(GetScenePath(file), error))
		{
			SetStatus(file + ".json already exists", true);
			return false;
		}

		return true;
	}

	bool SceneManager::SaveAs(const std::string& file)
	{
		if (!IsNewFileName(file))
			return false;

		const std::string previousFile = m_currentFile;
		m_currentFile = file;
		if (!Save())
		{
			m_currentFile = previousFile;
			return false;
		}

		RefreshFiles();
		return true;
	}

	bool SceneManager::CreateNew(const std::string& file)
	{
		if (!IsNewFileName(file))
			return false;

		Scene scene;
		scene.m_name = file;
		SceneObject& ground = scene.Add(m_resources, "Ground", "cube");
		ground.m_transform.m_position = { 0.f, -0.5f, 0.f };
		ground.m_transform.m_scale = { 20.f, 1.f, 20.f };
		ground.m_color = { 0.45f, 0.47f, 0.5f };
		ground.m_grid = true;

		if (!Write(file, SceneSerializer::ToText(scene)))
			return false;

		RefreshFiles();
		RequestLoad(file);
		return true;
	}

	bool SceneManager::Delete(const std::string& file, bool withPlayData)
	{
		RefreshFiles();
		const auto other = std::find_if(m_files.begin(), m_files.end(), [&file](const std::string& name) { return name != file; });
		if (other == m_files.end())
		{
			SetStatus("The last level cannot be deleted", true);
			return false;
		}

		const std::string next = *other;
		if (!Core::Platform::MoveToTrash(GetScenePath(file)))
		{
			SetStatus("Couldn't delete " + file + ".json", true);
			return false;
		}

		RefreshFiles();
		if (file == m_currentFile)
			RequestLoad(next);
		if (!withPlayData || !HasPlayData(file) || ClearPlayData(file))
			SetStatus("Deleted " + file + ".json", false);
		return true;
	}

	bool SceneManager::Exists(const std::string& file)
	{
		std::error_code error;
		return Core::IsValidFileName(file) && std::filesystem::exists(GetScenePath(file), error);
	}

	bool SceneManager::HasPlayData(const std::string& file)
	{
		std::error_code error;
		return Core::IsValidFileName(file) && std::filesystem::exists(Core::GetSaveDir(file), error);
	}

	bool SceneManager::ClearPlayData(const std::string& file)
	{
		if (HasPlayData(file) && Core::Platform::MoveToTrash(Core::GetSaveDir(file)))
		{
			SetStatus("Cleared what was made while playing " + file, false);
			return true;
		}
		SetStatus("Couldn't delete the folder saves/" + file, true);
		return false;
	}

	bool SceneManager::HasUnsavedChanges() const
	{
		return SceneSerializer::ToText(*m_current, false) != m_savedText;
	}
}
