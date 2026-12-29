#include "Export/MacApp.h"

#include "Core/Files.h"
#include "Export/MacSignature.h"
#include "Export/ZipFile.h"

#include <cstdint>
#include <optional>
#include <stdexcept>

namespace Export
{
	namespace fs = std::filesystem;

	static std::string EscapeXml(const std::string& text)
	{
		std::string result;
		for (const char c : text)
		{
			switch (c)
			{
			case '&': result += "&amp;"; break;
			case '<': result += "&lt;"; break;
			case '>': result += "&gt;"; break;
			default: result += c;
			}
		}
		return result;
	}

	// Different for each name, so that a Mac does not take two games for the same one
	static std::string MakeIdentifier(const std::string& title)
	{
		static constexpr char DIGITS[] = "0123456789abcdef";
		std::string identifier = MAC_IDENTIFIER;
		const std::string hash = Sha256(title);
		for (size_t i = 0; i < 8; ++i)
		{
			const unsigned char byte = static_cast<unsigned char>(hash[i / 2]);
			identifier[identifier.size() - 8 + i] = DIGITS[i % 2 == 0 ? byte >> 4 : byte & 15];
		}
		return identifier;
	}

	// Even the tools of Apple make a wrong signature when the name of the program has an accent. The app itself keeps its title.
	static std::string MakeProgramName(const std::string& title, const std::string& identifier)
	{
		for (const char c : title)
		{
			if (static_cast<unsigned char>(c) >= 128)
				return "Game" + identifier.substr(identifier.size() - 9);
		}
		return title;
	}

	static std::string MakeInfo(const std::string& title, const std::string& program, const std::string& identifier, bool hasIcon)
	{
		const std::string name = EscapeXml(title);
		std::string text = R"(<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
)";
		const auto add = [&text](const char* key, const std::string& value)
		{
			text += std::string("\t<key>") + key + "</key>\n\t<string>" + value + "</string>\n";
		};
		add("CFBundleExecutable", EscapeXml(program));
		add("CFBundleIdentifier", identifier);
		add("CFBundleInfoDictionaryVersion", "6.0");
		add("CFBundleName", name);
		add("CFBundleDisplayName", name);
		add("CFBundlePackageType", "APPL");
		add("CFBundleShortVersionString", "1.0");
		add("CFBundleVersion", "1");
		if (hasIcon)
			add("CFBundleIconFile", "icon.icns");
		add("LSApplicationCategoryType", "public.app-category.games");
		add("LSMinimumSystemVersion", "11.0");
		text += "\t<key>NSHighResolutionCapable</key>\n\t<true/>\n</dict>\n</plist>\n";
		return text;
	}

	// Each image has a type, then its size. The big end first.
	static std::string MakeIcns(const std::map<int, std::string>& images)
	{
		static const std::map<int, std::string> TYPES = { { 16, "icp4" }, { 32, "ic11" }, { 64, "ic12" }, { 128, "ic07" }, { 256, "ic08" } };
		const auto writeSize = [](std::string& bytes, size_t size)
		{
			for (int i = 3; i >= 0; --i)
				bytes.push_back(static_cast<char>((static_cast<std::uint32_t>(size) >> (8 * i)) & 0xFF));
		};

		std::string content;
		for (const auto& [size, png] : images)
		{
			const auto type = TYPES.find(size);
			if (type == TYPES.end())
				continue;
			content += type->second;
			writeSize(content, png.size() + 8);
			content += png;
		}
		std::string bytes = "icns";
		writeSize(bytes, content.size() + 8);
		return bytes + content;
	}

	// Core::Pack writes at the end of a file: here it starts from nothing
	static std::string MakePack(const std::map<std::string, std::string>& files, fs::path temporary)
	{
		temporary += ".pack";
		std::error_code ignored;
		fs::remove(temporary, ignored);
		Core::Pack::Append(temporary, files);
		std::optional<std::string> pack = Core::ReadFile(temporary);
		fs::remove(temporary, ignored);
		if (!pack)
			throw std::runtime_error("couldn't read the files of the game");
		return std::move(*pack);
	}

	void WriteMacApp(const MacApp& app, const fs::path& zip)
	{
		std::optional<std::string> program = Core::ReadFile(app.m_program);
		if (!program)
			throw std::runtime_error("the Mac program is missing");

		std::map<std::string, std::string> resources;
		resources["Resources/game.pack"] = MakePack(app.m_files, zip);
		if (!app.m_icon.empty())
			resources["Resources/icon.icns"] = MakeIcns(app.m_icon);

		const std::string identifier = MakeIdentifier(app.m_title);
		const std::string programName = MakeProgramName(app.m_title, identifier);
		const std::string info = MakeInfo(app.m_title, programName, identifier, !app.m_icon.empty());
		const std::string codeResources = MakeCodeResources(resources);
		UpdateSignature(*program, identifier, info, codeResources);

		// The old version is replaced only once the new one is complete
		fs::path temporary = zip;
		temporary += ".tmp";
		std::error_code error;
		try
		{
			ZipFile file(temporary);
			const std::string contents = app.m_title + ".app/Contents/";
			file.Add(contents + "Info.plist", info);
			file.Add(contents + "MacOS/" + programName, *program, true);
			for (const auto& [path, content] : resources)
				file.Add(contents + path, content);
			file.Add(contents + "_CodeSignature/CodeResources", codeResources);
			file.Close();
		}
		catch (...)
		{
			fs::remove(temporary, error);
			throw;
		}

		fs::rename(temporary, zip, error);
		if (error)
		{
			std::error_code ignored;
			fs::remove(temporary, ignored);
			throw std::runtime_error("couldn't replace " + zip.filename().u8string() + " (" + error.message() + ")");
		}
	}
}
