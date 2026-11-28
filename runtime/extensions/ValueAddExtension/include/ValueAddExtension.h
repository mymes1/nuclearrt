#pragma once

#include <map>
#include <string>

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include "CValue.h"

// Value-Add Object: a named value store. Games use it to keep counters that
// belong to an object but are not one of its alterable values.
class ValueAddExtension : public Extension {
public:
	ValueAddExtension(unsigned int objectInfoHandle, int type, std::string name)
		: Extension(objectInfoHandle, type, name) {}

	void Initialize() override;

	void AddValue(const CValue& key, const CValue& value);
	void SubtractValue(const CValue& key, const CValue& value);
	void SetValue(const CValue& key, const CValue& value);
	CValue GetValue(const CValue& key) const;

	void DeleteValue(const CValue& key);
	void Clear();

	int GetValueCount() const { return static_cast<int>(values.size()); }

private:
	std::map<std::string, int> values;
};
