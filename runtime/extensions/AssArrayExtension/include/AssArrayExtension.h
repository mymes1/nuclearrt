#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"
#include "mini/ini.h"

// The AssArray object is a named array: every slot is addressed by a string key
// instead of numeric coordinates. It can be saved to and loaded from an INI
// file, which is how most games persist it.
class AssArrayExtension : public Extension {
public:
	AssArrayExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}

	void Initialize() override;

	// Keys are plain strings, values are stored as text so both numbers and
	// strings round-trip through the INI file unchanged.
	void SetValue(const CValue& key, const CValue& value);
	void SetString(const CValue& key, const CValue& value);
	CValue GetValue(const CValue& key) const;
	CValue GetString(const CValue& key) const;

	bool HasKey(const CValue& key) const;
	void DeleteKey(const CValue& key);

	void Clear();

	void SaveToIni(const std::string& path);
	void LoadFromIni(const std::string& path);

	int GetKeyCount() const { return static_cast<int>(values.size()); }

private:
	std::unordered_map<std::string, std::string> values;
};
