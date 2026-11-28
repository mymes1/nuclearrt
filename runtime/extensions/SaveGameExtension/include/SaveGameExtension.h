#pragma once

#include <map>
#include <string>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// Save Game Object: records the values and positions of objects so the game can
// return to the same state, and writes them to disk with a slot name.
class SaveGameExtension : public Extension {
public:
	SaveGameExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}

	void Initialize() override;

	void SaveValue(const CValue& key, const CValue& value);
	CValue GetValue(const CValue& key) const;
	void DeleteValue(const CValue& key);

	void Clear();

	bool SaveToFile(const std::string& slot);
	bool LoadFromFile(const std::string& slot);
	bool HasSave(const std::string& slot) const;
	bool DeleteSave(const std::string& slot) const;

	int GetValueCount() const { return static_cast<int>(values.size()); }

private:
	static std::string SaveFileName(const std::string& slot);

	std::map<std::string, std::string> values;
};
