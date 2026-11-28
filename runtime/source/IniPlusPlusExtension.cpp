#include "IniPlusPlusExtension.h"
#include "Application.h"
#include <memory>
#include <string>
#include <cstdlib>

std::unordered_map<std::string, INIInstance*> IniPlusPlusExtension::globalDataMap;

#if defined(PLATFORM_WINDOWS)
#include <windows.h>
#include <shlobj.h>
#include <KnownFolders.h>
#endif

void IniPlusPlusExtension::Initialize()
{
	if (GlobalData)
	{
		auto it = globalDataMap.find(GlobalDataKey);
		if (it != globalDataMap.end())
		{
			currentData = it->second;
		}
		else
		{
			currentData = new INIInstance();
			globalDataMap[GlobalDataKey] = currentData;
		}
	}

	if (DefaultFile) {
		std::filesystem::path defaultPath(DefaultFilePath);
		std::string filename = defaultPath.filename().string();
		std::string subDir = defaultPath.has_parent_path() ? defaultPath.parent_path().string() : std::string();

		std::filesystem::path saveDir = GetBaseSaveDirectory(BaseFolder, subDir);
		if (!saveDir.empty() && !std::filesystem::exists(saveDir) && CreateFolders) {
			std::filesystem::create_directories(saveDir);
		}

		currentData = new INIInstance();
		currentData->FilePath = (saveDir / filename).string();
		currentData->ReadOnly = ReadOnly;
		currentData->Encrypted = UseEncryption;
		currentData->Compressed = UseCompression;
		currentData->EncryptionKey = EncryptionKey;
		currentData->NewLineText = NewLine ? NewLineText : "\n";
		currentData->CaseSensitive = CaseSensitive;
		currentData->UndoBufferSize = UndoBufferSize;
		currentData->RedoBufferSize = RedoBufferSize;

		if (!InitialData.empty()) {
			currentData->ReadIniData(InitialData);
		}
		
		currentData->LoadIniFromPath(currentData->FilePath);
	}
}

void IniPlusPlusExtension::Update(float deltaTime)
{
	if (EnableAutoSave && currentData && currentData->dirty) {
		currentData->SaveINI();
	}
}

void IniPlusPlusExtension::SetCurrentGroup(CValue group)
{
	CurrentGroup = group.GetStringValue();
}

void IniPlusPlusExtension::SetCurrentGroupItemValue(CValue item, CValue type, CValue value)
{
	SetItemValue(CurrentGroup, item, type, value);
}

void IniPlusPlusExtension::SetCurrentGroupItemString(CValue item, CValue value)
{
	SetItemString(CurrentGroup, item, value);
}

void IniPlusPlusExtension::SetItemValue(CValue group, CValue item, CValue type, CValue value)
{
	if (!currentData) return;
	
	if (type == 0) // int
		currentData->SetValue(group.GetStringValue(), item.GetStringValue(), std::to_string(value.GetIntValue()));
	else if (type == 1) // double
		currentData->SetValue(group.GetStringValue(), item.GetStringValue(), std::to_string(value.GetDoubleValue()));
}

void IniPlusPlusExtension::SetItemString(CValue group, CValue item, CValue value)
{
	if (!currentData) return;
	
	currentData->SetValue(group.GetStringValue(), item.GetStringValue(), value.GetStringValue());
}

void IniPlusPlusExtension::DeleteCurrentGroup()
{
	DeleteGroup(CurrentGroup);
}

void IniPlusPlusExtension::DeleteGroup(CValue group)
{
	if (!currentData) return;
	currentData->DeleteGroup(group.GetStringValue());
}

void IniPlusPlusExtension::DeleteCurrentGroupItem(CValue item)
{
	DeleteGroupItem(CurrentGroup, item);
}

void IniPlusPlusExtension::DeleteGroupItem(CValue group, CValue item)
{
	if (!currentData) return;
	currentData->DeleteGroupItem(group.GetStringValue(), item.GetStringValue());
}

void IniPlusPlusExtension::ClearINI()
{
	if (!currentData) return;
	currentData->Clear();
}

void IniPlusPlusExtension::Save()
{
	if (currentData) currentData->SaveINI();
}

bool IniPlusPlusExtension::CurrentGroupExists() const
{
	return GroupExists(CurrentGroup);
}

bool IniPlusPlusExtension::GroupExists(CValue group) const
{
	if (!currentData) return false;
	return currentData->GroupExists(group.GetStringValue());
}

bool IniPlusPlusExtension::CurrentGroupItemExists(CValue item) const
{
	return GroupItemExists(CurrentGroup, item);
}

bool IniPlusPlusExtension::GroupItemExists(CValue group, CValue item) const
{
	if (!currentData) return false;
	return currentData->GroupItemExists(group.GetStringValue(), item.GetStringValue());
}

CValue IniPlusPlusExtension::GetCurrentGroupItemValue(CValue item, CValue defaultValue)
{
	return GetItemValue(CurrentGroup, item, CValue(defaultValue.GetIntValue()));
}

CValue IniPlusPlusExtension::GetCurrentGroupItemString(CValue item, CValue defaultValue)
{
	return GetItemString(CurrentGroup, item, CValue(defaultValue.GetStringValue()));
}

CValue IniPlusPlusExtension::GetItemValue(CValue group, CValue item, CValue defaultValue)
{
	if (!currentData) return defaultValue;

	std::string valueStr = currentData->GetValue(group.GetStringValue(), item.GetStringValue(), std::to_string(defaultValue.GetIntValue()));
	return CValue(std::stoi(valueStr));
}

CValue IniPlusPlusExtension::GetItemString(CValue group, CValue item, CValue defaultValue)
{
	if (!currentData) return defaultValue;

	return CValue(currentData->GetValue(group.GetStringValue(), item.GetStringValue(), defaultValue.GetStringValue()));
}


std::filesystem::path IniPlusPlusExtension::GetBaseSaveDirectory(int8_t baseFolder, const std::string &defaultFilePath)
{
#if defined (PLATFORM_WEB)
	return std::filesystem::path("/disk/") / defaultFilePath;
#else
	return std::filesystem::path(defaultFilePath);
#endif
}

// ---------------------------------------------------------------------------
// 1.5 additions
// ---------------------------------------------------------------------------

void IniPlusPlusExtension::SetCurrentGroupItemValueWithType(CValue type, CValue value)
{
	SetCurrentGroupItemValue(CValue(CurrentItem), type, value);
}

void IniPlusPlusExtension::SetCurrentItemValue(CValue type, CValue value)
{
	SetCurrentGroupItemValue(CValue(CurrentItem), type, value);
}

void IniPlusPlusExtension::RenameCurrentGroup(CValue newName)
{
	RenameGroup(CValue(CurrentGroup), newName);
}

void IniPlusPlusExtension::RenameGroup(CValue oldName, CValue newName)
{
	if (!currentData) return;
	const std::string oldGroup = oldName.GetStringValue();
	currentData->RenameGroup(oldGroup, newName.GetStringValue());

	if (CurrentGroup == oldGroup)
	{
		CurrentGroup = newName.GetStringValue();
	}
}

void IniPlusPlusExtension::CopyGroup(CValue source, CValue destination)
{
	if (!currentData) return;
	currentData->CopyGroup(source.GetStringValue(), destination.GetStringValue());
}

void IniPlusPlusExtension::RenameCurrentGroupItem(CValue oldItem, CValue newItem)
{
	RenameGroupItem(CValue(CurrentGroup), oldItem, newItem);
}

void IniPlusPlusExtension::RenameCurrentGroupItemTo(CValue newItem)
{
	RenameGroupItem(CValue(CurrentGroup), CValue(CurrentItem), newItem);
	CurrentItem = newItem.GetStringValue();
}

void IniPlusPlusExtension::RenameGroupItem(CValue group, CValue oldItem, CValue newItem)
{
	if (!currentData) return;
	currentData->RenameItem(group.GetStringValue(), oldItem.GetStringValue(), newItem.GetStringValue());
}

void IniPlusPlusExtension::CopyCurrentGroupItem(CValue sourceItem, CValue destinationItem)
{
	CopyGroupItem(CValue(CurrentGroup), sourceItem, destinationItem);
}

void IniPlusPlusExtension::CopyGroupItem(CValue group, CValue sourceItem, CValue destinationItem)
{
	if (!currentData) return;
	currentData->CopyItem(group.GetStringValue(), sourceItem.GetStringValue(),
		group.GetStringValue(), destinationItem.GetStringValue());
}

void IniPlusPlusExtension::MoveCurrentGroupItem(CValue sourceItem, CValue destinationItem)
{
	MoveGroupItem(CValue(CurrentGroup), sourceItem, destinationItem);
}

void IniPlusPlusExtension::MoveGroupItem(CValue group, CValue sourceItem, CValue destinationItem)
{
	if (!currentData) return;
	currentData->MoveItemToGroupAs(group.GetStringValue(), sourceItem.GetStringValue(),
		group.GetStringValue(), destinationItem.GetStringValue());
}

void IniPlusPlusExtension::MoveItemToCurrentGroup(CValue sourceGroup, CValue item)
{
	if (!currentData) return;
	currentData->MoveItemToGroup(sourceGroup.GetStringValue(), item.GetStringValue(), CurrentGroup);
}

void IniPlusPlusExtension::MoveItemToGroup(CValue sourceGroup, CValue item, CValue destinationGroup)
{
	if (!currentData) return;
	currentData->MoveItemToGroup(sourceGroup.GetStringValue(), item.GetStringValue(), destinationGroup.GetStringValue());
}

void IniPlusPlusExtension::MoveItemToCurrentGroupAs(CValue sourceGroup, CValue item, CValue newItem)
{
	if (!currentData) return;
	currentData->MoveItemToGroupAs(sourceGroup.GetStringValue(), item.GetStringValue(), CurrentGroup, newItem.GetStringValue());
}

void IniPlusPlusExtension::DeleteAllItemsInCurrentGroup()
{
	DeleteGroup(CValue(CurrentGroup));
}

void IniPlusPlusExtension::DeleteAllGroups()
{
	ClearINI();
}

void IniPlusPlusExtension::SaveCurrentGroup(CValue fileName)
{
	SaveGroup(CValue(CurrentGroup), fileName);
}

void IniPlusPlusExtension::LoadCurrentGroup(CValue fileName)
{
	LoadGroup(CValue(CurrentGroup), fileName);
}

void IniPlusPlusExtension::SaveGroup(CValue group, CValue fileName)
{
	if (!currentData) return;

	INIInstance file;
	file.LoadIniFromPath(fileName.GetStringValue());

	file.Clear();
	const std::string groupName = group.GetStringValue();
	const int itemCount = currentData->GetItemCount(groupName);
	for (int i = 0; i < itemCount; i++)
	{
		const std::string item = currentData->GetItemFromIndex(groupName, i);
		file.SetValue(groupName, item, currentData->GetValue(groupName, item));
	}
	file.SaveINI();
}

void IniPlusPlusExtension::LoadGroup(CValue group, CValue fileName)
{
	if (!currentData) return;

	INIInstance file;
	file.LoadIniFromPath(fileName.GetStringValue());

	const std::string groupName = group.GetStringValue();
	const int itemCount = file.GetItemCount(groupName);
	for (int i = 0; i < itemCount; i++)
	{
		const std::string item = file.GetItemFromIndex(groupName, i);
		currentData->SetValue(groupName, item, file.GetValue(groupName, item));
	}
	currentData->SaveINI();
}

void IniPlusPlusExtension::SaveObjectInCurrentGroup(ObjectInstance* object)
{
	if (!currentData || object == nullptr) return;

	const std::string prefix = object->Name + ".";
	currentData->SetValue(CurrentGroup, prefix + "x", std::to_string(object->GetX().GetIntValue()));
	currentData->SetValue(CurrentGroup, prefix + "y", std::to_string(object->GetY().GetIntValue()));
	currentData->SetValue(CurrentGroup, "pos." + object->Name, std::to_string(object->GetX().GetIntValue()) + "," + std::to_string(object->GetY().GetIntValue()));
}

void IniPlusPlusExtension::LoadObjectInCurrentGroup(ObjectInstance* object)
{
	if (!currentData || object == nullptr) return;

	const std::string prefix = object->Name + ".";
	const std::string x = currentData->GetValue(CurrentGroup, prefix + "x");
	const std::string y = currentData->GetValue(CurrentGroup, prefix + "y");

	if (!x.empty() && !y.empty())
	{
		object->SetX(CValue(std::stoi(x)));
		object->SetY(CValue(std::stoi(y)));
	}
}

void IniPlusPlusExtension::SaveObjectInGroup(CValue group, ObjectInstance* object)
{
	if (!currentData || object == nullptr) return;

	const std::string groupName = group.GetStringValue();
	const std::string prefix = object->Name + ".";
	currentData->SetValue(groupName, prefix + "x", std::to_string(object->GetX().GetIntValue()));
	currentData->SetValue(groupName, prefix + "y", std::to_string(object->GetY().GetIntValue()));
	currentData->SetValue(groupName, "pos." + object->Name, std::to_string(object->GetX().GetIntValue()) + "," + std::to_string(object->GetY().GetIntValue()));
}

void IniPlusPlusExtension::LoadObjectFromGroup(CValue group, ObjectInstance* object)
{
	if (!currentData || object == nullptr) return;

	const std::string groupName = group.GetStringValue();
	const std::string prefix = object->Name + ".";
	const std::string x = currentData->GetValue(groupName, prefix + "x");
	const std::string y = currentData->GetValue(groupName, prefix + "y");

	if (!x.empty() && !y.empty())
	{
		object->SetX(CValue(std::stoi(x)));
		object->SetY(CValue(std::stoi(y)));
	}
}

void IniPlusPlusExtension::SavePositionInGroup(CValue group, ObjectInstance* object)
{
	if (!currentData || object == nullptr) return;

	currentData->SetValue(group.GetStringValue(), "pos." + object->Name,
		std::to_string(object->GetX().GetIntValue()) + "," + std::to_string(object->GetY().GetIntValue()));
}

void IniPlusPlusExtension::LoadPositionFromGroup(CValue group, ObjectInstance* object)
{
	if (!currentData || object == nullptr) return;

	const std::string value = currentData->GetValue(group.GetStringValue(), "pos." + object->Name);
	if (value.empty()) return;

	const std::size_t comma = value.find(',');
	if (comma == std::string::npos) return;

	object->SetX(CValue(std::stoi(value.substr(0, comma))));
	object->SetY(CValue(std::stoi(value.substr(comma + 1))));
}

void IniPlusPlusExtension::SaveGlobalValues()
{
	if (!currentData) return;

	auto& values = Application::Instance().GetAppData()->GetGlobalValues();
	for (std::size_t i = 0; i < values.size(); i++)
	{
		currentData->SetValue(CurrentGroup, "global." + std::to_string(i + 1), std::to_string(values[i].GetIntValue()));
	}
}

void IniPlusPlusExtension::LoadGlobalValues()
{
	if (!currentData) return;

	auto& values = Application::Instance().GetAppData()->GetGlobalValues();
	for (std::size_t i = 0; i < values.size(); i++)
	{
		const std::string raw = currentData->GetValue(CurrentGroup, "global." + std::to_string(i + 1));
		if (raw.empty()) continue;

		Application::Instance().GetAppData()->SetGlobalValue(static_cast<int>(i), CValue(std::stoi(raw)));
	}
}

void IniPlusPlusExtension::SavePositionInCurrentGroup(ObjectInstance* object)
{
	if (!currentData || object == nullptr) return;

	currentData->SetValue(CurrentGroup, "pos." + object->Name,
		std::to_string(object->GetX().GetIntValue()) + "," + std::to_string(object->GetY().GetIntValue()));
}

void IniPlusPlusExtension::LoadPositionInCurrentGroup(ObjectInstance* object)
{
	if (!currentData || object == nullptr) return;

	const std::string value = currentData->GetValue(CurrentGroup, "pos." + object->Name);
	if (value.empty()) return;

	const std::size_t comma = value.find(',');
	if (comma == std::string::npos) return;

	object->SetX(CValue(std::stoi(value.substr(0, comma))));
	object->SetY(CValue(std::stoi(value.substr(comma + 1))));
}

// ---- conditions ----

bool IniPlusPlusExtension::CurrentGroupCompareItemValue(CValue item, CValue comparison, CValue value) const
{
	return GroupCompareItemValue(CValue(CurrentGroup), item, comparison, value);
}

bool IniPlusPlusExtension::GroupCompareItemValue(CValue group, CValue item, CValue comparison, CValue value) const
{
	if (!currentData) return false;

	const std::string raw = currentData->GetValue(group.GetStringValue(), item.GetStringValue());
	if (raw.empty()) return false;

	int intValue = 0;
	try { intValue = std::stoi(raw); }
	catch (...) { return false; }

	const int compareTo = value.GetIntValue();
	switch (comparison.GetIntValue())
	{
		case 0: return intValue == compareTo;
		case 1: return intValue != compareTo;
		case 2: return intValue > compareTo;
		case 3: return intValue >= compareTo;
		case 4: return intValue < compareTo;
		case 5: return intValue <= compareTo;
		default: return false;
	}
}

bool IniPlusPlusExtension::CurrentGroupEmpty() const
{
	return GroupEmpty(CValue(CurrentGroup));
}

bool IniPlusPlusExtension::GroupEmpty(CValue group) const
{
	if (!currentData) return true;
	return currentData->GetItemCount(group.GetStringValue()) == 0;
}

bool IniPlusPlusExtension::IsCurrentGroupItemEmpty(CValue item) const
{
	return IsGroupItemEmpty(CValue(CurrentGroup), item);
}

bool IniPlusPlusExtension::IsGroupItemEmpty(CValue group, CValue item) const
{
	if (!currentData) return true;
	return currentData->GetValue(group.GetStringValue(), item.GetStringValue()).empty();
}

// ---- expressions ----

CValue IniPlusPlusExtension::GetCurrentGroup() const
{
	return CValue(CurrentGroup);
}

CValue IniPlusPlusExtension::GetCurrentGroupAsString() const
{
	if (!currentData) return CValue("");

	std::string output;
	const int count = currentData->GetItemCount(CurrentGroup);
	for (int i = 0; i < count; i++)
	{
		const std::string item = currentData->GetItemFromIndex(CurrentGroup, i);
		output += item + "=" + currentData->GetValue(CurrentGroup, item);
		if (i + 1 < count) output += "\n";
	}
	return CValue(output);
}

CValue IniPlusPlusExtension::GetCurrentGroupItemCount() const
{
	return GetGroupItemCount(CValue(CurrentGroup));
}

CValue IniPlusPlusExtension::GetGroupItemCount(CValue group) const
{
	if (!currentData) return CValue(0);
	return CValue(currentData->GetItemCount(group.GetStringValue()));
}

CValue IniPlusPlusExtension::GetGroupCount() const
{
	if (!currentData) return CValue(0);
	return CValue(currentData->GetGroupCount());
}

CValue IniPlusPlusExtension::GetTotalItemCount() const
{
	if (!currentData) return CValue(0);
	return CValue(currentData->GetTotalItemCount());
}

CValue IniPlusPlusExtension::GetCurrentGroupItemNameFromID(CValue id) const
{
	return GetItemNameFromID(CValue(CurrentGroup), id);
}

CValue IniPlusPlusExtension::GetCurrentGroupValueFromID(CValue id) const
{
	if (!currentData) return CValue(0);

	const std::string item = currentData->GetItemFromIndex(CurrentGroup, id.GetIntValue() - (Index1Based ? 1 : 0));
	if (item.empty()) return CValue(0);
	return CValue(std::stoi(currentData->GetValue(CurrentGroup, item, "0")));
}

CValue IniPlusPlusExtension::GetCurrentGroupStringFromID(CValue id) const
{
	if (!currentData) return CValue("");

	const std::string item = currentData->GetItemFromIndex(CurrentGroup, id.GetIntValue() - (Index1Based ? 1 : 0));
	if (item.empty()) return CValue("");
	return CValue(currentData->GetValue(CurrentGroup, item));
}

CValue IniPlusPlusExtension::GetItemNameFromID(CValue group, CValue id) const
{
	if (!currentData) return CValue("");

	return CValue(currentData->GetItemFromIndex(group.GetStringValue(), id.GetIntValue() - (Index1Based ? 1 : 0)));
}

CValue IniPlusPlusExtension::GetGroupFromID(CValue id) const
{
	if (!currentData) return CValue("");

	return CValue(currentData->GetGroupFromIndex(id.GetIntValue() - (Index1Based ? 1 : 0)));
}

CValue IniPlusPlusExtension::GetGroupStringFromID(CValue id) const
{
	const std::string group = GetGroupFromID(id).GetStringValue();
	if (group.empty()) return CValue("");

	const std::string item = currentData->GetItemFromIndex(group, 0);
	if (item.empty()) return CValue("");
	return CValue(currentData->GetValue(group, item));
}

CValue IniPlusPlusExtension::GetGroupValueFromID(CValue id) const
{
	const std::string group = GetGroupFromID(id).GetStringValue();
	if (group.empty()) return CValue(0);

	const std::string item = currentData->GetItemFromIndex(group, 0);
	if (item.empty()) return CValue(0);
	return CValue(std::stoi(currentData->GetValue(group, item, "0")));
}

CValue IniPlusPlusExtension::GetIniAsStringExpr()
{
	if (!currentData) return CValue("");
	return CValue(currentData->GetIniAsString());
}

CValue IniPlusPlusExtension::GetIniAsCSVExpr()
{
	if (!currentData) return CValue("");
	return CValue(currentData->GetIniAsCSV());
}

CValue IniPlusPlusExtension::GetCurrentFilePath() const
{
	if (!currentData) return CValue("");
	return CValue(currentData->FilePath);
}

CValue IniPlusPlusExtension::GetEscapedString(CValue value) const
{
	std::string text = value.GetStringValue();
	std::string result;
	result.reserve(text.size());

	for (char c : text)
	{
		switch (c)
		{
			case '\n': result += "\\n"; break;
			case '\r': result += "\\r"; break;
			case '\t': result += "\\t"; break;
			case '\\': result += "\\\\"; break;
			default: result += c; break;
		}
	}

	return CValue(result);
}

CValue IniPlusPlusExtension::GetUnescapedString(CValue value) const
{
	std::string text = value.GetStringValue();
	std::string result;
	result.reserve(text.size());

	for (std::size_t i = 0; i < text.size(); i++)
	{
		if (text[i] == '\\' && i + 1 < text.size())
		{
			switch (text[i + 1])
			{
				case 'n': result += '\n'; i++; continue;
				case 'r': result += '\r'; i++; continue;
				case 't': result += '\t'; i++; continue;
				case '\\': result += '\\'; i++; continue;
				default: break;
			}
		}
		result += text[i];
	}

	return CValue(result);
}

CValue IniPlusPlusExtension::GetHashedString(CValue value) const
{
	// Simple, stable hash: the ASCII code of every character shifted like
	// Fusion's own string hash so the value is deterministic across runs.
	const std::string text = value.GetStringValue();
	uint32_t hash = 2166136261u;
	for (unsigned char c : text)
	{
		hash ^= c;
		hash *= 16777619u;
	}
	return CValue(static_cast<int>(hash & 0x7FFFFFFF));
}

int IniPlusPlusExtension::FindGroupIndex(const std::string& group) const
{
	if (!currentData) return -1;

	const auto groups = currentData->GetGroupNames();
	for (std::size_t i = 0; i < groups.size(); i++)
	{
		if (groups[i] == group) return static_cast<int>(i);
	}
	return -1;
}
