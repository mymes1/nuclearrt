#pragma once

#include "Application.h"
#include "Extension.h"
#include "ObjectInstance.h"
#include <string>
#include <filesystem>
#include <sstream>
#include "mini/ini.h"

class INIInstance
{
public:
	bool dirty = false;
	bool ReadOnly = false;
	bool Encrypted = false;
	bool Compressed = false;
	bool CaseSensitive = false;
	bool UseQuotes = false;

	std::string EncryptionKey = "";
	std::string NewLineText = "\n";

	int UndoBufferSize;
	int RedoBufferSize;

	std::string FilePath;

private:
	std::unique_ptr<mINI::INIFile> iniFile;
	mINI::INIStructure ini;

public:

	void ReadIniData(std::string fileData) {
		ini.clear();

		//mini doesn't have a built-in function to read from a string

		if (fileData.empty()) {
			dirty = false;
			return;
		}

		if (fileData.size() >= 3 &&
			static_cast<unsigned char>(fileData[0]) == 0xEF &&
			static_cast<unsigned char>(fileData[1]) == 0xBB &&
			static_cast<unsigned char>(fileData[2]) == 0xBF)
		{
			fileData.erase(0, 3);
		}

		std::string section;
		bool inSection = false;
		mINI::INIParser::T_ParseValues parseData;
		std::istringstream input(fileData);
		std::string line;

		while (std::getline(input, line))
		{
			if (!line.empty() && line.back() == '\r') {
				line.pop_back();
			}

			auto parseResult = mINI::INIParser::parseLine(line, parseData);
			if (parseResult == mINI::INIParser::PDataType::PDATA_SECTION)
			{
				inSection = true;
				section = parseData.first;
				ini[section];
			}
			else if (inSection && parseResult == mINI::INIParser::PDataType::PDATA_KEYVALUE)
			{
				ini[section][parseData.first] = parseData.second;
			}
		}

		dirty = false;
	}

	void LoadIniFromPath(std::string filePath)
	{
		FilePath = std::move(filePath);
		iniFile = std::make_unique<mINI::INIFile>(FilePath);
		ini.clear();
		if (iniFile) {
			iniFile->read(ini);
		}
		dirty = false;
	}

	void SaveINI()
	{
		if (iniFile && !ReadOnly && FilePath != "") {
			iniFile->write(ini);
			dirty = false;
		}
	}

	bool GroupExists(const std::string& group) const
	{
		return ini.has(group);
	}

	bool GroupItemExists(const std::string& group, const std::string& item) const
	{
		return ini.has(group) && ini.get(group).has(item);
	}

	std::string GetValue(const std::string& group, const std::string& item, const std::string& defaultValue = "")
	{
		if (ini.has(group) && ini[group].has(item)) {
			return ini[group][item];
		}
		return defaultValue;
	}

	void SetValue(const std::string& group, const std::string& item, const std::string& value)
	{
		if (ReadOnly) return;

		ini[group][item] = value;
		dirty = true;
	}

	void DeleteGroup(const std::string& group)
	{
		if (ReadOnly) return;

		if (ini.has(group))
		{
			ini.remove(group);
			dirty = true;
		}
	}

	void DeleteGroupItem(const std::string& group, const std::string& item)
	{
		if (ReadOnly) return;

		if (ini.has(group) && ini[group].has(item))
		{
			ini[group].remove(item);
			dirty = true;
		}
	}

	void Clear()
	{
		if (ReadOnly) return;

		ini.clear();
		dirty = true;
	}

	// ---- enumeration helpers (used by the "from ID" style expressions) ----

	std::vector<std::string> GetGroupNames() const
	{
		std::vector<std::string> names;
		for (auto const& it : ini)
			names.push_back(it.first);
		return names;
	}

	std::vector<std::string> GetItemNames(const std::string& group) const
	{
		std::vector<std::string> names;
		if (!ini.has(group)) return names;
		for (auto const& it : ini.get(group))
			names.push_back(it.first);
		return names;
	}

	int GetGroupCount() const { return (int)ini.size(); }

	int GetItemCount(const std::string& group) const
	{
		return ini.has(group) ? (int)ini.get(group).size() : 0;
	}

	int GetTotalItemCount() const
	{
		int count = 0;
		for (auto const& it : ini)
			count += (int)it.second.size();
		return count;
	}

	std::string GetGroupFromIndex(int index) const
	{
		auto names = GetGroupNames();
		if (index < 0 || index >= (int)names.size()) return "";
		return names[index];
	}

	std::string GetItemFromIndex(const std::string& group, int index) const
	{
		auto names = GetItemNames(group);
		if (index < 0 || index >= (int)names.size()) return "";
		return names[index];
	}

	// ---- renaming / moving ----

	void RenameGroup(const std::string& oldName, const std::string& newName)
	{
		if (ReadOnly || !ini.has(oldName)) return;

		ini[newName] = ini.get(oldName);
		ini.remove(oldName);
		dirty = true;
	}

	void RenameItem(const std::string& group, const std::string& oldItem, const std::string& newItem)
	{
		if (ReadOnly || !GroupItemExists(group, oldItem)) return;

		std::string value = ini[group][oldItem];
		ini[group].remove(oldItem);
		ini[group][newItem] = value;
		dirty = true;
	}

	void CopyGroup(const std::string& source, const std::string& destination)
	{
		if (ReadOnly || !ini.has(source)) return;

		ini[destination] = ini.get(source);
		dirty = true;
	}

	void CopyItem(const std::string& sourceGroup, const std::string& sourceItem,
		const std::string& destinationGroup, const std::string& destinationItem)
	{
		if (ReadOnly || !GroupItemExists(sourceGroup, sourceItem)) return;

		ini[destinationGroup][destinationItem] = ini[sourceGroup][sourceItem];
		dirty = true;
	}

	void RenameItemInGroup(const std::string& group, const std::string& item, const std::string& newItem)
	{
		RenameItem(group, item, newItem);
	}

	void MoveItemToGroup(const std::string& sourceGroup, const std::string& item, const std::string& destinationGroup)
	{
		CopyItem(sourceGroup, item, destinationGroup, item);
		DeleteGroupItem(sourceGroup, item);
	}

	void MoveItemToGroupAs(const std::string& sourceGroup, const std::string& item, const std::string& destinationGroup, const std::string& newItem)
	{
		CopyItem(sourceGroup, item, destinationGroup, newItem);
		DeleteGroupItem(sourceGroup, item);
	}

	// ---- serialising ----

	std::string GetIniAsString()
	{
		std::string output;
		for (auto const& section : ini)
		{
			output += "[" + section.first + "]" + NewLineText;
			for (auto const& item : section.second)
			{
				output += item.first + "=" + item.second + NewLineText;
			}
			output += NewLineText;
		}
		return output;
	}

	std::string GetIniAsCSV(const std::string& delimiter = ",")
	{
		std::string output;
		for (auto const& section : ini)
		{
			output += section.first + delimiter;
			for (auto const& item : section.second)
			{
				output += item.first + delimiter + item.second + delimiter;
			}
			output += NewLineText;
		}
		return output;
	}
};

class IniPlusPlusExtension : public Extension
{
public:
	IniPlusPlusExtension(unsigned int objectInfoHandle, int type, std::string name,
		bool defaultFile = true, bool readOnly = false, std::string defaultFilePath = "",
		int8_t baseFolder = 2, std::string initialData = "", bool createFolders = true,
		bool enableAutoSave = true, bool useStandardSettings = true,
		bool useCompression = false, bool useEncryption = false, std::string encryptionKey = "",
		bool newLine = false, std::string newLineText = "", bool alwaysQuoteStrings = false,
		int8_t repeatedGroups = 3, int8_t repeatedItems = 1, int8_t undoBufferSize = 0, int8_t redoBufferSize = 0,
		bool caseSensitive = false, bool saveRepeatedItems = false,
		bool escapeCharsInGroupNames = false, bool escapeCharsInItemNames = false,
		bool escapeCharsInItemValues = false, bool globalData = false,
		bool index1Based = false, bool enableAutoLoad = false, bool loadAndSaveSubGroups = false,
		bool allowEmptyGroups = true, std::string globalDataKey = "")
		: Extension(objectInfoHandle, type, name), DefaultFile(defaultFile), ReadOnly(readOnly), DefaultFilePath(defaultFilePath),
		BaseFolder(baseFolder), InitialData(initialData), CreateFolders(createFolders), EnableAutoSave(enableAutoSave), UseStandardSettings(useStandardSettings),
		UseCompression(useCompression), UseEncryption(useEncryption), EncryptionKey(encryptionKey), NewLine(newLine), NewLineText(newLineText), AlwaysQuoteStrings(alwaysQuoteStrings),
		RepeatedGroups(repeatedGroups), RepeatedItems(repeatedItems), UndoBufferSize(undoBufferSize), RedoBufferSize(redoBufferSize), CaseSensitive(caseSensitive), SaveRepeatedItems(saveRepeatedItems),
		EscapeCharsInGroupNames(escapeCharsInGroupNames), EscapeCharsInItemNames(escapeCharsInItemNames), EscapeCharsInItemValues(escapeCharsInItemValues), GlobalData(globalData),
		Index1Based(index1Based), EnableAutoLoad(enableAutoLoad), LoadAndSaveSubGroups(loadAndSaveSubGroups), AllowEmptyGroups(allowEmptyGroups), GlobalDataKey(globalDataKey)
	{}

	void Initialize() override;
	void Update(float deltaTime) override;

	void SetCurrentGroup(CValue group);

	void SetCurrentGroupItemValue(CValue item, CValue type, CValue value);
	void SetCurrentGroupItemString(CValue item, CValue value);

	void SetItemValue(CValue group, CValue item, CValue type, CValue value);
	void SetItemString(CValue group, CValue item, CValue value);

	void DeleteCurrentGroup();
	void DeleteGroup(CValue group);

	void DeleteCurrentGroupItem(CValue item);
	void DeleteGroupItem(CValue group, CValue item);

	void ClearINI();

	void Save();

	bool CurrentGroupExists() const;
	bool GroupExists(CValue group) const;

	bool CurrentGroupItemExists(CValue item) const;
	bool GroupItemExists(CValue group, CValue item) const;

	CValue GetCurrentGroupItemValue(CValue item, CValue defaultValue);
	CValue GetCurrentGroupItemString(CValue item, CValue defaultValue);

	CValue GetItemValue(CValue group, CValue item, CValue defaultValue = CValue(0));
	CValue GetItemString(CValue group, CValue item, CValue defaultValue);

	// ---- 1.5 additions ----

	// current group / item helpers
	void SetCurrentItem(CValue item) { CurrentItem = item.GetStringValue(); }
	void SetCurrentGroupAndItem(CValue group, CValue item) { SetCurrentGroup(group); SetCurrentItem(item); }

	void SetCurrentGroupItemValueWithType(CValue type, CValue value);
	void SetCurrentItemValue(CValue type, CValue value);

	// group manipulation
	void RenameCurrentGroup(CValue newName);
	void RenameGroup(CValue oldName, CValue newName);
	void CopyGroup(CValue source, CValue destination);

	// item manipulation
	void RenameCurrentGroupItem(CValue oldItem, CValue newItem);
	void RenameCurrentGroupItemTo(CValue newItem);
	void RenameGroupItem(CValue group, CValue oldItem, CValue newItem);
	void CopyCurrentGroupItem(CValue sourceItem, CValue destinationItem);
	void CopyGroupItem(CValue group, CValue sourceItem, CValue destinationItem);
	void MoveCurrentGroupItem(CValue sourceItem, CValue destinationItem);
	void MoveGroupItem(CValue group, CValue sourceItem, CValue destinationItem);
	void MoveItemToCurrentGroup(CValue sourceGroup, CValue item);
	void MoveItemToGroup(CValue sourceGroup, CValue item, CValue destinationGroup);
	void MoveItemToCurrentGroupAs(CValue sourceGroup, CValue item, CValue newItem);

	// clearing
	void DeleteAllItemsInCurrentGroup();
	void DeleteAllGroups();

	// saving / loading
	void SaveCurrentGroup(CValue fileName);
	void LoadCurrentGroup(CValue fileName);
	void SaveGroup(CValue group, CValue fileName);
	void LoadGroup(CValue group, CValue fileName);
	void SaveObjectInCurrentGroup(ObjectInstance* object);
	void LoadObjectInCurrentGroup(ObjectInstance* object);
	void SaveObjectInGroup(CValue group, ObjectInstance* object);
	void LoadObjectFromGroup(CValue group, ObjectInstance* object);
	void SavePositionInCurrentGroup(ObjectInstance* object);
	void LoadPositionInCurrentGroup(ObjectInstance* object);
	void SavePositionInGroup(CValue group, ObjectInstance* object);
	void LoadPositionFromGroup(CValue group, ObjectInstance* object);

	// Global values (Application alterable values) stored in a group.
	void SaveGlobalValues();
	void LoadGlobalValues();
	void SaveGlobalValuesInCurrentGroup() { SaveGlobalValues(); }
	void LoadGlobalValuesInCurrentGroup() { LoadGlobalValues(); }

	// undo / redo (buffers are not implemented, kept as no-ops so events still compile)
	void Undo() {}
	void Redo() {}
	bool HasUndo() const { return false; }
	bool HasRedo() const { return false; }

	// --- conditions ---
	bool CurrentGroupCompareItemValue(CValue item, CValue comparison, CValue value) const;
	bool GroupCompareItemValue(CValue group, CValue item, CValue comparison, CValue value) const;
	bool CurrentGroupEmpty() const;
	bool GroupEmpty(CValue group) const;
	bool IsCurrentGroupItemEmpty(CValue item) const;
	bool IsGroupItemEmpty(CValue group, CValue item) const;

	// --- expressions ---
	CValue GetCurrentGroup() const;
	CValue GetCurrentGroupAsString() const;
	CValue GetCurrentGroupItemCount() const;
	CValue GetGroupItemCount(CValue group) const;
	CValue GetGroupCount() const;
	CValue GetTotalItemCount() const;
	CValue GetCurrentGroupItemNameFromID(CValue id) const;
	CValue GetCurrentGroupValueFromID(CValue id) const;
	CValue GetCurrentGroupStringFromID(CValue id) const;
	CValue GetItemNameFromID(CValue group, CValue id) const;
	CValue GetGroupFromID(CValue id) const;
	CValue GetGroupStringFromID(CValue id) const;
	CValue GetGroupValueFromID(CValue id) const;
	CValue GetIniAsStringExpr();
	CValue GetIniAsCSVExpr();
	CValue GetCurrentFilePath() const;
	CValue GetEscapedString(CValue value) const;
	CValue GetUnescapedString(CValue value) const;
	CValue GetHashedString(CValue value) const;

private:
	std::string CurrentItem;
	int FindGroupIndex(const std::string& group) const;
	std::string CurrentGroup;

	bool DefaultFile = true;
	bool ReadOnly = false;
	int8_t BaseFolder = 2;
	bool CreateFolders = true;
	bool EnableAutoSave = true;
	bool UseStandardSettings = true;
	bool UseCompression = false;
	bool UseEncryption = false;
	bool NewLine = false;
	bool AlwaysQuoteStrings = false;
	int8_t RepeatedGroups = 3;
	int8_t RepeatedItems = 1;
	int8_t UndoBufferSize = 0;
	int8_t RedoBufferSize = 0;
	bool CaseSensitive = false;
	bool SaveRepeatedItems = false;
	bool EscapeCharsInGroupNames = false;
	bool EscapeCharsInItemNames = false;
	bool EscapeCharsInItemValues = false;
	bool GlobalData = false;
	bool Index1Based = false;
	bool EnableAutoLoad = false;
	bool LoadAndSaveSubGroups = false;
	bool AllowEmptyGroups = true;
	std::string DefaultFilePath = "";
	std::string InitialData = "";
	std::string EncryptionKey = "";
	std::string NewLineText = "";
	std::string GlobalDataKey = "";

	static std::unordered_map<std::string, INIInstance*> globalDataMap;
	INIInstance *currentData;

	std::filesystem::path GetBaseSaveDirectory(int8_t baseFolder = 2, const std::string &defaultFilePath = "");
};