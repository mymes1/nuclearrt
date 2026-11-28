#pragma once

#include <filesystem>
#include <string>

// Helpers for the writable directory games store data in. Extensions take paths
// from game events (Appdrive$ + Appdir$ + "save.dat" style), which are absolute
// paths on Windows but meaningless on Android and Linux, so relative paths are
// redirected into a per-game directory the process can actually write to.
namespace SavePath
{
	std::filesystem::path GetSaveDirectory();

	// Absolute paths are used as given; anything else lands in the save
	// directory, which is created if it does not exist yet.
	std::filesystem::path Resolve(const std::string& path);
}
