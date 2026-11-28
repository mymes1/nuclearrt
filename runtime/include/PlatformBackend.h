#pragma once

#include <string>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>
#include <fstream>
#include "PakFile.h"
#include "lz4.h"

#if defined(PLATFORM_ANDROID)
#include <SDL3/SDL.h>
#endif

class PlatformBackend {
public:
	virtual void Initialize() {}
	virtual void Deinitialize() {}

	virtual std::string GetName() const { return ""; }

	virtual bool ShouldQuit() { return false; }

	virtual std::string GetPlatformName() { return "Unknown"; }
	virtual std::string GetAssetsDirectory() { return ""; }

	virtual std::string GetAppDrive() { return ""; }
	virtual std::string GetAppDirectory() { return ""; }
	virtual std::string GetAppPath() { return ""; }

	virtual unsigned int GetTicks() { return 0; }
	virtual float GetTimeDelta() { return 0.0f; }
	virtual void Delay(unsigned int ms) {}

	virtual void SetFullscreen(bool fullscreen) {}

	//Pak file stuff, maybe move to application class? - shish
	virtual bool PakFileEntryExists(std::string entry) { return pakFile.Exists(entry); }
	virtual std::vector<uint8_t> GetPakFileEntryData(std::string entry) { return pakFile.GetData(entry); }

	PakFile& GetPakFile() { return pakFile; }

	// Reads a file the game expects to exist next to the executable (an INI
	// file, a save, a data file shipped outside the pak, ...). On platforms
	// where there is no filesystem for the game data (Android) this falls back
	// to the packaged assets, and to the pak file for good measure.
	virtual bool ReadGameFile(const std::string& path, std::vector<uint8_t>& outData)
	{
#if defined(PLATFORM_ANDROID)
		// Android has no filesystem next to the game: everything ships inside
		// the APK, so try the pak file first (extensions can register loose
		// assets there during startup).
		if (pakFile.Exists(path))
		{
			outData = pakFile.GetData(path);
			if (!outData.empty())
				return true;
		}
#endif

#if defined(PLATFORM_ANDROID)
		// SDL's Android IO layer reads APK assets, so an asset that was not
		// registered in the pak is still readable by its plain name.
		SDL_IOStream* assetStream = SDL_IOFromFile(path.c_str(), "rb");
		if (assetStream != nullptr)
		{
			const Sint64 size = SDL_GetIOSize(assetStream);
			if (size > 0)
			{
				outData.resize(static_cast<std::size_t>(size));
				const std::size_t read = SDL_ReadIO(assetStream, outData.data(), outData.size());
				SDL_CloseIO(assetStream);
				return read == outData.size();
			}
			SDL_CloseIO(assetStream);
		}
#endif

		std::ifstream file(path, std::ios::binary | std::ios::ate);
		if (file)
		{
			const std::streamsize size = file.tellg();
			file.seekg(0, std::ios::beg);
			outData.resize(static_cast<std::size_t>(size));
			if (file.read(reinterpret_cast<char*>(outData.data()), size))
			{
				return true;
			}
		}

		return false;
	}

	std::vector<uint8_t> DecompressCollisionMask(const std::vector<uint8_t>& data)
	{
		if (data.size() < 8)
			return {};

		const uint8_t* ptr = data.data();

		uint16_t width, height;
		uint32_t uncompressedSize, compressedSize;

		std::memcpy(&width,            ptr, 2); ptr += 2;
		std::memcpy(&height,           ptr, 2); ptr += 2;
		std::memcpy(&uncompressedSize, ptr, 4); ptr += 4;
		//std::memcpy(&compressedSize,   ptr, 4); ptr += 4;

		compressedSize = static_cast<uint32_t>(data.size() - 8);

		if (width == 0 || height == 0 || compressedSize == 0 || uncompressedSize == 0)
			return {};

		if ((uint64_t)((width + 7) / 8) * height != uncompressedSize)
			return {};

		// don't load weirdly large masks
		if (uncompressedSize > (8 * 1024 * 1024))
			return {};

		std::vector<uint8_t> output(uncompressedSize);

		int result = LZ4_decompress_safe(
			reinterpret_cast<const char*>(ptr),
			reinterpret_cast<char*>(output.data()),
			(int)compressedSize,
			(int)uncompressedSize
		);

		if (result < 0 || (uint32_t)result != uncompressedSize)
			return {};

		return output;
	}

	const std::vector<uint8_t>* GetCollisionMaskData(unsigned int imageId) {
		auto it = collisionMaskCache.find(imageId);
		if (it != collisionMaskCache.end())
			return &it->second;
		std::vector<uint8_t> data = pakFile.GetData("images/masks/" + std::to_string(imageId) + ".bin");
		if (!data.empty())
		{
			std::vector<uint8_t> decompressed = DecompressCollisionMask(data);
			if (decompressed.empty())
				return nullptr;

			it = collisionMaskCache.emplace(imageId, std::move(decompressed)).first;
			return &it->second;
		}

		return nullptr;
	}

	virtual void Log(std::string text) {}
protected:
	PakFile pakFile;
	std::unordered_map<unsigned int, std::vector<uint8_t>> collisionMaskCache;
}; 