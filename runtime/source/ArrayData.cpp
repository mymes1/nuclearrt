#include "ArrayData.h"

#include "BinaryTools/BinaryReader.h"
#include "BinaryTools/BinaryWriter.h"

#include <algorithm>
#include <cwchar>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>

namespace {
std::wstring ToWide(const std::string& narrow)
{
    if (narrow.empty())
        return {};

    const size_t sizeNeeded = std::mbstowcs(nullptr, narrow.c_str(), 0);
    if (sizeNeeded == static_cast<size_t>(-1))
        return std::wstring(narrow.begin(), narrow.end());

    std::wstring wide(sizeNeeded, L'\0');
    std::mbstowcs(wide.data(), narrow.c_str(), sizeNeeded);
    return wide;
}

std::string ToNarrow(const std::wstring& wide)
{
    if (wide.empty())
        return {};

    const size_t sizeNeeded = std::wcstombs(nullptr, wide.c_str(), 0);

    if (sizeNeeded == static_cast<size_t>(-1))
        return std::string(wide.begin(), wide.end());

    std::string narrow(sizeNeeded, '\0');

    std::wcstombs(narrow.data(), wide.c_str(), sizeNeeded);
    return narrow;
}

std::string NormalizeArrayPath(const std::string& path)
{
#if defined(PLATFORM_ANDROID) || defined(PLATFORM_IOS)
    // Mobile platforms have no writable folder next to the game: the platform
    // save directory is used instead (this is the same folder the INI objects
    // write to, so games that ship an array file next to their INI keep working).
    return path;
#elif defined(PLATFORM_WEB)
    return "/disk/" + path;
#else
    return path;
#endif
}
}

ArrayData::ArrayData(int newDimensionX, int newDimensionY, int newDimensionZ, int flags)
{
    dimensionX = std::max(1, newDimensionX);
    dimensionY = std::max(1, newDimensionY);
    dimensionZ = std::max(1, newDimensionZ);

    // A well formed array is either a number array or a string array.
    if ((flags & 0x0003) == 0) {
        flags |= 0x0001;
    }

    this->flags = flags;

    Clear();
}

ArrayData::~ArrayData() = default;

void ArrayData::Clear()
{
    if (IsNumberArray()) {
        intData.assign(static_cast<std::size_t>(dimensionX) * dimensionY * dimensionZ, 0);
        stringData.clear();
    } else if (IsStringArray()) {
        stringData.assign(static_cast<std::size_t>(dimensionX) * dimensionY * dimensionZ, L"");
        intData.clear();
    }

    currentIndexX = 0;
    currentIndexY = 0;
    currentIndexZ = 0;
}

void ArrayData::Expand(int newDimensionX, int newDimensionY, int newDimensionZ)
{
    int requestedDimensionX = std::max(1, newDimensionX);
    int requestedDimensionY = std::max(1, newDimensionY);
    int requestedDimensionZ = std::max(1, newDimensionZ);

    if (requestedDimensionX <= dimensionX && requestedDimensionY <= dimensionY && requestedDimensionZ <= dimensionZ) return;

    Resize(requestedDimensionX, requestedDimensionY, requestedDimensionZ);
}

void ArrayData::Resize(int newDimensionX, int newDimensionY, int newDimensionZ)
{
    const int requestedDimensionX = std::max(1, newDimensionX);
    const int requestedDimensionY = std::max(1, newDimensionY);
    const int requestedDimensionZ = std::max(1, newDimensionZ);

    if (IsNumberArray()) {
        std::vector<int> newData(static_cast<std::size_t>(requestedDimensionX) * requestedDimensionY * requestedDimensionZ, 0);

        const int copyX = std::min(dimensionX, requestedDimensionX);
        const int copyY = std::min(dimensionY, requestedDimensionY);
        const int copyZ = std::min(dimensionZ, requestedDimensionZ);

        for (int x = 0; x < copyX; ++x) {
            for (int y = 0; y < copyY; ++y) {
                for (int z = 0; z < copyZ; ++z) {
                    newData[(static_cast<std::size_t>(x) * requestedDimensionY * requestedDimensionZ) + (static_cast<std::size_t>(y) * requestedDimensionZ) + z] =
                        intData[(static_cast<std::size_t>(x) * dimensionY * dimensionZ) + (static_cast<std::size_t>(y) * dimensionZ) + z];
                }
            }
        }
        intData.swap(newData);
    }
    else if (IsStringArray()) {
        std::vector<std::wstring> newData(static_cast<std::size_t>(requestedDimensionX) * requestedDimensionY * requestedDimensionZ, L"");

        const int copyX = std::min(dimensionX, requestedDimensionX);
        const int copyY = std::min(dimensionY, requestedDimensionY);
        const int copyZ = std::min(dimensionZ, requestedDimensionZ);

        for (int x = 0; x < copyX; ++x) {
            for (int y = 0; y < copyY; ++y) {
                for (int z = 0; z < copyZ; ++z) {
                    newData[(static_cast<std::size_t>(x) * requestedDimensionY * requestedDimensionZ) + (static_cast<std::size_t>(y) * requestedDimensionZ) + z] =
                        std::move(stringData[(static_cast<std::size_t>(x) * dimensionY * dimensionZ) + (static_cast<std::size_t>(y) * dimensionZ) + z]);
                }
            }
        }
        stringData.swap(newData);
    }

    dimensionX = requestedDimensionX;
    dimensionY = requestedDimensionY;
    dimensionZ = requestedDimensionZ;

    currentIndexX = ClampIndex(currentIndexX, dimensionX);
    currentIndexY = ClampIndex(currentIndexY, dimensionY);
    currentIndexZ = ClampIndex(currentIndexZ, dimensionZ);
}

void ArrayData::WriteXYZ(const CValue& x, const CValue& y, const CValue& z, const CValue& value)
{
    int xInt = x.GetIntValue() - GetBaseOffset();
    int yInt = y.GetIntValue() - GetBaseOffset();
    int zInt = z.GetIntValue() - GetBaseOffset();

    // The Array object grows when a write goes past the current bounds, which is
    // how most Fusion games build arrays on the fly.
    if (xInt < 0 || yInt < 0 || zInt < 0)
        return;

    if (xInt >= dimensionX || yInt >= dimensionY || zInt >= dimensionZ)
        Expand(std::max(dimensionX, xInt + 1), std::max(dimensionY, yInt + 1), std::max(dimensionZ, zInt + 1));

    if (xInt >= dimensionX || yInt >= dimensionY || zInt >= dimensionZ)
        return;

    currentIndexX = xInt;
    currentIndexY = yInt;
    currentIndexZ = zInt;

    if (IsNumberArray()) {
        intData[Offset(xInt, yInt, zInt)] = value.GetIntValue();
    } else if (IsStringArray()) {
        stringData[Offset(xInt, yInt, zInt)] = ToWide(value.GetStringValue());
    }
}

CValue ArrayData::GetValueAtXYZ(const CValue& x, const CValue& y, const CValue& z)
{
    int xInt = x.GetIntValue() - GetBaseOffset();
    int yInt = y.GetIntValue() - GetBaseOffset();
    int zInt = z.GetIntValue() - GetBaseOffset();

    if (xInt < 0 || yInt < 0 || zInt < 0)
        return CValue(0);

    if (xInt >= dimensionX || yInt >= dimensionY || zInt >= dimensionZ)
        return CValue(0);

    if (IsNumberArray()) {
        return CValue(intData[Offset(xInt, yInt, zInt)]);
    } else if (IsStringArray()) {
        return CValue(ToNarrow(stringData[Offset(xInt, yInt, zInt)]));
    }

    return CValue(0);
}

std::string ArrayData::GetAsString(const std::string& delimiter)
{
    std::string result;

    for (int x = 0; x < dimensionX; ++x) {
        for (int y = 0; y < dimensionY; ++y) {
            for (int z = 0; z < dimensionZ; ++z) {
                if (!result.empty())
                    result += delimiter;

                if (IsNumberArray())
                    result += std::to_string(intData[Offset(x, y, z)]);
                else if (IsStringArray())
                    result += ToNarrow(stringData[Offset(x, y, z)]);
            }
        }
    }

    return result;
}

void ArrayData::Save(const std::string& fileName)
{
    BinaryWriter writer(GetNormalizedPath(fileName));

    writer.WriteNullTerminatedString("MFU ARRAY");
    writer.WriteUint16(2);
    writer.WriteUint16(0);
    writer.WriteUint32(dimensionX);
    writer.WriteUint32(dimensionY);
    writer.WriteUint32(dimensionZ);
    writer.WriteUint32(flags);

    if (IsNumberArray()) {
        for (int z = 0; z < dimensionZ; ++z) {
            for (int y = 0; y < dimensionY; ++y) {
                for (int x = 0; x < dimensionX; ++x) {
                    writer.WriteUint32(intData[Offset(x, y, z)]);
                }
            }
        }
    }
    else if (IsStringArray()) {
        for (int z = 0; z < dimensionZ; ++z) {
            for (int y = 0; y < dimensionY; ++y) {
                for (int x = 0; x < dimensionX; ++x) {
                    const std::wstring& value = stringData[Offset(x, y, z)];
                    writer.WriteUint32(static_cast<uint32_t>(value.length()));
                    writer.WriteFixedLengthStringWide(value);
                }
            }
        }
    }

    writer.Flush();
}

void ArrayData::Load(const std::string& fileName)
{
    std::string path = GetNormalizedPath(fileName);

    std::error_code ec;
    if (!std::filesystem::exists(path, ec) || ec)
    {
        return;
    }

    BinaryReader reader(path);

    std::string magic = reader.ReadNullTerminatedString();

    bool unicode = false;

    if (magic == "MFU ARRAY")
    {
        unicode = true;
    }
    else if (magic == "CNC ARRAY")
    {
        unicode = false;
    }
    else
    {
        return;
    }

    unsigned short version = reader.ReadUint16();
    unsigned short revision = reader.ReadUint16();

    if (version != 2 || revision != 0) return;

    int dimX = reader.ReadUint32();
    int dimY = reader.ReadUint32();
    int dimZ = reader.ReadUint32();
    int loadedFlags = reader.ReadUint32();

    if (dimX < 0 || dimY < 0 || dimZ < 0) return;

    flags = loadedFlags;

    if (IsNumberArray()) {
        intData.assign(static_cast<std::size_t>(dimX) * dimY * dimZ, 0);
        for (int z = 0; z < dimZ; ++z) {
            for (int y = 0; y < dimY; ++y) {
                for (int x = 0; x < dimX; ++x) {
                    intData[(static_cast<std::size_t>(x) * dimY * dimZ) + (static_cast<std::size_t>(y) * dimZ) + z] = static_cast<int>(reader.ReadUint32());
                }
            }
        }
    }
    else if (IsStringArray()) {
        stringData.assign(static_cast<std::size_t>(dimX) * dimY * dimZ, L"");
        for (int z = 0; z < dimZ; ++z) {
            for (int y = 0; y < dimY; ++y) {
                for (int x = 0; x < dimX; ++x) {
                    int length = static_cast<int>(reader.ReadUint32());

                    if (unicode)
                        stringData[(static_cast<std::size_t>(x) * dimY * dimZ) + (static_cast<std::size_t>(y) * dimZ) + z] = reader.ReadFixedLengthStringWide(length);
                    else
                        stringData[(static_cast<std::size_t>(x) * dimY * dimZ) + (static_cast<std::size_t>(y) * dimZ) + z] = ToWide(reader.ReadFixedLengthString(length));
                }
            }
        }
    }

    dimensionX = std::max(1, dimX);
    dimensionY = std::max(1, dimY);
    dimensionZ = std::max(1, dimZ);

    currentIndexX = 0;
    currentIndexY = 0;
    currentIndexZ = 0;
}

std::string ArrayData::GetNormalizedPath(const std::string& path)
{
    return NormalizeArrayPath(path);
}
