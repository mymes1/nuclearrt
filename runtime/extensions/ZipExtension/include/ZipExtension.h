#pragma once

#include <string>
#include <vector>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// Zip Object: builds a zip archive from files on disk and extracts archives.
// The object collects file names with "Add File", writes them on "Close Zip",
// and extracts with "Unzip To".
class ZipExtension : public Extension {
public:
	ZipExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}

	void Initialize() override;

	bool OpenZip(const std::string& path);
	bool AddFile(const std::string& path);
	bool CloseZip();
	bool UnzipTo(const std::string& destination);
	void SetPassword(const std::string& password) { Password = password; }

	bool IsOpen() const { return !ArchivePath.empty(); }

private:
	// Writes a minimal store-only zip; entries are copied as-is rather than
	// deflated so the output is readable by every unzip implementation.
	static bool WriteArchive(const std::string& archivePath, const std::vector<std::string>& files);

	std::string ArchivePath;
	std::string Password;
	std::vector<std::string> Files;
};
