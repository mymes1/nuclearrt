#pragma once

#include <string>
#include <vector>
#include "CValue.h"

// Mirrors the Clickteam Array object (KcArray). The object stores either numbers
// or strings depending on its flags, and always keeps a "current index" that the
// one-dimensional actions and expressions operate on.
class ArrayData {
public:
    ArrayData(int dimensionX, int dimensionY, int dimensionZ, int flags);
    ~ArrayData();

    bool IsNumberArray() const { return (flags & 0x0001) != 0; }
    bool IsStringArray() const { return (flags & 0x0002) != 0; }
    bool IsIndexBase1() const { return (flags & 0x0004) != 0; }

    int GetFlags() const { return flags; }
    void SetFlags(int newFlags) { flags = newFlags; }

    int GetBaseOffset() const { return IsIndexBase1() ? 1 : 0; }

    void SetIndexA(const CValue& index) { currentIndexX = ClampIndex(index.GetIntValue() - GetBaseOffset(), dimensionX); }
    void SetIndexB(const CValue& index) { currentIndexY = ClampIndex(index.GetIntValue() - GetBaseOffset(), dimensionY); }
    void SetIndexC(const CValue& index) { currentIndexZ = ClampIndex(index.GetIntValue() - GetBaseOffset(), dimensionZ); }

    void AddIndexA(const CValue& amount = CValue(1)) { currentIndexX = ClampIndex(currentIndexX + amount.GetIntValue(), dimensionX); }
    void AddIndexB(const CValue& amount = CValue(1)) { currentIndexY = ClampIndex(currentIndexY + amount.GetIntValue(), dimensionY); }
    void AddIndexC(const CValue& amount = CValue(1)) { currentIndexZ = ClampIndex(currentIndexZ + amount.GetIntValue(), dimensionZ); }

    void Clear();
    void Expand(int newDimensionX, int newDimensionY, int newDimensionZ);

    // Resizes to exactly the given dimensions, keeping the overlapping data.
    void Resize(int newDimensionX, int newDimensionY, int newDimensionZ);

    void Save(const std::string& fileName);
    void Load(const std::string& fileName);

    void WriteValueAtIndex(const CValue& value) { WriteXYZ(CValue(currentIndexX + GetBaseOffset()), CValue(currentIndexY + GetBaseOffset()), CValue(currentIndexZ + GetBaseOffset()), value); }

    void WriteX(const CValue& x, const CValue& value) { WriteXYZ(x, CValue(currentIndexY + GetBaseOffset()), CValue(currentIndexZ + GetBaseOffset()), value); }
    void WriteXY(const CValue& x, const CValue& y, const CValue& value) { WriteXYZ(x, y, CValue(currentIndexZ + GetBaseOffset()), value); }
    void WriteXYZ(const CValue& x, const CValue& y, const CValue& z, const CValue& value);

    void SetValueAtXYZ(const CValue& x, const CValue& y, const CValue& z, const CValue& value) { WriteXYZ(x, y, z, value); }

    bool IsXAtEnd() { return currentIndexX >= dimensionX - 1; }
    bool IsYAtEnd() { return currentIndexY >= dimensionY - 1; }
    bool IsZAtEnd() { return currentIndexZ >= dimensionZ - 1; }

    int GetXIndex() { return currentIndexX + GetBaseOffset(); }
    int GetYIndex() { return currentIndexY + GetBaseOffset(); }
    int GetZIndex() { return currentIndexZ + GetBaseOffset(); }

    CValue GetValueAtIndex() { return GetValueAtXYZ(CValue(currentIndexX + GetBaseOffset()), CValue(currentIndexY + GetBaseOffset()), CValue(currentIndexZ + GetBaseOffset())); }

    CValue GetValueAtX(const CValue& x) { return GetValueAtXYZ(x, CValue(currentIndexY + GetBaseOffset()), CValue(currentIndexZ + GetBaseOffset())); }
    CValue GetValueAtXY(const CValue& x, const CValue& y) { return GetValueAtXYZ(x, y, CValue(currentIndexZ + GetBaseOffset())); }
    CValue GetValueAtXYZ(const CValue& x, const CValue& y, const CValue& z);

    // Returns every cell in index order, separated by `delimiter` (the
    // "get as string" / CSV style expression).
    std::string GetAsString(const std::string& delimiter = ",");

    CValue GetXDimension() { return CValue(dimensionX); }
    CValue GetYDimension() { return CValue(dimensionY); }
    CValue GetZDimension() { return CValue(dimensionZ); }

    // Total number of cells (used by the "size" expression).
    CValue GetSize() { return CValue(dimensionX * dimensionY * dimensionZ); }

    // Z index of the first / last cell, matching the "dimensions" helpers.
    CValue GetMinIndex() { return CValue(GetBaseOffset()); }
    CValue GetMaxIndexX() { return CValue(dimensionX - 1 + GetBaseOffset()); }
    CValue GetMaxIndexY() { return CValue(dimensionY - 1 + GetBaseOffset()); }
    CValue GetMaxIndexZ() { return CValue(dimensionZ - 1 + GetBaseOffset()); }

    std::string GetNormalizedPath(const std::string& path);

private:
    static int ClampIndex(int index, int dimension)
    {
        if (index < 0) return 0;
        if (index >= dimension) return dimension > 0 ? dimension - 1 : 0;
        return index;
    }

    std::size_t Offset(int x, int y, int z) const
    {
        return (static_cast<std::size_t>(x) * dimensionY * dimensionZ) + (static_cast<std::size_t>(y) * dimensionZ) + z;
    }

    int dimensionX;
    int dimensionY;
    int dimensionZ;
    int flags;

    int currentIndexX = 0;
    int currentIndexY = 0;
    int currentIndexZ = 0;

    std::vector<int> intData;
    std::vector<std::wstring> stringData;
};
