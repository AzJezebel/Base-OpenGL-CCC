#include "Gameplay/RoomStyle.h"

#include "Core/Files.h"
#include "Core/JsonFields.h"
#include "Core/Paths.h"
#include "Gameplay/BookSpines.h"
#include "Gameplay/Behaviours/Bookshelf.h"
#include "Gameplay/Behaviours/CustomImage.h"
#include "Gameplay/Behaviours/Nameplate.h"
#include "Gameplay/PlateText.h"
#include "Resources/Scene.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <set>

namespace Gameplay
{
	// The styles.json of each folder where the player can choose a texture, relative to resources/
	static std::set<std::string> FindStyleFiles(const Resources::Scene& scene)
	{
		std::set<std::string> files;
		for (const Resources::SceneObject& object : scene.m_objects)
		{
			const CustomImage* image = object.m_behaviours.Get<CustomImage>();
			if (image == nullptr || image->m_choices.empty())
				continue;

			const std::string file = image->m_choices.substr(0, image->m_choices.rfind('/') + 1) + "styles.json";
			if (Core::FileExists(Core::GetResourcesDir() / std::filesystem::u8path(file)))
				files.insert(file);
		}
		return files;
	}

	std::vector<RoomStyle> LoadRoomStyles(const Resources::Scene& scene)
	{
		std::vector<RoomStyle> styles;
		for (const std::string& file : FindStyleFiles(scene))
		{
			try
			{
				const std::optional<std::string> text = Core::ReadTextFile(Core::GetResourcesDir() / std::filesystem::u8path(file));
				if (!text)
					continue;

				const Core::Json json = Core::JsonFromText(*text);
				for (const Core::Json& styleJson : json.at("styles"))
				{
					RoomStyle style;
					Core::Read(styleJson, "name", style.m_name);
					Core::Read(styleJson, "images", style.m_images);
					styles.push_back(style);
				}
			}
			catch (const std::exception& error)
			{
				std::cerr << "[Style] " << file << ": " << error.what() << std::endl;
			}
		}
		return styles;
	}

	std::vector<std::string> FindChoiceFiles(const Resources::Scene& scene)
	{
		std::set<std::string> files = FindStyleFiles(scene);
		std::set<std::string> done;
		for (const Resources::SceneObject& object : scene.m_objects)
		{
			if (object.m_behaviours.Get<Bookshelf>() != nullptr)
			{
				for (const std::string& file : GetBookSpinesFiles())
					files.insert(file);
			}

			if (object.m_behaviours.Get<Nameplate>() != nullptr)
			{
				for (const std::string& file : GetPlateFiles())
					files.insert(file);
			}

			const CustomImage* image = object.m_behaviours.Get<CustomImage>();
			if (image == nullptr || !done.insert(image->m_choices).second)
				continue;
			for (const std::string& file : image->FindChoices())
				files.insert(file);
		}
		return { files.begin(), files.end() };
	}
}
