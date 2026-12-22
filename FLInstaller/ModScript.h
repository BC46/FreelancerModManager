// Freelancer Mod Manager
// Copyright (C) 2003-2009 Matthew Lieder, Kevin 'Crazy' Köllner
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

#define MAX_NUM_MODS			300

struct MSHeader
{
	double Version;
	double ModVersion;
	CString Name;
	CString Author;
	CString Description;
	CString URL;
	CString ModUpdateURL;
	bool SaveSafe;
	bool Exclusive;
};

struct MSOptionItem
{
	short Id;
	CString Name;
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
			Item.RemoveAll();
			Item.Append(s.Item);
			SaveSafe = s.SaveSafe;
		}
		return *this;
	}

	short Id;
	short selectedItem;
	CString Name;
	CArray<MSOptionItem> Item;
	bool SaveSafe;
};

struct MSDataOption
{
	short OptionId;
	short ItemId;
};

class MyCStringArray : public CStringArray 
{
public:

    MyCStringArray& operator = (const MyCStringArray& s)
    {
        if (this != &s)
        {
           RemoveAll();
           Append(s);
        }
        return *this;
    }
    CStringArray& operator = (const CStringArray& s)
    {
        if (this != &s)
        {
           RemoveAll();
           Append(s);
        }
        return *this;
    }
};

struct MSResourceData
{
	CString name;
	bool isString;
	CString resourceData;
};

class MSData
{
public:
	enum SubType { None, Restart, Cache };

	MSData()
	{
		MethodType = -1;
		numTimes = 1;
		ScanFile = false;
		IgnoreErrors = false;
		newFile = false;
		Skip = false;
		subType = SubType::None;
	}
	MSData& operator = (const MSData& s)
	{
        if (this != &s)
        {
			MethodType = s.MethodType;
			FileToModify = s.FileToModify;
			FileToCopy = s.FileToCopy;
			OptionArray.RemoveAll();
			OptionArray.Append(s.OptionArray);
			Section.RemoveAll();
			Section.Append(s.Section);
			Dest.RemoveAll();
			Dest.Append(s.Dest);
			Source.RemoveAll();
			Source.Append(s.Source);
			numTimes = s.numTimes;
			ScanFile = s.ScanFile;
			IgnoreErrors = s.IgnoreErrors;
			newFile = s.newFile;
			subType = s.subType;
		}
		return *this;
	}

	short MethodType;
	CString FileToModify;
	CString FileToCopy;

	CArray<MSDataOption> OptionArray;

	CArray<MyCStringArray> Section;
	CArray<MyCStringArray> Dest;
	CArray<MyCStringArray> Source;
	short numTimes;
	bool ScanFile;
	bool newFile;
	bool IgnoreErrors;
	bool Skip;
	SubType subType;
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
	static private bool FindSectionEnd(CStringArray& FileBuffer, int& LineNumber);
	static bool FileSearch(CString SearchString, CStringArray& FileBuffer, int& LineNumber, bool OneSection = false);
	static bool FileSearch(CStringArray& SearchString, CStringArray& FileBuffer, int& LineNumber, bool OneSection = false);

	static CStringList IgnoreFiles;

	CArray<MSResourceData> ResourceData;
	CArray<MSData> Data;

	CString ScriptDir;
	CString ScriptDirTitle;
	CString ReadmeLoc;
	CString ResDLLFileName;
	bool Activated;
	bool bModifiesRestart;

	// helper functions, probably should be moved
	static int ToInt(CString String);
	static double ToDouble(CString String);

private:
	int BaseCount;
	bool bFoundBak;

public:
	int CheckForConflicks(CModScript* ModScript);
	bool FindModFiles(void);
	void CheckForSkips(bool Reset = false);
	CString StripComments(CString &line, bool makeNew = false);
	void StripComments(CStringArray &array);
	bool ParseResources(CString &line, StringResourceDll &ResDLL, CString &errorMsg);
	static int ReverseFind(CString str, CString searchStr, int iStart = -1);
	static CString ConvertSlashes(CString data);
	static CMapStringToString* MakeMapFromStringArray(CStringArray& array, int iStart = 0);
	static bool GetValue(const CString &key, CString &value, const CStringArray& buffer, const int iStart = 0);
	static void SetValue(const CString &key, const CString &value, CStringArray& buffer, const int iStart = 0, bool bAppending = false);

private:
	bool AddFileToModify(MSData &data, CString fileToModify);
};