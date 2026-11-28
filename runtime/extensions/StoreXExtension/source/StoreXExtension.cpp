#include "StoreXExtension.h"

#include "SavePath.h"
#include "mini/ini.h"

void StoreXExtension::Initialize()
{
	values.assign(Count, 0);
}

void StoreXExtension::SetNumber(const CValue& index, const CValue& value)
{
	int slot = ResolveIndex(index);
	if (slot < 0 || slot >= static_cast<int>(values.size()))
		return;

	values[slot] = value.GetIntValue();
}

CValue StoreXExtension::GetNumber(const CValue& index) const
{
	int slot = ResolveIndex(index);
	if (slot < 0 || slot >= static_cast<int>(values.size()))
		return CValue(0);

	return CValue(values[slot]);
}

bool StoreXExtension::SaveAll(const std::string& path)
{
	mINI::INIStructure ini;

	for (size_t i = 0; i < values.size(); i++)
		ini["Values"][std::to_string(i + 1)] = std::to_string(values[i]);

	mINI::INIFile file(SavePath::Resolve(path).string());
	return file.write(ini);
}

bool StoreXExtension::LoadAll(const std::string& path)
{
	mINI::INIStructure ini;
	mINI::INIFile file(SavePath::Resolve(path).string());

	if (!file.read(ini))
		return false;

	if (!ini.has("Values"))
		return false;

	values.assign(Count, 0);

	for (const auto& [key, value] : ini.get("Values"))
	{
		try
		{
			int slot = std::stoi(key) - 1;
			if (slot >= 0 && slot < static_cast<int>(values.size()))
				values[slot] = std::stoi(value);
		}
		catch (const std::exception&)
		{
			// Ignore malformed entries rather than failing the whole load.
		}
	}

	return true;
}
