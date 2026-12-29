#include "Core/Platform.h"

// Only compiled on Windows, see CMakeLists.txt

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>

#include <iostream>
#include <vector>

namespace Core::Platform
{
	static std::wstring ToWide(const std::string& text)
	{
		return std::filesystem::u8path(text).wstring();
	}

	std::filesystem::path GetExecutablePath()
	{
		std::vector<wchar_t> buffer(32768);
		const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
		return std::filesystem::path(std::wstring(buffer.data(), length));
	}

	std::filesystem::path GetPackFile()
	{
		return GetExecutablePath();
	}

	std::filesystem::path GetPlayerDir()
	{
		return GetExecutablePath().parent_path() / "resources";
	}

	bool NeedsRealFullscreen()
	{
		return false;
	}

	void ShowError(const std::string& message)
	{
		std::cerr << message << std::endl;
		MessageBoxW(nullptr, ToWide(message).c_str(), L"Error", MB_OK | MB_ICONERROR);
	}

	bool HasFileWindow()
	{
		return true;
	}

	std::filesystem::path ChooseImage()
	{
		std::vector<wchar_t> buffer(32768, L'\0');

		OPENFILENAMEW window{};
		window.lStructSize = sizeof(window);
		window.hwndOwner = GetActiveWindow();
		window.lpstrFilter = L"Images (png, jpg, jpeg, bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0";
		window.lpstrFile = buffer.data();
		window.nMaxFile = static_cast<DWORD>(buffer.size());
		window.lpstrTitle = L"Choose an image";
		window.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;

		return GetOpenFileNameW(&window) ? std::filesystem::path(buffer.data()) : std::filesystem::path();
	}

	bool MoveToTrash(const std::filesystem::path& file)
	{
		std::wstring names = std::filesystem::path(file).make_preferred().wstring();
		names.push_back(L'\0'); // the list of files ends with two zeros

		SHFILEOPSTRUCTW operation{};
		operation.wFunc = FO_DELETE;
		operation.pFrom = names.c_str();
		operation.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
		return SHFileOperationW(&operation) == 0 && !operation.fAnyOperationsAborted;
	}

	static bool TrySetIcon(const std::filesystem::path& executable, const std::string& directory, const std::vector<std::string>& images, int firstId)
	{
		const HANDLE update = BeginUpdateResourceW(executable.c_str(), FALSE);
		if (update == nullptr)
			return false;

		// The numbers of the types of resources, as in RT_ICON and RT_GROUP_ICON
		static const wchar_t* const ICON = MAKEINTRESOURCEW(3);
		static const wchar_t* const ICON_GROUP = MAKEINTRESOURCEW(14);
		const WORD language = MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL);

		bool worked = true;
		for (size_t i = 0; i < images.size(); ++i)
		{
			worked = worked && UpdateResourceW(update, ICON, MAKEINTRESOURCEW(firstId + static_cast<int>(i)), language,
				const_cast<char*>(images[i].data()), static_cast<DWORD>(images[i].size()));
		}
		// GLFW uses this name for its window. Windows shows the first icon it finds in the file: there is no other.
		worked = worked && UpdateResourceW(update, ICON_GROUP, L"GLFW_ICON", language, const_cast<char*>(directory.data()), static_cast<DWORD>(directory.size()));
		return EndUpdateResourceW(update, worked ? FALSE : TRUE) && worked;
	}

	bool SetIconResources(const std::filesystem::path& executable, const std::string& directory, const std::vector<std::string>& images, int firstId)
	{
		// An antivirus often reads a new .exe for a moment, and nothing can be written meanwhile
		for (int attempt = 0; attempt < 10; ++attempt)
		{
			if (TrySetIcon(executable, directory, images, firstId))
				return true;
			Sleep(300);
		}
		return false;
	}

	void OpenFolder(const std::filesystem::path& folder)
	{
		ShellExecuteW(nullptr, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	}

	int Run(const std::string& program, const std::string& arguments, const std::filesystem::path& log)
	{
		// The log file is given to the program as its output
		SECURITY_ATTRIBUTES inheritable{ sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE };
		const HANDLE output = CreateFileW(log.c_str(), GENERIC_WRITE,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, &inheritable, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (output == INVALID_HANDLE_VALUE)
			return -1;

		// MSBuild keeps processes alive for the next build, which would also keep the log file open
		SetEnvironmentVariableW(L"MSBUILDDISABLENODEREUSE", L"1");

		STARTUPINFOW startup{};
		startup.cb = sizeof(startup);
		startup.dwFlags = STARTF_USESTDHANDLES;
		startup.hStdOutput = output;
		startup.hStdError = output;

		std::wstring command = ToWide("\"" + program + "\" " + arguments);
		PROCESS_INFORMATION process{};
		DWORD exitCode = static_cast<DWORD>(-1);

		if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process))
		{
			WaitForSingleObject(process.hProcess, INFINITE);
			GetExitCodeProcess(process.hProcess, &exitCode);
			CloseHandle(process.hThread);
			CloseHandle(process.hProcess);
		}

		CloseHandle(output);
		return static_cast<int>(exitCode);
	}
}
