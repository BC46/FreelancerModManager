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

#include <stdafx.h>
#include <afxconv.h>
#include "resdll.h"
#include "FLModManager.h"
#include "FLModManagerDlg.h"
#include "Bini.h"
#include "Shlwapi.h"

extern CString Error;
#define LOGERROR(x) return theDlg->Log(Error + x)

StringResourceDll::StringResourceDll()
{
	m_base = 0;
}

int StringResourceDll::AddResource(CStringArray& new_resources, CMapStringToPtr& new_ids, CString string)
{
	ConvertNewlines(string);

	if (m_base == 0)
	{
		if (!FindDllNumber())
		{
			return -1;
		}
	}

	void* id;
	// Always create a unique id for a single space, to assist rumor/info creation.
	if (string == " " || !new_ids.Lookup(string, id))
	{
		if (new_resources.GetSize()>=32768)
		{
			theDlg->Log(Error + "too many resources!");
			return 0;
		}
		id = (void*)new_resources.Add(string);
		if (string != " ")
			new_ids[string] = id;
	}	
	return m_base + (int)id;
}

int StringResourceDll::AddStringResource(const CString& string)
{
	return AddResource(m_new_resources, m_new_resources_ids, string);
}

int StringResourceDll::AddXMLResource(const CString& string)
{
	int id = AddResource(m_new_xmlresources, m_new_xmlresources_ids, string);
	if (id > 0)
		id += 32768;
	return id;
}

bool StringResourceDll::MakeResourceDLL()
{
	if (m_base == 0)
		return false;

	CString DLLPath = theDlg->ExeDir + DestDllFileName;

	if (!SHCopyFile(theApp.AppDir + "template.dll",DLLPath))
	{
		CString msg = "SHCopyFile failed in MakeResourceDLL: '" + theApp.AppDir + "template.dll" + "' to '" + DLLPath + "'.";
		MessageBox(NULL,msg,"Error",MB_ICONHAND);
		LOGERROR(msg);
	}
	CModScript::RestoreFiles.AddHead("");
	CModScript::RestoreFiles.AddHead(DLLPath);

	USES_CONVERSION;
	HANDLE resources_handle = BeginUpdateResourceW(A2CW(DLLPath.GetString()),TRUE);

	if (resources_handle == NULL)
	{
		CString tmp;
		tmp.FormatMessage("Error #%1!d!",GetLastError());
		AfxMessageBox(tmp);
		tmp = "BeginUpdateResource failed; possibly missing Unicode dll?";
		MessageBox(NULL,tmp,"Error",MB_OK | MB_ICONHAND );
		LOGERROR(tmp);
	}

	BOOL no_error = TRUE;
	short *buffer = NULL;
	int buff_capacity = 0;
	CString value[16];
	for (int i = 0; i < m_new_resources.GetSize(); i += 16)
	{
		int buff_length = 16;
		for (int j=0;j<16;j++)
		{			
			value[j].Empty();
			if (i+j < m_new_resources.GetSize())
			{
				value[j] = m_new_resources[i+j];
			}
			buff_length += value[j].GetLength();
		}

		if (buff_length > buff_capacity)
		{
			delete[] buffer;
			buffer = new short[buff_length];
			buff_capacity = buff_length;
		}

		short *index = buffer;
		for (int j=0;j<16;j++)
		{
			int ssize = value[j].GetLength();
			*index++ = (short)ssize;
			if (ssize != 0)
			{
				BSTR b = value[j].AllocSysString();
				memcpy(index,b,ssize*2);
				index += ssize;
				SysFreeString(b);
			}
		}

		no_error &= UpdateResourceW(
			resources_handle,  // update-file handle
			(LPCWSTR)(const unsigned short *)RT_STRING,   // address of resource type to update
			(LPCWSTR)(const unsigned short *)MAKEINTRESOURCE(i/16 + 1), // address of resource name to update
			(unsigned short)MAKELANGID(LANG_NEUTRAL,SUBLANG_NEUTRAL) , // language identifier of resource
			(void *)buffer,  // address of resource data
			buff_length*2   // length of resource data, in bytes
			);
	}

	for (int i = 0; i < m_new_xmlresources.GetSize(); i++)
	{
		bool addBOM = (m_new_xmlresources[i][0] == '<');
		int buff_length = m_new_xmlresources[i].GetLength();
		if (addBOM)
			buff_length++;

		if (buff_length > buff_capacity)
		{
			delete[] buffer;
			buffer = new short[buff_length];
			buff_capacity = buff_length;
		}
		
		BSTR b = m_new_xmlresources[i].AllocSysString();
		if (addBOM)
		{
			buffer[0] = (short)0xFEFF;
			memcpy(buffer+1,b,(buff_length-1)*2);
		}
		else
		{
			memcpy(buffer,b,buff_length*2);
		}
		SysFreeString(b);

		no_error &= UpdateResourceW(
			resources_handle,  // update-file handle
			(LPCWSTR)23,   // address of resource type to update
			(LPCWSTR)(const unsigned short *)MAKEINTRESOURCE(i+32768), // address of resource name to update
			(unsigned short)MAKELANGID(LANG_NEUTRAL,SUBLANG_NEUTRAL) , // language identifier of resource
			(void *)buffer,  // address of resource data
			buff_length*2   // length of resource data, in bytes
			);
	}
	delete[] buffer;

	no_error &= EndUpdateResourceW(resources_handle, FALSE);
	if (!no_error)
	{
		LPTSTR lpMsgBuf;
		FormatMessage( 
			FORMAT_MESSAGE_ALLOCATE_BUFFER | 
			FORMAT_MESSAGE_FROM_SYSTEM | 
			FORMAT_MESSAGE_IGNORE_INSERTS,
			NULL,
			GetLastError(),
			0,
			(LPTSTR) &lpMsgBuf,
			0,
			NULL 
			);
		MessageBox(NULL,CString("An error occurred creating the resource DLL.\n\n") + lpMsgBuf,"Error",MB_ICONHAND);
		LocalFree(lpMsgBuf);

		return false;
	}		

	return true;
}

bool StringResourceDll::FindDllNumber()
{
	int LineNumber = 0,SectionEnd,numDLLs = 0;
	CStringArray FileBuffer;
	CString buffer;

	if (!CModScript::ReadFile(theDlg->FLIni,FileBuffer,&buffer))
	{
		LOGERROR(buffer);
	}

	LineNumber = CModScript::FindSection("[Resources]",FileBuffer,LineNumber,SectionEnd);
	if (LineNumber < 0)
	{
		LOGERROR("unable to find '[Resources]' in Freelancer.ini.");
	}

	while (LineNumber < SectionEnd)
	{
		CString key = FileBuffer[LineNumber];
		int sep = key.Find('=');
		if (sep >= 0)
			key.Truncate(sep);
		key.Trim().MakeUpper();
		if (key == "DLL")
			numDLLs++;
		LineNumber++;
	}

	m_base = (numDLLs + 1) << 16;

	for (int i=1;; i++)
	{
		DestDllFileName.FormatMessage("flmm%1!d!.dll",i);
		buffer = theDlg->ExeDir + DestDllFileName;
		if (!PathFileExists(buffer))
		{
			break;
		}
	}

	return true;
}

void StringResourceDll::ConvertNewlines(CString &string)
{
	string.Replace("\\n","\n");
}
