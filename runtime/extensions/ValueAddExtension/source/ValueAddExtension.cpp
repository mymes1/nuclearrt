#include "ValueAddExtension.h"

void ValueAddExtension::Initialize()
{
	values.clear();
}

void ValueAddExtension::AddValue(const CValue& key, const CValue& value)
{
	values[key.GetStringValue()] += value.GetIntValue();
}

void ValueAddExtension::SubtractValue(const CValue& key, const CValue& value)
{
	values[key.GetStringValue()] -= value.GetIntValue();
}

void ValueAddExtension::SetValue(const CValue& key, const CValue& value)
{
	values[key.GetStringValue()] = value.GetIntValue();
}

CValue ValueAddExtension::GetValue(const CValue& key) const
{
	auto found = values.find(key.GetStringValue());
	if (found == values.end())
		return CValue(0);

	return CValue(found->second);
}

void ValueAddExtension::DeleteValue(const CValue& key)
{
	values.erase(key.GetStringValue());
}

void ValueAddExtension::Clear()
{
	values.clear();
}
