#include "Export/MacSignature.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace Export
{
	// ---- Hash --------------------------------------------------------------

	static std::uint32_t RotateRight(std::uint32_t value, int bits)
	{
		return (value >> bits) | (value << (32 - bits));
	}

	std::string Sha256(const std::string& bytes)
	{
		static constexpr std::array<std::uint32_t, 64> K = {
			0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
			0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
			0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
			0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
			0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
			0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
			0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
			0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
		std::array<std::uint32_t, 8> state = {
			0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };

		// A 1, zeros up to a multiple of 64 bytes, and the size in bits
		std::string text = bytes;
		text.push_back(static_cast<char>(0x80));
		text.append((64 + 56 - text.size() % 64) % 64, '\0');
		const std::uint64_t bits = static_cast<std::uint64_t>(bytes.size()) * 8;
		for (int i = 7; i >= 0; --i)
			text.push_back(static_cast<char>((bits >> (8 * i)) & 0xFF));

		for (size_t block = 0; block < text.size(); block += 64)
		{
			std::array<std::uint32_t, 64> words{};
			for (size_t i = 0; i < 64; ++i)
				words[i / 4] = (words[i / 4] << 8) | static_cast<unsigned char>(text[block + i]);
			for (size_t i = 16; i < 64; ++i)
			{
				const std::uint32_t a = words[i - 15];
				const std::uint32_t b = words[i - 2];
				words[i] = words[i - 16] + (RotateRight(a, 7) ^ RotateRight(a, 18) ^ (a >> 3))
					+ words[i - 7] + (RotateRight(b, 17) ^ RotateRight(b, 19) ^ (b >> 10));
			}

			std::array<std::uint32_t, 8> s = state;
			for (size_t i = 0; i < 64; ++i)
			{
				const std::uint32_t t1 = s[7] + (RotateRight(s[4], 6) ^ RotateRight(s[4], 11) ^ RotateRight(s[4], 25))
					+ ((s[4] & s[5]) ^ (~s[4] & s[6])) + K[i] + words[i];
				const std::uint32_t t2 = (RotateRight(s[0], 2) ^ RotateRight(s[0], 13) ^ RotateRight(s[0], 22))
					+ ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
				s = { t1 + t2, s[0], s[1], s[2], s[3] + t1, s[4], s[5], s[6] };
			}
			for (size_t i = 0; i < 8; ++i)
				state[i] += s[i];
		}

		std::string hash;
		for (const std::uint32_t value : state)
		{
			for (int i = 3; i >= 0; --i)
				hash.push_back(static_cast<char>((value >> (8 * i)) & 0xFF));
		}
		return hash;
	}

	static std::string ToBase64(const std::string& bytes)
	{
		static constexpr char LETTERS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
		std::string text;
		for (size_t i = 0; i < bytes.size(); i += 3)
		{
			std::uint32_t value = 0;
			for (size_t j = 0; j < 3; ++j)
				value = (value << 8) | (i + j < bytes.size() ? static_cast<unsigned char>(bytes[i + j]) : 0u);
			for (size_t j = 0; j < 4; ++j)
				text.push_back(i + j <= bytes.size() ? LETTERS[(value >> (18 - 6 * j)) & 63] : '=');
		}
		return text;
	}

	// ---- List of the files -------------------------------------------------

	std::string MakeCodeResources(const std::map<std::string, std::string>& resources)
	{
		std::string text = R"(<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>files</key>
	<dict/>
	<key>files2</key>
	<dict>
)";
		for (const auto& [path, content] : resources)
			text += "\t\t<key>" + path + "</key>\n\t\t<dict>\n\t\t\t<key>hash2</key>\n\t\t\t<data>" + ToBase64(Sha256(content)) + "</data>\n\t\t</dict>\n";

		// The usual rules of Apple: what is in the list, and what can change without breaking the signature
		text += R"(	</dict>
	<key>rules</key>
	<dict>
		<key>^Resources/</key>
		<true/>
		<key>^Resources/.*\.lproj/</key>
		<dict>
			<key>optional</key>
			<true/>
			<key>weight</key>
			<real>1000</real>
		</dict>
		<key>^Resources/.*\.lproj/locversion.plist$</key>
		<dict>
			<key>omit</key>
			<true/>
			<key>weight</key>
			<real>1100</real>
		</dict>
		<key>^Resources/Base\.lproj/</key>
		<dict>
			<key>weight</key>
			<real>1010</real>
		</dict>
		<key>^version.plist$</key>
		<true/>
	</dict>
	<key>rules2</key>
	<dict>
		<key>.*\.dSYM($|/)</key>
		<dict>
			<key>weight</key>
			<real>11</real>
		</dict>
		<key>^(.*/)?\.DS_Store$</key>
		<dict>
			<key>omit</key>
			<true/>
			<key>weight</key>
			<real>2000</real>
		</dict>
		<key>^(Frameworks|SharedFrameworks|PlugIns|Plug-ins|XPCServices|Helpers|MacOS|Library/(Automator|Spotlight|LoginItems))/</key>
		<dict>
			<key>nested</key>
			<true/>
			<key>weight</key>
			<real>10</real>
		</dict>
		<key>^.*</key>
		<true/>
		<key>^Info\.plist$</key>
		<dict>
			<key>omit</key>
			<true/>
			<key>weight</key>
			<real>20</real>
		</dict>
		<key>^PkgInfo$</key>
		<dict>
			<key>omit</key>
			<true/>
			<key>weight</key>
			<real>20</real>
		</dict>
		<key>^Resources/</key>
		<dict>
			<key>weight</key>
			<real>20</real>
		</dict>
		<key>^Resources/.*\.lproj/</key>
		<dict>
			<key>optional</key>
			<true/>
			<key>weight</key>
			<real>1000</real>
		</dict>
		<key>^Resources/.*\.lproj/locversion.plist$</key>
		<dict>
			<key>omit</key>
			<true/>
			<key>weight</key>
			<real>1100</real>
		</dict>
		<key>^Resources/Base\.lproj/</key>
		<dict>
			<key>weight</key>
			<real>1010</real>
		</dict>
		<key>^[^/]+$</key>
		<dict>
			<key>nested</key>
			<true/>
			<key>weight</key>
			<real>10</real>
		</dict>
		<key>^embedded\.provisionprofile$</key>
		<dict>
			<key>weight</key>
			<real>20</real>
		</dict>
		<key>^version\.plist$</key>
		<dict>
			<key>weight</key>
			<real>20</real>
		</dict>
	</dict>
</dict>
</plist>
)";
		return text;
	}

	// ---- Signature in the program ------------------------------------------

	static constexpr char NOT_SIGNED[] = "the Mac program has no signature that can be used. Take it again from GitHub";

	static std::uint32_t Read(const std::string& bytes, size_t position, bool smallEndFirst)
	{
		if (position > bytes.size() || bytes.size() - position < 4)
			throw std::runtime_error(NOT_SIGNED);

		std::uint32_t value = 0;
		for (size_t i = 0; i < 4; ++i)
			value |= static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[position + i])) << (8 * (smallEndFirst ? i : 3 - i));
		return value;
	}

	static std::uint32_t ReadBig(const std::string& bytes, size_t position) { return Read(bytes, position, false); }
	static std::uint32_t ReadLittle(const std::string& bytes, size_t position) { return Read(bytes, position, true); }

	static void Replace(std::string& bytes, size_t position, const std::string& value)
	{
		if (position > bytes.size() || bytes.size() - position < value.size())
			throw std::runtime_error(NOT_SIGNED);
		std::memcpy(&bytes[position], value.data(), value.size());
	}

	// The "code directory": the identifier, a hash of each part of the program and, before them, the ones of the other files
	static void UpdateDirectory(std::string& program, size_t directory, const std::string& identifier, const std::string& infoHash, const std::string& resourcesHash)
	{
		const size_t hashes = directory + ReadBig(program, directory + 16);
		const size_t name = directory + ReadBig(program, directory + 20);
		const std::uint32_t specialCount = ReadBig(program, directory + 24);
		const std::uint32_t hashFormat = ReadBig(program, directory + 36) >> 16; // size, type
		static constexpr std::uint32_t INFO = 1;      // number of the hash of Info.plist
		static constexpr std::uint32_t RESOURCES = 3; // and of CodeResources
		static constexpr std::uint32_t SHA256 = 0x2002; // 32 bytes, type 2
		if (hashFormat != SHA256 || specialCount < RESOURCES || hashes < directory + 32 * static_cast<size_t>(specialCount)
			|| program.compare(name, sizeof(MAC_IDENTIFIER), MAC_IDENTIFIER, sizeof(MAC_IDENTIFIER)) != 0)
			throw std::runtime_error(NOT_SIGNED);

		Replace(program, name, identifier);
		Replace(program, hashes - 32 * INFO, infoHash);
		Replace(program, hashes - 32 * RESOURCES, resourcesHash);
	}

	// One program, for one type of processor. The file has two of them.
	static void UpdateProgram(std::string& program, size_t start, const std::string& identifier, const std::string& infoHash, const std::string& resourcesHash)
	{
		static constexpr std::uint32_t MACHO_64 = 0xFEEDFACF;
		static constexpr std::uint32_t SIGNATURE_COMMAND = 0x1D;
		static constexpr std::uint32_t DIRECTORY_MARK = 0xFADE0C02;
		if (ReadLittle(program, start) != MACHO_64)
			throw std::runtime_error(NOT_SIGNED);

		const std::uint32_t commandCount = ReadLittle(program, start + 16);
		size_t command = start + 32;
		for (std::uint32_t i = 0; i < commandCount; ++i)
		{
			if (ReadLittle(program, command) != SIGNATURE_COMMAND)
			{
				command += ReadLittle(program, command + 4);
				continue;
			}

			bool found = false;
			const size_t signature = start + ReadLittle(program, command + 8);
			const std::uint32_t partCount = ReadBig(program, signature + 8);
			for (std::uint32_t part = 0; part < partCount; ++part)
			{
				const size_t position = signature + ReadBig(program, signature + 16 + 8 * static_cast<size_t>(part));
				if (ReadBig(program, position) != DIRECTORY_MARK)
					continue;
				UpdateDirectory(program, position, identifier, infoHash, resourcesHash);
				found = true;
			}
			if (found)
				return;
			break;
		}
		throw std::runtime_error(NOT_SIGNED);
	}

	void UpdateSignature(std::string& program, const std::string& identifier, const std::string& infoPlist, const std::string& codeResources)
	{
		if (identifier.size() != sizeof(MAC_IDENTIFIER) - 1)
			throw std::runtime_error("wrong identifier for the Mac app");

		const std::string infoHash = Sha256(infoPlist);
		const std::string resourcesHash = Sha256(codeResources);

		static constexpr std::uint32_t SEVERAL_PROGRAMS = 0xCAFEBABE;
		if (ReadBig(program, 0) != SEVERAL_PROGRAMS)
		{
			UpdateProgram(program, 0, identifier, infoHash, resourcesHash);
			return;
		}
		const std::uint32_t count = ReadBig(program, 4);
		for (std::uint32_t i = 0; i < count; ++i)
			UpdateProgram(program, ReadBig(program, 8 + 20 * static_cast<size_t>(i) + 8), identifier, infoHash, resourcesHash);
	}
}
