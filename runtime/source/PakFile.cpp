#include "PakFile.h"
#include <iostream>
#include <cstring>
#include <algorithm>
#include <cctype>

#if defined(PLATFORM_ANDROID)
#include <SDL3/SDL.h>
#endif

bool PakFile::Load(const std::string& directoryPath) {
	pakStreams.clear();
	entries.clear();

	const std::filesystem::path dir(directoryPath);
	std::vector<std::filesystem::path> pakPaths;
	std::error_code ec;
	if (std::filesystem::is_directory(dir, ec)) {
		for (const std::filesystem::directory_entry& ent :
			 std::filesystem::directory_iterator(dir, ec)) {
			if (ec)
				break;
			if (!ent.is_regular_file(ec))
				continue;
			const std::filesystem::path& p = ent.path();
			if (HasPakExtension(p))
				pakPaths.push_back(p);
		}
	}
	std::sort(pakPaths.begin(), pakPaths.end());

	bool loadedAnyPak = false;
	for (const std::filesystem::path& p : pakPaths) {
		if (AppendPak(p)) loadedAnyPak = true;
	}

#if defined(PLATFORM_ANDROID)
	// The APK has no directory to enumerate: the pak files live inside the
	// asset system instead, so fall back to (or extend with) those.
	if (LoadEmbedded()) loadedAnyPak = true;
#endif

	return loadedAnyPak;
}

bool PakFile::AppendPak(const std::filesystem::path& filepath) {
	pakStreams.emplace_back(filepath, std::ios::binary);
	std::ifstream& stream = pakStreams.back();
	if (!stream) {
		std::cerr << "Failed to open pak file: " << filepath.string() << std::endl;
		pakStreams.pop_back();
		return false;
	}

	// read header
	char magic[4];
	stream.read(magic, 4);
	if (memcmp(magic, "PACK", 4) != 0) {
		std::cerr << "Invalid pak file magic: " << std::string(magic, 4) << std::endl;
		pakStreams.pop_back();
		return false;
	}

	unsigned int dirOffset, dirSize;
	stream.read(reinterpret_cast<char*>(&dirOffset), 4);
	stream.read(reinterpret_cast<char*>(&dirSize), 4);

	stream.seekg(dirOffset);
	const std::size_t streamIndex = pakStreams.size() - 1;
	return ReadDirectory(streamIndex);
}

bool PakFile::ReadDirectory(std::size_t streamIndex) {
	std::ifstream& pakStream = pakStreams[streamIndex];

	while (pakStream.good() && !pakStream.eof()) {
		char filename[56];
		pakStream.read(filename, 56);

		if (pakStream.eof()) break;

		bool allZeros = true;
		for (int i = 0; i < 56; i++) {
			if (filename[i] != 0) {
				allZeros = false;
				break;
			}
		}
		if (allZeros) break;
		
		filename[55] = '\0';
		std::string name = std::string(filename);
		
		// trim null bytes
		const size_t nullPos = name.find('\0');
		if (nullPos != std::string::npos) {
			name = name.substr(0, nullPos);
		}
		
		if (name.empty()) break;

		unsigned int offset = 0;
		unsigned int size = 0;
		pakStream.read(reinterpret_cast<char*>(&offset), 4);
		pakStream.read(reinterpret_cast<char*>(&size), 4);

		PakEntry entry;
		entry.offset = offset;
		entry.size = size;
		entry.streamIndex = streamIndex;
		entries.try_emplace(name, entry);
	}
	
	return true;
}

bool PakFile::HasPakExtension(const std::filesystem::path& path) {
	std::string ext = path.extension().string();
	for (char& c : ext)
	{
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return ext == ".pak";
}

std::vector<uint8_t> PakFile::GetData(const std::string& filename) {
#if defined(PLATFORM_ANDROID)
	auto memIt = memoryEntries.find(filename);
	if (memIt != memoryEntries.end()) {
		const MemoryRange& range = memIt->second;
		if (range.streamIndex >= memoryStreams.size())
			return {};
		const std::vector<uint8_t>& stream = memoryStreams[range.streamIndex].data;
		if ((std::size_t)range.offset + range.size > stream.size())
			return {};
		return std::vector<uint8_t>(stream.begin() + range.offset, stream.begin() + range.offset + range.size);
	}
#endif

	auto it = entries.find(filename);
	if (it == entries.end()) {
		std::cerr << "File not found in PAK: " << filename << std::endl;
		return {};
	}

	const PakEntry& entry = it->second;
	if (entry.streamIndex >= pakStreams.size())
		return {};

	std::ifstream& stream = pakStreams[entry.streamIndex];
	stream.clear();
	stream.seekg(entry.offset);

	std::vector<uint8_t> data(entry.size);
	stream.read(reinterpret_cast<char*>(data.data()), entry.size);
	return data;
}

bool PakFile::Exists(const std::string& filename) {
#if defined(PLATFORM_ANDROID)
	if (memoryEntries.find(filename) != memoryEntries.end())
		return true;
#endif
	return entries.find(filename) != entries.end();
}

#if defined(PLATFORM_ANDROID)
static bool IsPakAssetName(const std::string& name) {
	std::string ext = std::filesystem::path(name).extension().string();
	for (char& c : ext)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return ext == ".pak";
}

bool PakFile::LoadFromMemory(const std::string& name, std::vector<uint8_t>&& data) {
	// pak files are merged; everything else is exposed verbatim so extensions
	// (which normally read loose files next to the executable) still work.
	if (IsPakAssetName(name))
		return AppendMemoryPak(name, std::move(data));

	const std::size_t streamIndex = memoryStreams.size();
	memoryStreams.push_back(MemoryPak { std::move(data) });
	std::string normalized = name;
	std::replace(normalized.begin(), normalized.end(), '\\', '/');
	memoryEntries[normalized] = MemoryRange { streamIndex, 0, (unsigned int)memoryStreams[streamIndex].data.size() };
	return true;
}

bool PakFile::AppendMemoryPak(const std::string& name, std::vector<uint8_t>&& data) {
	if (data.size() < 12 || memcmp(data.data(), "PACK", 4) != 0) {
		std::cerr << "Invalid pak file magic in asset: " << name << std::endl;
		return false;
	}

	const std::size_t streamIndex = memoryStreams.size();
	memoryStreams.push_back(MemoryPak { std::move(data) });
	return ReadMemoryDirectory(streamIndex);
}

bool PakFile::ReadMemoryDirectory(std::size_t streamIndex) {
	if (streamIndex >= memoryStreams.size())
		return false;

	const std::vector<uint8_t>& pakData = memoryStreams[streamIndex].data;
	if (pakData.size() < 12)
		return false;

	unsigned int dirOffset = 0;
	memcpy(&dirOffset, pakData.data() + 4, 4);
	if (dirOffset >= pakData.size())
		return false;

	std::size_t cursor = dirOffset;
	while (cursor + 64 <= pakData.size()) {
		const char* filename = reinterpret_cast<const char*>(pakData.data() + cursor);

		bool allZeros = true;
		for (int i = 0; i < 56; i++) {
			if (filename[i] != 0) {
				allZeros = false;
				break;
			}
		}
		if (allZeros) break;

		std::string entryName(filename, strnlen(filename, 56));
		if (entryName.empty()) break;

		unsigned int offset = 0;
		unsigned int size = 0;
		memcpy(&offset, pakData.data() + cursor + 56, 4);
		memcpy(&size, pakData.data() + cursor + 60, 4);

		if ((std::size_t)offset + size <= pakData.size()) {
			memoryEntries.try_emplace(entryName, MemoryRange { streamIndex, offset, size });
		}

		cursor += 64;
	}

	return true;
}

// SDL exposes the APK asset system through its IO abstraction, which works for
// both internal (assets/*.pak) and compressed assets on every Android version.
static std::vector<uint8_t> ReadAndroidAsset(const std::string& path) {
	SDL_IOStream* stream = SDL_IOFromFile(path.c_str(), "rb");
	if (!stream) {
		// assets are usually addressed without the ./ prefix SDL_GetBasePath returns
		if (path.rfind("./", 0) == 0) {
			stream = SDL_IOFromFile(path.c_str() + 2, "rb");
		}
		if (!stream) return {};
	}

	const Sint64 size = SDL_GetIOSize(stream);
	if (size <= 0) {
		SDL_CloseIO(stream);
		return {};
	}

	std::vector<uint8_t> data((std::size_t)size);
	const std::size_t read = SDL_ReadIO(stream, data.data(), data.size());
	SDL_CloseIO(stream);

	if (read != data.size()) {
		return {};
	}
	return data;
}

bool PakFile::LoadEmbedded() {
	// The exporter writes assets.list next to the pak files so new pak files can
	// be added without changing the runtime. Older exports do not have it, so
	// fall back to the names the exporter has always used.
	std::vector<std::string> pakNames;

	std::vector<uint8_t> manifest = ReadAndroidAsset("assets.list");
	if (!manifest.empty()) {
		std::string text(manifest.begin(), manifest.end());
		std::size_t start = 0;
		while (start < text.size()) {
			std::size_t end = text.find_first_of("\r\n", start);
			if (end == std::string::npos) end = text.size();
			std::string line = text.substr(start, end - start);
			start = end + 1;

			// trim whitespace
			line.erase(0, line.find_first_not_of(" \t"));
			const std::size_t last = line.find_last_not_of(" \t");
			line.erase(last == std::string::npos ? 0 : last + 1);
			if (line.empty()) continue;
			pakNames.push_back(line);
		}
	}

	if (pakNames.empty()) {
		pakNames = { "assets.pak", "shaders-gles300.pak", "shaders-gl330.pak" };
	}

	bool loadedAny = false;
	for (const std::string& pakName : pakNames) {
		std::vector<uint8_t> data = ReadAndroidAsset(pakName);
		if (data.empty()) continue;
		if (AppendMemoryPak(pakName, std::move(data))) loadedAny = true;
	}

	return loadedAny;
}
#endif
