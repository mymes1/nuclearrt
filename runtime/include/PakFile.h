#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <fstream>
#include <cstdint>
#include <filesystem>

struct PakEntry {
    unsigned int offset;
    unsigned int size;
    std::size_t streamIndex;
};

class PakFile {
public:
    bool Load(const std::string& directoryPath);
    std::vector<uint8_t> GetData(const std::string& filename);
    bool Exists(const std::string& filename);
private:
    bool AppendPak(const std::filesystem::path& filepath);
    bool ReadDirectory(std::size_t streamIndex);
    bool HasPakExtension(const std::filesystem::path& filepath);

    std::vector<std::ifstream> pakStreams;
    std::unordered_map<std::string, PakEntry> entries;

#if defined(PLATFORM_ANDROID)
public:
    // Android packages the pak files inside the APK, where there is no
    // filesystem to seek in. These entry points let the platform backend feed
    // the pak files in from the asset system instead of using directoryPath.
    bool LoadFromMemory(const std::string& name, std::vector<uint8_t>&& data);
    bool LoadEmbedded();
private:
    struct MemoryPak {
        std::vector<uint8_t> data;
    };

    bool AppendMemoryPak(const std::string& name, std::vector<uint8_t>&& data);
    bool ReadMemoryDirectory(std::size_t streamIndex);

    std::vector<MemoryPak> memoryStreams;

    struct MemoryRange {
        std::size_t streamIndex;
        unsigned int offset;
        unsigned int size;
    };

    std::unordered_map<std::string, MemoryRange> memoryEntries;
#endif
};
