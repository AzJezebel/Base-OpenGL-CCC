#pragma once

#include "Gameplay/Margin.h"
#include "Resources/Texture.h"

#include <cstddef>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Gameplay
{
	// What the player makes in a level: the expansions of the room, and the images.
	// Saved at each change in saves/<level>/, or in resources/ next to the .exe of an exported game.
	// The images are copied there: the player can move or delete the originals.
	//
	// An image is given to a "slot": a painting, or something shared such as "wall".
	class Showroom
	{
	public:
		// What is in showroom.json
		struct Content
		{
			int m_expansions = 0;
			std::map<std::string, std::string> m_images; // slot -> name in images/, or path in resources/ (with a /)
			std::map<std::string, std::vector<std::string>> m_books; // id of the shelf -> titles
			std::map<std::string, std::string> m_names; // id of the object with the plate -> name
			std::map<std::string, std::string> m_margins; // painting -> see Margin, "*": the ones without their own
			std::map<std::string, float> m_raises; // slot of AdjustableHeight -> meters above the place in the level
		};
		static Content Read(const std::string& text); // throws std::exception if it is not valid
		static std::string ToText(const Content& content);

		void Open(const std::string& level); // nothing is written until the first change
		void Close();
		bool SaveAll() { return Save(); } // everything, even if nothing changed. If it fails, GetStatus() explains why.

		int GetExpansions() const { return m_content.m_expansions; }
		void Expand();

		bool Import(const std::string& slot, const std::filesystem::path& source);
		void SetImage(const std::string& slot, const std::string& file); // already imported, or a texture of the game
		void SetImages(const std::map<std::string, std::string>& images); // several slots at once
		void RemoveImage(const std::string& slot);                       // the file stays in the folder
		void ResetImage(const std::string& slot);                        // as in a new game
		const std::string& GetImage(const std::string& slot) const;      // empty if there is none

		// nullptr if there is no image. "repeat": the image is a pattern.
		std::shared_ptr<Resources::Texture> GetTexture(const std::string& slot, bool repeat);

		std::shared_ptr<Resources::Texture> GetFileTexture(const std::string& file, bool repeat);

		// ---- Books: titles written on a shelf ----
		const std::vector<std::string>& GetBooks(const std::string& shelf) const;
		void AddBook(const std::string& shelf, const std::string& title);
		void SetBook(const std::string& shelf, size_t index, const std::string& title); // visible at once, call SaveBooks after
		void RemoveBook(const std::string& shelf, size_t index);
		void SaveBooks() { Save(); }
		std::shared_ptr<Resources::Texture> GetBookSpines(const std::string& shelf); // nullptr without title

		// ---- Names: written on a plate ----
		const std::string& GetName(const std::string& plate) const; // empty if there is none
		void SetName(const std::string& plate, const std::string& name); // visible at once, call SaveNames after
		void SaveNames() { Save(); }
		std::shared_ptr<Resources::Texture> GetPlate(const std::string& plate); // nullptr without name

		// ---- Margins: board around a painting ----
		Margin GetMargin(const std::string& painting) const;
		void SetMargin(const std::string& painting, const Margin& margin); // visible at once, call SaveMargins after
		void SetAllMargins(const Margin& margin);
		void SaveMargins() { Save(); }

		// ---- Heights ----
		float GetRaise(const std::string& slot) const; // 0: as in the level
		void SetRaise(const std::string& slot, float meters); // visible at once, call SaveRaises after
		void ResetRaise(const std::string& slot);             // as in a new game
		void SaveRaises() { Save(); }

		const std::vector<std::string>& GetFiles() const { return m_files; } // every imported image
		std::filesystem::path GetFolder() const { return m_folder; }

		const std::string& GetStatus() const { return m_status; }
		bool IsStatusError() const { return m_statusIsError; }
		void ClearStatus() { m_status.clear(); }

	private:
		void Load();
		bool Save();
		void RefreshFiles();
		void SetStatus(const std::string& status, bool isError);

		std::filesystem::path m_folder; // empty when closed
		Content m_content;
		Content m_defaults; // of a new game
		std::map<std::string, std::shared_ptr<Resources::Texture>> m_textures; // by file, nullptr if it cannot be read
		std::map<std::string, std::shared_ptr<Resources::Texture>> m_spines;   // by shelf
		std::map<std::string, std::shared_ptr<Resources::Texture>> m_plates;   // by plate
		std::vector<std::string> m_files;
		std::string m_status;
		bool m_statusIsError = false;
		bool m_fileHasError = false;
	};
}
