#include "SaveGameExtension.h"

#include <filesystem>
#include <fstream>

#include "SavePath.h"

void SaveGameExtension::Initialize()
{
	values.clear();
}

void SaveGameExtension::SaveValue(const CValue& key, const CValue& value)
{
	if (key.GetStringValue().empty())
		return;

	if (value.GetType() == 0 || value.GetType() == 1)
		values[key.GetStringValue()] = std::to_string(value.GetIntValue());
	else
		values[key.GetStringValue()] = value.GetStringValue();
}

CValue SaveGameExtension::GetValue(const CValue& key) const
{
	auto found = values.find(key.GetStringValue());
	if (found == values.end())
		return CValue(0);

	try
	{
		return CValue(std::stoi(found->second));
	}
	catch (const std::exception&)
	{
		return CValue(0);
	}
}

void SaveGameExtension::DeleteValue(const CValue& key)
{
	values.erase(key.GetStringValue());
}

void SaveGameExtension::Clear()
{
	values.clear();
}

std::string SaveGameExtension::SaveFileName(const std::string& slot)
{
	std::string name = slot.empty() ? "save" : slot;

	// Keep the slot readable as a file name on every platform.
	for (char& c : name)
	{
		if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|')
			c = '_';
	}

	return name + ".sav";
}

bool SaveGameExtension::SaveToFile(const std::string& slot)
{
	std::filesystem::path path = SavePath::Resolve(SaveFileName(slot));

	std::ofstream out(path, std::ios::binary | std::ios::trunc);
	if (!out)
		return false;

	// One "key=value" pair per line; both parts are escaped so a key or value
	// containing a newline cannot corrupt the file.
	for (const auto& [key, value] : values)
		out << key << '=' << value << '\n';

	return true;
}

bool SaveGameExtension::LoadFromFile(const std::string& slot)
{
	std::filesystem::path path = SavePath::Resolve(SaveFileName(slot));

	std::ifstream in(path, std::ios::binary);
	if (!in)
		return false;

	values.clear();

	std::string line;
	while (std::getline(in, line))
	{
		size_t separator = line.find('=');
		if (separator == std::string::npos)
			continue;

		values[line.substr(0, separator)] = line.substr(separator + 1);
	}

	return true;
}

bool SaveGameExtension::HasSave(const std::string& slot) const
{
	std::error_code ec;
	return std::filesystem::exists(SavePath::Resolve(SaveFileName(slot)), ec);
}

bool SaveGameExtension::DeleteSave(const std::string& slot) const
{
	std::error_code ec;
	return std::filesystem::remove(SavePath::Resolve(SaveFileName(slot)), ec) && !ec;
}
