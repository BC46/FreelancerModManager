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

#include <afxtempl.h>

class StringResourceDll
{
public:
	StringResourceDll();

	int AddStringResource(CString string);
	int AddXMLResource(CString string);
	bool MakeResourceDLL();
private:
	bool FindDllNumber();
	void ConvertNewlines(CString &string);
	unsigned int m_base;
	CArray<CString,CString> m_new_resources;
	CArray<CString,CString> m_new_xmlresources;
	CArray<int,int> m_new_xmlresources_ids;
public:
	CString DestDllFileName;
	bool RemoveResourceDLL(void);
};
