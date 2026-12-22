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

#define MAX_NUM_SUBTAGS 3000

typedef struct XMLTag
{
	CString TagName;
	CStringArray TagData;
	XMLTag *SubTag[MAX_NUM_SUBTAGS];
	int numSubTags;
	int curTagNum;
	bool Found;
} XMLTag;

class CXMLParser
{
public:
	CXMLParser(void);
	~CXMLParser(void);

	bool Load(CString FileName);

	bool FindTag(CString TagName, bool GoDown = true);
	bool GoUp(void);
	bool GoDown(void);
	CString GetTagDataString(void);
	CStringArray* GetTagDataArray(void);

private:
	XMLTag* CreateTag(void);
	bool ReadTag(CStringArray& Contents);
	void DeleteSubTags(XMLTag *CurTag);

	XMLTag *Tag[20];
	int numTags;
	int curTagNum;

	int CurLine;
	CString CurFile;
	int Depth;
	bool OnSupportFiles;
	bool error;
public:
	bool TrimComments(CStringArray& Contents);
};
