#include "AssArrayExtension.h"

#include <filesystem>
#include <fstream>
#include <sstream>

#include "SavePath.h"

void AssArrayExtension::Initialize()
{
	values.clear();
}

void AssArrayExtension::SetValue(const CValue& key, const CValue& value)
{
	if (key.GetStringValue().empty())
		return;

	switch (value.GetType())
	{
		case 0: // integer
		case 1: // float
			values[key.GetStringValue()] = std::to_string(value.GetIntValue());
			break;
		default:
			values[key.GetStringValue()] = value.GetStringValue();
			break;
	}
}

void AssArrayExtension::SetString(const CValue& key, const CValue& value)
{
	if (key.GetStringValue().empty())
		return;

	values[key.GetStringValue()] = value.GetStringValue();
}

CValue AssArrayExtension::GetValue(const CValue& key) const
{
	auto found = values.find(key.GetStringValue());
	if (found == values.end())
		return CValue(0);

	// Stored as text so that numbers that were written as strings still read
	// back as numbers when the game asks for a value.
	try
	{
		return CValue(std::stoi(found->second));
	}
	catch (const std::exception&)
	{
		return CValue(0);
	}
}

CValue AssArrayExtension::GetString(const CValue& key) const
{
	auto found = values.find(key.GetStringValue());
	if (found == values.end())
		return CValue("");

	return CValue(found->second);
}

bool AssArrayExtension::HasKey(const CValue& key) const
{
	return values.find(key.GetStringValue()) != values.end();
}

void AssArrayExtension::DeleteKey(const CValue& key)
{
	values.erase(key.GetStringValue());
}

void AssArrayExtension::Clear()
{
	values.clear();
}

void AssArrayExtension::SaveToIni(const std::string& path)
{
	mINI::INIStructure ini;

	// A single group keeps the file readable and matches how the original
	// object writes its keys: [Array] key=value
	for (const auto& [key, value] : values)
	{
		ini["Array"][key] = value;
	}

	mINI::INIFile file(SavePath::Resolve(path).string());
	file.write(ini);
}

void AssArrayExtension::LoadFromIni(const std::string& path)
{
	mINI::INIStructure ini;
	mINI::INIFile file(SavePath::Resolve(path).string());

	if (!file.read(ini))
		return;

	values.clear();

	if (!ini.has("Array"))
		return;

	for (const auto& [key, value] : ini.get("Array"))
	{
		values[key] = value;
	}
}
