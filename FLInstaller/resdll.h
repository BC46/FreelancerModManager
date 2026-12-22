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

#include <afxtempl.h>

class StringResourceDll
{
public:
	StringResourceDll();

	int AddStringResource(const CString& string);
	int AddXMLResource(const CString& string);
	bool MakeResourceDLL();
private:
	bool FindDllNumber();
	void ConvertNewlines(CString &string);
	int AddResource(CStringArray& new_resource, CMapStringToPtr& new_ids, CString string);
	unsigned int m_base;
	CStringArray m_new_resources;
	CStringArray m_new_xmlresources;
	CMapStringToPtr m_new_resources_ids;
	CMapStringToPtr m_new_xmlresources_ids;
public:
	CString DestDllFileName;
};
