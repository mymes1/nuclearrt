#include "ZipExtension.h"

#include <filesystem>
#include <fstream>
#include <cstdint>
#include <cstring>

#include "SavePath.h"

namespace
{
	// The runtime has no zlib dependency, so archives are written in the "store"
	// method: entries are copied verbatim. Every zip reader supports this, and
	// the game only builds archives to hand back to itself.
	struct ZipEntry
	{
		std::string Name;
		std::vector<uint8_t> Data;
		uint32_t Crc = 0;
	};

	uint32_t Crc32(const uint8_t* data, size_t length)
	{
		static uint32_t table[256];
		static bool initialized = false;

		if (!initialized)
		{
			for (uint32_t i = 0; i < 256; i++)
			{
				uint32_t value = i;
				for (int bit = 0; bit < 8; bit++)
					value = (value & 1) ? (0xEDB88320u ^ (value >> 1)) : (value >> 1);
				table[i] = value;
			}
			initialized = true;
		}

		uint32_t crc = 0xFFFFFFFFu;
		for (size_t i = 0; i < length; i++)
			crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);

		return crc ^ 0xFFFFFFFFu;
	}

	void WriteU16(std::ofstream& out, uint16_t value)
	{
		out.write(reinterpret_cast<const char*>(&value), 2);
	}

	void WriteU32(std::ofstream& out, uint32_t value)
	{
		out.write(reinterpret_cast<const char*>(&value), 4);
	}

	bool ReadWholeFile(const std::string& path, std::vector<uint8_t>& data)
	{
		std::ifstream in(path, std::ios::binary);
		if (!in)
			return false;

		data.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
		return true;
	}
}

void ZipExtension::Initialize()
{
	ArchivePath.clear();
	Files.clear();
}

bool ZipExtension::OpenZip(const std::string& path)
{
	ArchivePath = SavePath::Resolve(path).string();
	Files.clear();
	return true;
}

bool ZipExtension::AddFile(const std::string& path)
{
	if (ArchivePath.empty())
		return false;

	Files.push_back(SavePath::Resolve(path).string());
	return true;
}

bool ZipExtension::CloseZip()
{
	if (ArchivePath.empty())
		return false;

	bool result = WriteArchive(ArchivePath, Files);

	ArchivePath.clear();
	Files.clear();

	return result;
}

bool ZipExtension::WriteArchive(const std::string& archivePath, const std::vector<std::string>& files)
{
	std::vector<ZipEntry> entries;

	for (const std::string& file : files)
	{
		ZipEntry entry;
		if (!ReadWholeFile(file, entry.Data))
			continue;

		entry.Name = std::filesystem::path(file).filename().string();
		entry.Crc = Crc32(entry.Data.data(), entry.Data.size());
		entries.push_back(std::move(entry));
	}

	std::error_code ec;
	std::filesystem::path archiveFile(archivePath);
	if (archiveFile.has_parent_path() && !std::filesystem::exists(archiveFile.parent_path(), ec))
		std::filesystem::create_directories(archiveFile.parent_path(), ec);

	std::ofstream out(archivePath, std::ios::binary);
	if (!out)
		return false;

	struct CentralEntry
	{
		std::string Name;
		uint32_t Offset;
		uint32_t Crc;
		uint32_t Size;
	};

	std::vector<CentralEntry> central;

	for (const ZipEntry& entry : entries)
	{
		CentralEntry record;
		record.Name = entry.Name;
		record.Offset = static_cast<uint32_t>(out.tellp());
		record.Crc = entry.Crc;
		record.Size = static_cast<uint32_t>(entry.Data.size());

		WriteU32(out, 0x04034b50);              // local file header
		WriteU16(out, 20);                      // version needed
		WriteU16(out, 0);                       // flags
		WriteU16(out, 0);                       // method: store
		WriteU16(out, 0);                       // mod time
		WriteU16(out, 0);                       // mod date
		WriteU32(out, entry.Crc);
		WriteU32(out, record.Size);             // compressed size
		WriteU32(out, record.Size);             // uncompressed size
		WriteU16(out, static_cast<uint16_t>(entry.Name.size()));
		WriteU16(out, 0);                       // extra field length

		out.write(entry.Name.data(), entry.Name.size());
		out.write(reinterpret_cast<const char*>(entry.Data.data()), entry.Data.size());

		central.push_back(std::move(record));
	}

	uint32_t centralStart = static_cast<uint32_t>(out.tellp());

	for (const CentralEntry& record : central)
	{
		WriteU32(out, 0x02014b50);              // central directory header
		WriteU16(out, 20);                      // version made by
		WriteU16(out, 20);                      // version needed
		WriteU16(out, 0);                       // flags
		WriteU16(out, 0);                       // method: store
		WriteU16(out, 0);                       // mod time
		WriteU16(out, 0);                       // mod date
		WriteU32(out, record.Crc);
		WriteU32(out, record.Size);
		WriteU32(out, record.Size);
		WriteU16(out, static_cast<uint16_t>(record.Name.size()));
		WriteU16(out, 0);                       // extra field length
		WriteU16(out, 0);                       // comment length
		WriteU16(out, 0);                       // disk number
		WriteU16(out, 0);                       // internal attributes
		WriteU32(out, 0);                       // external attributes
		WriteU32(out, record.Offset);

		out.write(record.Name.data(), record.Name.size());
	}

	uint32_t centralSize = static_cast<uint32_t>(out.tellp()) - centralStart;

	WriteU32(out, 0x06054b50);                  // end of central directory
	WriteU16(out, 0);
	WriteU16(out, 0);
	WriteU16(out, static_cast<uint16_t>(central.size()));
	WriteU16(out, static_cast<uint16_t>(central.size()));
	WriteU32(out, centralSize);
	WriteU32(out, centralStart);
	WriteU16(out, 0);

	return true;
}

bool ZipExtension::UnzipTo(const std::string& destination)
{
	if (ArchivePath.empty())
		return false;

	std::vector<uint8_t> archive;
	if (!ReadWholeFile(ArchivePath, archive))
		return false;

	std::filesystem::path target = SavePath::Resolve(destination);
	std::error_code ec;
	std::filesystem::create_directories(target, ec);

	size_t offset = 0;
	bool extractedAny = false;

	// Walk the local file headers in order. The central directory is not needed
	// for a store-only archive.
	while (offset + 30 <= archive.size())
	{
		if (archive[offset] != 'P' || archive[offset + 1] != 'K' || archive[offset + 2] != 0x03 || archive[offset + 3] != 0x04)
			break;

		uint32_t compressedSize = 0;
		uint32_t uncompressedSize = 0;
		uint16_t method = 0;
		uint16_t nameLength = 0;
		uint16_t extraLength = 0;

		std::memcpy(&method, &archive[offset + 8], 2);
		std::memcpy(&compressedSize, &archive[offset + 18], 4);
		std::memcpy(&uncompressedSize, &archive[offset + 22], 4);
		std::memcpy(&nameLength, &archive[offset + 26], 2);
		std::memcpy(&extraLength, &archive[offset + 28], 2);

		size_t nameStart = offset + 30;
		if (nameStart + nameLength > archive.size())
			break;

		std::string name(reinterpret_cast<const char*>(&archive[nameStart]), nameLength);
		size_t dataStart = nameStart + nameLength + extraLength;
		if (dataStart + compressedSize > archive.size())
			break;

		// Only stored entries can be expanded without a decompressor.
		if (method == 0 && !name.empty() && name.back() != '/')
		{
			std::filesystem::path outPath = target / name;
			std::filesystem::create_directories(outPath.parent_path(), ec);

			std::ofstream out(outPath, std::ios::binary);
			if (out)
			{
				out.write(reinterpret_cast<const char*>(&archive[dataStart]), compressedSize);
				extractedAny = true;
			}
		}

		offset = dataStart + compressedSize;
	}

	return extractedAny;
}
