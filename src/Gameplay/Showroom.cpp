#include "Gameplay/Showroom.h"

#include "Core/JsonFields.h"
#include "Core/Paths.h"
#include "Gameplay/BookSpines.h"
#include "Gameplay/PlateText.h"
#include "Resources/ImageImport.h"

#include <algorithm>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace Gameplay
{
	namespace fs = std::filesystem;

	static constexpr int VERSION = 1;

	void Showroom::Open(const std::string& level)
	{
		const fs::path folder = Core::GetSaveDir(level);
		std::error_code code;
		if (folder == m_folder && fs::exists(folder / "showroom.json", code))
			return; // the level restarts: everything is already here

		Close();
		m_folder = folder;
		Load();
		RefreshFiles();
	}

	void Showroom::Close()
	{
		*this = Showroom();
	}

	void Showroom::SetStatus(const std::string& status, bool isError)
	{
		m_status = status;
		m_statusIsError = isError;
		(isError ? std::cerr : std::cout) << "[Showroom] " << status << std::endl;
	}

	// ---- File --------------------------------------------------------------

	Showroom::Content Showroom::Read(const std::string& text)
	{
		const Core::Json json = Core::JsonFromText(text);
		if (!json.is_object())
			throw std::runtime_error("the file must start with {");

		Content content;
		Core::Read(json, "expansions", content.m_expansions);
		Core::Read(json, "images", content.m_images);
		Core::Read(json, "books", content.m_books);
		Core::Read(json, "names", content.m_names);
		Core::Read(json, "margins", content.m_margins);
		Core::Read(json, "raises", content.m_raises);
		content.m_expansions = std::max(content.m_expansions, 0);
		return content;
	}

	std::string Showroom::ToText(const Content& content)
	{
		Core::Json json;
		json["version"] = VERSION;
		json["expansions"] = content.m_expansions;
		json["images"] = Core::Json::object();
		for (const auto& [slot, image] : content.m_images)
			json["images"][slot] = image;
		json["books"] = Core::Json::object();
		for (const auto& [shelf, titles] : content.m_books)
			json["books"][shelf] = titles;
		json["names"] = Core::Json::object();
		for (const auto& [plate, name] : content.m_names)
			json["names"][plate] = name;
		json["margins"] = Core::Json::object();
		for (const auto& [painting, margin] : content.m_margins)
			json["margins"][painting] = margin;
		json["raises"] = Core::Json::object();
		for (const auto& [slot, meters] : content.m_raises)
			json["raises"][slot] = Core::Round(meters);
		return Core::JsonToText(json);
	}

	void Showroom::Load()
	{
		// In an exported game, a new player starts with the museum of the author
		if (Core::IsStandalone())
		{
			if (const std::optional<std::string> text = Core::ReadTextFile(Core::GetDefaultsDir() / "showroom.json"))
				m_defaults = Read(*text);
			m_content = m_defaults;
		}

		const std::optional<std::string> text = Core::ReadTextFile(m_folder / "showroom.json");
		if (!text)
			return; // nothing saved yet

		try
		{
			m_content = Read(*text);
		}
		catch (const std::exception& error)
		{
			m_fileHasError = true;
			SetStatus(std::string("showroom.json cannot be read: ") + error.what(), true);
		}
	}

	bool Showroom::Save()
	{
		const fs::path file = m_folder / "showroom.json";

		// Never lose a damaged save: it can be repaired by hand
		if (m_fileHasError)
		{
			std::error_code code;
			fs::copy_file(file, m_folder / "showroom.json.bak", fs::copy_options::overwrite_existing, code);
			m_fileHasError = false;
		}

		std::string error;
		if (Core::WriteTextFile(file, ToText(m_content), error))
			return true;
		SetStatus("Couldn't save: " + error, true);
		return false;
	}

	void Showroom::RefreshFiles()
	{
		m_files.clear();

		std::error_code code;
		for (const auto& entry : fs::directory_iterator(m_folder / "images", code))
		{
			if (entry.path().extension() != ".tmp")
				m_files.push_back(entry.path().filename().u8string());
		}
		std::sort(m_files.begin(), m_files.end());
	}

	// ---- Changes -----------------------------------------------------------

	void Showroom::Expand()
	{
		++m_content.m_expansions;
		Save();
	}

	bool Showroom::Import(const std::string& slot, const fs::path& source)
	{
		try
		{
			const std::string file = Resources::ImportImage(source, m_folder / "images");
			RefreshFiles();
			SetStatus("Added " + file, false);
			SetImage(slot, file);
			return true;
		}
		catch (const std::exception& error)
		{
			SetStatus(source.filename().u8string() + ": " + error.what(), true);
			return false;
		}
	}

	void Showroom::SetImage(const std::string& slot, const std::string& file)
	{
		m_content.m_images[slot] = file;
		Save();
	}

	void Showroom::SetImages(const std::map<std::string, std::string>& images)
	{
		for (const auto& [slot, file] : images)
			m_content.m_images[slot] = file;
		Save();
	}

	void Showroom::RemoveImage(const std::string& slot)
	{
		if (m_content.m_images.erase(slot) != 0)
			Save();
	}

	void Showroom::ResetImage(const std::string& slot)
	{
		const auto it = m_defaults.m_images.find(slot);
		if (it != m_defaults.m_images.end())
			SetImage(slot, it->second);
		else
			RemoveImage(slot);
	}

	const std::string& Showroom::GetImage(const std::string& slot) const
	{
		static const std::string NONE;
		const auto it = m_content.m_images.find(slot);
		return it != m_content.m_images.end() ? it->second : NONE;
	}

	std::shared_ptr<Resources::Texture> Showroom::GetTexture(const std::string& slot, bool repeat)
	{
		return GetFileTexture(GetImage(slot), repeat);
	}

	std::shared_ptr<Resources::Texture> Showroom::GetFileTexture(const std::string& file, bool repeat)
	{
		if (file.empty())
			return nullptr;

		// The same image can be a picture somewhere and a pattern elsewhere
		const std::string key = (repeat ? "pattern/" : "picture/") + file;
		const auto it = m_textures.find(key);
		if (it != m_textures.end())
			return it->second;

		const bool isFromGame = file.find('/') != std::string::npos; // an imported image is only a name
		const fs::path folder = isFromGame ? Core::GetResourcesDir() : m_folder / "images";
		auto texture = std::make_shared<Resources::Texture>(folder / fs::u8path(file));
		if (texture->IsValid())
			texture->SetRepeat(repeat);
		else
			texture = nullptr;
		m_textures[key] = texture;
		return texture;
	}

	// ---- Books -------------------------------------------------------------

	const std::vector<std::string>& Showroom::GetBooks(const std::string& shelf) const
	{
		static const std::vector<std::string> NONE;
		const auto it = m_content.m_books.find(shelf);
		return it != m_content.m_books.end() ? it->second : NONE;
	}

	void Showroom::AddBook(const std::string& shelf, const std::string& title)
	{
		m_content.m_books[shelf].push_back(title);
		m_spines.erase(shelf);
		Save();
	}

	void Showroom::SetBook(const std::string& shelf, size_t index, const std::string& title)
	{
		m_content.m_books.at(shelf).at(index) = title;
		m_spines.erase(shelf);
	}

	void Showroom::RemoveBook(const std::string& shelf, size_t index)
	{
		std::vector<std::string>& titles = m_content.m_books.at(shelf);
		titles.erase(titles.begin() + static_cast<std::ptrdiff_t>(index));
		if (titles.empty())
			m_content.m_books.erase(shelf);
		m_spines.erase(shelf);
		Save();
	}

	std::shared_ptr<Resources::Texture> Showroom::GetBookSpines(const std::string& shelf)
	{
		const std::vector<std::string>& titles = GetBooks(shelf);
		if (titles.empty())
			return nullptr;

		const auto it = m_spines.find(shelf);
		return it != m_spines.end() ? it->second : m_spines[shelf] = CreateBookSpines(titles);
	}

	// ---- Names -------------------------------------------------------------

	const std::string& Showroom::GetName(const std::string& plate) const
	{
		static const std::string NONE;
		const auto it = m_content.m_names.find(plate);
		return it != m_content.m_names.end() ? it->second : NONE;
	}

	void Showroom::SetName(const std::string& plate, const std::string& name)
	{
		if (name.empty())
			m_content.m_names.erase(plate);
		else
			m_content.m_names[plate] = name;
		m_plates.erase(plate);
	}

	std::shared_ptr<Resources::Texture> Showroom::GetPlate(const std::string& plate)
	{
		const std::string& name = GetName(plate);
		if (name.empty())
			return nullptr;

		const auto it = m_plates.find(plate);
		return it != m_plates.end() ? it->second : m_plates[plate] = CreatePlate(name);
	}

	// ---- Margins -----------------------------------------------------------

	static const std::string ALL_PAINTINGS = "*";

	Margin Showroom::GetMargin(const std::string& painting) const
	{
		auto it = m_content.m_margins.find(painting);
		if (it == m_content.m_margins.end())
			it = m_content.m_margins.find(ALL_PAINTINGS);
		return it != m_content.m_margins.end() ? Margin::FromText(it->second) : Margin();
	}

	void Showroom::SetMargin(const std::string& painting, const Margin& margin)
	{
		m_content.m_margins[painting] = margin.ToText();
	}

	void Showroom::SetAllMargins(const Margin& margin)
	{
		m_content.m_margins.clear();
		m_content.m_margins[ALL_PAINTINGS] = margin.ToText();
		Save();
	}

	// ---- Heights -----------------------------------------------------------

	float Showroom::GetRaise(const std::string& slot) const
	{
		const auto it = m_content.m_raises.find(slot);
		return it != m_content.m_raises.end() ? it->second : 0.f;
	}

	void Showroom::SetRaise(const std::string& slot, float meters)
	{
		m_content.m_raises[slot] = meters;
	}

	void Showroom::ResetRaise(const std::string& slot)
	{
		const auto it = m_defaults.m_raises.find(slot);
		if (it != m_defaults.m_raises.end())
			m_content.m_raises[slot] = it->second;
		else
			m_content.m_raises.erase(slot);
		Save();
	}
}
