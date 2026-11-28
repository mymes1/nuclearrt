#pragma once

#include <string>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// File: filesystem operations (delete a file, create a directory). Paths that
// are not absolute are resolved against the game's writable save directory so
// that the same events work on desktop and on Android, where the game cannot
// write next to the executable.
class FileExtension : public Extension {
public:
	FileExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}

	void Initialize() override;

	bool DeleteFile(const std::string& path);
	bool CreateDirectory(const std::string& path);
	bool FileExists(const std::string& path);
	bool DirectoryExists(const std::string& path);
};
