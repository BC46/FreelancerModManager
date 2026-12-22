// Freelancer Mod Manager
// Copyright (C) 2003-2011 Matthew Lieder, Kevin 'Crazy' Köllner, Jason Hood
// 
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// 
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.

#pragma once

#include "StringSet.h"

enum { COPYFILE,
	   RENAMEFILE,
	   FILEAPPEND,
	   FILEINSERT,
	   FILEREPLACE,
	   FILETRANSFORM,
	   HEXEDIT,
	   MULTISECTIONREPLACE,
	   SECTIONAPPEND,
	   SECTIONMODIFY,
	   SECTIONDELETE,
	   SECTIONINSERT,
	   SECTIONREPLACE,
	   SECTIONTRANSFORM,

	   SectionMethod = MULTISECTIONREPLACE,
	   SectionMethodUsesDest = SECTIONINSERT,
	 };

struct MSHeader
{
	double Version;
	double ModVersion;
	CString Name;
	CString Author;
	CString Description;
	CString URL;
	CStringArray ModUpdateURL;
	bool SaveSafe;
	bool Exclusive;
};

class MyCStringArray : public CStringArray 
{
public:

    MyCStringArray& operator = (const MyCStringArray& s)
    {
        Copy(s);
        return *this;
    }
    CStringArray& operator = (const CStringArray& s)
    {
        Copy(s);
        return *this;
    }
};

struct MSOptionItem
{
	int Id;
	CString Name;
	MyCStringArray Value;
	CArray<MyCStringArray> Source;

	MSOptionItem& operator = (const MSOptionItem& s)
	{
		if (this != &s)
		{
			Id = s.Id;
			Name = s.Name;
			Value.Copy(s.Value);
			Source.Copy(s.Source);
		}
		return *this;
	}
};

class MSOption
{
public:
	MSOption()
	{
		Id = selectedItem = -1;
		SaveSafe = false;
	}
	MSOption& operator = (const MSOption& s)
	{
        if (this != &s)
        {
			Id = s.Id;
			Name = s.Name;
			Item.Copy(s.Item);
			SaveSafe = s.SaveSafe;
		}
		return *this;
	}

	int Id;
	int selectedItem;
	CString Name;
	CArray<MSOptionItem> Item;
	bool SaveSafe;
};

struct MSDataOption
{
	int OptionId;
	int ItemId;
};

class MSData
{
public:
	enum SubType { None, Restart, Cache, SaveGame };
	enum ScanType { Option = 1, Resource, Both }; // Bitmask

	MSData()
	{
		MethodType = -1;
		numTimes = 1;
		StartLine = 0;
		Next = -1;
		ScanFile = 0;
		IgnoreErrors = false;
		newFile = false;
		InsertAfter = false;
		Skip = false;
		NotOption = false;
		subType = SubType::None;
		DataLineNumber = 0;
	}
	MSData& operator = (const MSData& s)
	{
        if (this != &s)
        {
			MethodType = s.MethodType;
			FileToModify = s.FileToModify;
			FileToCopy = s.FileToCopy;
			OptionArray.Copy(s.OptionArray);
			Section.Copy(s.Section);
			Dest.Copy(s.Dest);
			Source.Copy(s.Source);
			numTimes = s.numTimes;
			StartLine = s.StartLine;
			Next = s.Next;
			ScanFile = s.ScanFile;
			IgnoreErrors = s.IgnoreErrors;
			newFile = s.newFile;
			InsertAfter = s.InsertAfter;
			NotOption = s.NotOption;
			subType = s.subType;
			XMLFileName = s.XMLFileName;
			DataLineNumber = s.DataLineNumber;
			SectionLineNumber.Copy(s.SectionLineNumber);
			DestLineNumber.Copy(s.DestLineNumber);
		}
		return *this;
	}

	int MethodType;
	CString FileToModify;
	CString FileToCopy;

	CArray<MSDataOption> OptionArray;

	CArray<MyCStringArray> Section;
	CArray<MyCStringArray> Dest;
	CArray<MyCStringArray> Source;
	int numTimes;
	int StartLine;
	int Next;
	BYTE ScanFile;
	bool IgnoreErrors;
	bool newFile;
	bool InsertAfter;
	bool Skip;
	bool NotOption;
	BYTE subType;

	CString XMLFileName;
	UINT DataLineNumber;
	CUIntArray SectionLineNumber;
	CUIntArray DestLineNumber;
};

class StringResourceDll;

class CModScript
{
public:
	CModScript(void);
	~CModScript(void);
	MSHeader Header;
	CArray<MSOption> ModOption;

	bool Load(CString ScriptDir, CString SDTitle);
	bool Activate(bool Test = false);
	bool Deactivate(bool Test = false);
	void SetActivationState(bool state);
	int FindModOption(int id) const;
	int FindModOptionItem(const CArray<MSOptionItem>& OptionItem, int id) const;
	static int FindSection(const CString& Section, CStringArray& FileBuffer, int& LineNumber, int& SectionEnd);
	static int FindSection(CStringArray& Section, CStringArray& FileBuffer, int& LineNumber, int& SectionEnd);
	static bool FileSearch(CString SearchString, CStringArray& FileBuffer, int& LineNumber, int StartLine, int StopLine);
	static bool FileSearch(CString SearchString, CStringArray& FileBuffer, int& LineNumber, int StopLine = -1);
	static bool FileSearch(CStringArray& SearchString, CStringArray& FileBuffer, int& LineNumber, int StopLine = -1);
	static bool IniCompare(const CString& line1, const CString& line2);
	static CString NotFound(const CString& XMLFile, UINT LineNumber, LPCSTR type, int repeat, const CStringArray& search, const CString& file);
	static CString NotFound(const CString& XMLFile, UINT LineNumber, LPCSTR type, int repeat, const CString& search, const CString& file);
	static bool ReadFile(const CString& FileName, CStringArray& FileBuffer, CString* ErrorString = 0);
	static bool WriteFile(const CString& FileName, const CStringArray& FileBuffer, CString* ErrorString = 0);

	static CStringList RestoreFiles;
	static CStringSet ExplicitCopy;
	static CArray<MSData> FileData;

	static bool bNextSectionOnly;
	static bool Analyze;

	CMapStringToString ResourceDataStr, ResourceDataXml;
	CArray<MSData> Data;

	CString ScriptDir;
	CString ScriptDirTitle;
	CString ReadmeLoc;
	CString ResDLLFileName;
	CString BackupDir;
	bool Activated;
	bool bModifiesRestart;
	bool bModifiesFLIni;
	bool bModifiesResources;

private:
	bool bFoundBak;

public:
	int CheckForConflicts(CModScript* ModScript);
	bool FindModFiles(bool Root = false);
	void CheckForSkips(bool Reset = false);
	bool ParseResources(CString &line, StringResourceDll &ResDLL, CString &errorMsg);
	int ParseOptions(int line, CStringArray& FileBuffer, CString& errorMsg);
	static int ReverseFind(CString str, CString searchStr, int iStart = -1);
	static CString ConvertSlashes(CString data);
	static int SplitKeyValue(CStringArray& array);
	static void CreateKeys(CStringArray& buffer, CMapStringToPtr& keys, int iStart, int iStop);
	//static bool GetValue(const CString& key, CString &value, const CStringArray& buffer, const CStringArray& keys, int iStart, int iStop);
	static void SetValue(const CString& key, const CString &value, CStringArray& buffer, CMapStringToPtr& keys, int iStart, int& iStop);
	static void SetValue(const CString& key, const CString &value, CStringArray& buffer, int iStart, int& iStop);


private:
	bool AddFileToModify(MSData &data, CString fileToModify);
	CString GetBackupName(const MSData& data);
};
