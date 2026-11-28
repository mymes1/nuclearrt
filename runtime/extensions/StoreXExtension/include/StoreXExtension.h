#pragma once

#include <string>
#include <vector>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// Store X: a fixed size array of integers that can be written to an INI file and
// read back. The game uses it for the level progress tables.
class StoreXExtension : public Extension {
public:
	StoreXExtension(unsigned int objectInfoHandle, int type, std::string name, int count)
		: Extension(objectInfoHandle, type, name), Count(count > 0 ? count : 0)
	{
		values.assign(this->Count, 0);
	}

	void Initialize() override;

	void SetNumber(const CValue& index, const CValue& value);
	CValue GetNumber(const CValue& index) const;

	void Clear() { values.assign(Count, 0); }

	bool SaveAll(const std::string& path);
	bool LoadAll(const std::string& path);

	int Count = 0;

private:
	// The object addresses its slots from 1 in the editor.
	int ResolveIndex(const CValue& index) const { return index.GetIntValue() - 1; }

	std::vector<int> values;
};
