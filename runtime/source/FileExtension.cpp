#include "FileExtension.h"

#include <filesystem>

#include "SavePath.h"

void FileExtension::Initialize()
{
}

bool FileExtension::DeleteFile(const std::string& path)
{
	std::error_code ec;
	return std::filesystem::remove(SavePath::Resolve(path), ec) && !ec;
}

bool FileExtension::CreateDirectory(const std::string& path)
{
	std::error_code ec;
	std::filesystem::create_directories(SavePath::Resolve(path), ec);
	return !ec;
}

bool FileExtension::FileExists(const std::string& path)
{
	std::error_code ec;
	return std::filesystem::is_regular_file(SavePath::Resolve(path), ec);
}

bool FileExtension::DirectoryExists(const std::string& path)
{
	std::error_code ec;
	return std::filesystem::is_directory(SavePath::Resolve(path), ec);
}
