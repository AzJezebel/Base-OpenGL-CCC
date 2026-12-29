#include "Core/Platform.h"

// Only compiled on macOS, see CMakeLists.txt. Objective-C++: the windows of the system have no C++ version.
//
// An exported game is a folder that the Finder shows as one file:
//   Name.app/Contents/MacOS/Name           the program
//   Name.app/Contents/Resources/game.pack  its files. They cannot be inside the program as on Windows: a Mac refuses to
//                                          start a program that was changed after it was signed.

#import <AppKit/AppKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include <mach-o/dyld.h>

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

namespace Core::Platform
{
	static NSString* ToNative(const std::string& text)
	{
		return [NSString stringWithUTF8String:text.c_str()];
	}

	std::filesystem::path GetExecutablePath()
	{
		std::uint32_t size = 0;
		_NSGetExecutablePath(nullptr, &size);
		std::string buffer(size, '\0');
		if (_NSGetExecutablePath(buffer.data(), &size) != 0)
			return {};

		std::error_code error;
		const std::filesystem::path path = std::filesystem::u8path(buffer.c_str());
		const std::filesystem::path real = std::filesystem::canonical(path, error);
		return error ? path : real;
	}

	std::filesystem::path GetPackFile()
	{
		return GetExecutablePath().parent_path().parent_path() / "Resources" / "game.pack";
	}

	// Not next to the game: macOS can run it from a temporary folder where nothing can be written
	std::filesystem::path GetPlayerDir()
	{
		@autoreleasepool
		{
			NSArray<NSString*>* folders = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES);
			const std::filesystem::path support = std::filesystem::u8path([[folders firstObject] UTF8String]);
			return support / GetExecutablePath().filename();
		}
	}

	void SetFullscreen(bool fullscreen)
	{
		[NSApp setPresentationOptions:fullscreen
			? (NSApplicationPresentationHideDock | NSApplicationPresentationHideMenuBar) : NSApplicationPresentationDefault];
	}

	void ShowError(const std::string& message)
	{
		std::cerr << message << std::endl;
		@autoreleasepool
		{
			[NSApplication sharedApplication];
			NSAlert* alert = [[NSAlert alloc] init];
			[alert setMessageText:@"Error"];
			[alert setInformativeText:ToNative(message)];
			[alert runModal];
		}
	}

	bool HasFileWindow()
	{
		return true;
	}

	std::filesystem::path ChooseImage()
	{
		@autoreleasepool
		{
			NSWindow* game = [NSApp keyWindow];
			NSOpenPanel* panel = [NSOpenPanel openPanel];
			[panel setMessage:@"Choose an image"];
			[panel setAllowedContentTypes:@[ UTTypePNG, UTTypeJPEG, UTTypeBMP ]];
			[panel setAllowsMultipleSelection:NO];
			[panel setCanChooseDirectories:NO];
			[panel setLevel:[game level] + 1]; // above a game in full screen

			const bool isChosen = [panel runModal] == NSModalResponseOK;
			std::filesystem::path file;
			if (isChosen && [[panel URL] path] != nil)
				file = std::filesystem::u8path([[[panel URL] path] UTF8String]);
			[game makeKeyAndOrderFront:nil];
			return file;
		}
	}

	bool MoveToTrash(const std::filesystem::path& file)
	{
		@autoreleasepool
		{
			NSURL* url = [NSURL fileURLWithPath:ToNative(file.u8string())];
			return [[NSFileManager defaultManager] trashItemAtURL:url resultingItemURL:nil error:nil] == YES;
		}
	}

	// The icon of a Mac game is a file next to its pack
	bool SetIconResources(const std::filesystem::path& /*executable*/, const std::string& /*directory*/, const std::vector<std::string>& /*images*/, int /*firstId*/)
	{
		return true;
	}

	void OpenFolder(const std::filesystem::path& folder)
	{
		@autoreleasepool
		{
			[[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:ToNative(folder.u8string())]];
		}
	}

	int Run(const std::string& program, const std::string& arguments, const std::filesystem::path& log)
	{
		return std::system(("\"" + program + "\" " + arguments + " > \"" + log.u8string() + "\" 2>&1").c_str());
	}
}
