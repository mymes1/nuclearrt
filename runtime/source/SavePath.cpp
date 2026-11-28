#include "SavePath.h"

#include <cstdlib>

#if defined(PLATFORM_ANDROID) || defined(PLATFORM_IOS)
#if defined(NUCLEAR_BACKEND_SDL3)
#include <SDL3/SDL_filesystem.h>
#endif
#endif

namespace SavePath
{
	std::filesystem::path GetSaveDirectory()
	{
#if defined(PLATFORM_WINDOWS)
		const char* appData = std::getenv("APPDATA");
		if (appData)
			return std::filesystem::path(appData) / "NuclearApplications";
		return std::filesystem::current_path();
#elif defined(PLATFORM_MACOS)
		const char* home = std::getenv("HOME");
		if (home)
			return std::filesystem::path(home) / "Library/Application Support/NuclearApplications";
		return std::filesystem::current_path();
#elif defined(PLATFORM_ANDROID) || defined(PLATFORM_IOS)
#if defined(NUCLEAR_BACKEND_SDL3)
		char* prefPath = SDL_GetPrefPath("NuclearApplications", "saves");
		if (prefPath)
		{
			std::filesystem::path result(prefPath);
			SDL_free(prefPath);
			return result;
		}
#endif
		return std::filesystem::current_path();
#elif defined(PLATFORM_WEB)
		return std::filesystem::path("/disk/AppData/Roaming/NuclearApplications");
#else
		const char* xdg = std::getenv("XDG_DATA_HOME");
		if (xdg)
			return std::filesystem::path(xdg) / "NuclearApplications";
		const char* home = std::getenv("HOME");
		if (home)
			return std::filesystem::path(home) / ".local/share/NuclearApplications";
		return std::filesystem::current_path();
#endif
	}

	std::filesystem::path Resolve(const std::string& path)
	{
		std::filesystem::path requested(path);

		if (requested.empty())
			return requested;

		if (requested.is_absolute())
			return requested;

		std::error_code ec;
		std::filesystem::path directory = GetSaveDirectory();

		if (!std::filesystem::exists(directory, ec))
			std::filesystem::create_directories(directory, ec);

		return directory / requested;
	}
}
