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

#include "stdafx.h"
#include "IGRegistry.h"

CIGRegistry::~CIGRegistry()
{
	for(int i=0;i<CurPos;i++)
		RegCloseKey(key[i]);
}

void CIGRegistry::UpLevel()
{
	RegCloseKey(key[CurPos]);
	key[CurPos--] = NULL;
}

#ifndef USEMFC
CIGRegistry::CIGRegistry(HKEY RootKey, LPCTSTR FirstSubKey)
{
	for(int i=0;i<100;i++)
		key[i] = NULL;
	CurPos = 0;

	RegOpenKeyEx(RootKey,FirstSubKey,NULL,KEY_READ | KEY_WRITE,&key[CurPos]);
}

bool CIGRegistry::DownLevel(LPCTSTR SubKey,bool Create)
{
	LONG RetVal = RegOpenKeyEx(key[CurPos],SubKey,NULL,KEY_READ | KEY_WRITE,&key[CurPos+1]);

	if(RetVal == ERROR_SUCCESS)
	{
		CurPos++;
		return true;
	}
	else if(Create)
	{
		return CreateKey(SubKey);
	}

	return false;
}

bool CIGRegistry::CreateKey(LPCTSTR KeyName)
{
	LONG RetVal = RegCreateKeyEx(key[CurPos],KeyName,NULL,"",NULL,KEY_READ | KEY_WRITE,NULL,&key[CurPos+1],NULL);

	if(RetVal == ERROR_SUCCESS)
	{
		CurPos++;
		return true;
	}

	return false;
}

bool CIGRegistry::DeleteKey(LPCTSTR KeyName)
{
	LONG RetVal = RegDeleteKey(key[CurPos],KeyName);

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::DeleteValue(LPCTSTR ValueName)
{
	LONG RetVal = RegDeleteValue(key[CurPos],ValueName);

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::ReadString(LPCTSTR ValueName, LPCTSTR Value, DWORD MaxLength)
{
	LONG RetVal = RegQueryValueEx(key[CurPos],ValueName,NULL,NULL,(unsigned char*)Value,&MaxLength);
	if(RetVal == ERROR_SUCCESS)
		return true;
	else if(RetVal == ERROR_FILE_NOT_FOUND)
	{
		OutputDebugString("Error! Couldn't find string value '");
		OutputDebugString(ValueName);
		OutputDebugString("'\n");
	}

	return false;
}

bool CIGRegistry::WriteString(LPCTSTR ValueName, LPCTSTR Value)
{
	LONG RetVal = RegSetValueEx(key[CurPos],ValueName,NULL,REG_SZ,(unsigned char*)Value,(DWORD)(strlen(Value)+1));

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::ReadInt(LPCTSTR ValueName, int *Value)
{
	//char *SP = new char[200];
	LPDWORD Size = new DWORD;
	*Size = (DWORD)sizeof(int);
	LONG RetVal = RegQueryValueEx(key[CurPos],ValueName,NULL,NULL,(unsigned char*)Value,Size);
	delete Size;
	if(RetVal == ERROR_SUCCESS)
		return true;
	else if(RetVal == ERROR_FILE_NOT_FOUND)
	{
		OutputDebugString("Error! Couldn't find string value '");
		OutputDebugString(ValueName);
		OutputDebugString("'\n");
	}

	return false;
}

bool CIGRegistry::WriteInt(LPCTSTR ValueName, int Value)
{
	LONG RetVal = RegSetValueEx(key[CurPos],ValueName,NULL,REG_DWORD,(BYTE*)&Value,sizeof(int));

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::ReadBool(LPCTSTR ValueName, BOOL *Value)
{
	//char *SP = new char[200];
	LPDWORD Size = new DWORD;
	*Size = (DWORD)sizeof(BOOL);
	LONG RetVal = RegQueryValueEx(key[CurPos],ValueName,NULL,NULL,(unsigned char*)Value,Size);
	delete Size;
	if(RetVal == ERROR_SUCCESS)
		return true;
	else if(RetVal == ERROR_FILE_NOT_FOUND)
	{
		OutputDebugString("Error! Couldn't find string value '");
		OutputDebugString(ValueName);
		OutputDebugString("'\n");
	}

	return false;
}

bool CIGRegistry::WriteBool(LPCTSTR ValueName, BOOL Value)
{
	LONG RetVal = RegSetValueEx(key[CurPos],ValueName,NULL,REG_DWORD,(BYTE*)&Value,sizeof(int));

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::KeyExists(LPCTSTR KeyName)
{
	LONG RetVal = RegOpenKeyEx(key[CurPos],KeyName,NULL,KEY_READ | KEY_WRITE,&key[CurPos+1]);
	RegCloseKey(key[CurPos+1]);

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

#else
CIGRegistry::CIGRegistry(HKEY RootKey, CString FirstSubKey, bool WriteAccess)
{
	for(int i=0;i<100;i++)
		key[i] = NULL;
	CurPos = 0;

	if(WriteAccess)
		RegOpenKeyEx(RootKey,FirstSubKey.GetBuffer(),NULL,KEY_READ | KEY_WRITE,&key[CurPos]);
	else
		RegOpenKeyEx(RootKey,FirstSubKey.GetBuffer(),NULL,KEY_READ,&key[CurPos]);

	FirstSubKey.ReleaseBuffer();
}

bool CIGRegistry::DownLevel(CString SubKey,bool Create)
{
	LONG RetVal = RegOpenKeyEx(key[CurPos],SubKey.GetBuffer(),NULL,KEY_READ | KEY_WRITE,&key[CurPos+1]);
	SubKey.ReleaseBuffer();

	if(RetVal == ERROR_SUCCESS)
	{
		CurPos++;
		return true;
	}
	else if(Create)
	{
		return CreateKey(SubKey);
	}

	return false;
}

bool CIGRegistry::CreateKey(CString KeyName)
{
	LONG RetVal = RegCreateKeyEx(key[CurPos],KeyName.GetBuffer(),NULL,"",NULL,KEY_READ | KEY_WRITE,NULL,&key[CurPos+1],NULL);
	KeyName.ReleaseBuffer();

	if(RetVal == ERROR_SUCCESS)
	{
		CurPos++;
		return true;
	}

	return false;
}

bool CIGRegistry::DeleteKey(CString KeyName)
{
	LONG RetVal = RegDeleteKey(key[CurPos],KeyName.GetBuffer());
	KeyName.ReleaseBuffer();

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::DeleteValue(CString ValueName)
{
	LONG RetVal = RegDeleteValue(key[CurPos],ValueName.GetBuffer());
	ValueName.ReleaseBuffer();

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::ReadString(CString ValueName, CString &Value, DWORD MaxLength)
{
	char *buffer = new char[MaxLength];
	LONG RetVal = RegQueryValueEx(key[CurPos],ValueName.GetBuffer(),NULL,NULL,(unsigned char*)buffer,&MaxLength);
	ValueName.ReleaseBuffer();

	if(RetVal == ERROR_SUCCESS)
	{
		Value = buffer;
		delete[] buffer;
		return true;
	}
	else if(RetVal == ERROR_FILE_NOT_FOUND)
	{
	}
	delete[] buffer;

	return false;
}

bool CIGRegistry::WriteString(CString ValueName, CString Value)
{
	LONG RetVal = RegSetValueEx(key[CurPos],ValueName.GetBuffer(),NULL,REG_SZ,(unsigned char*)Value.GetBuffer(),(DWORD)(strlen(Value)+1));
	ValueName.ReleaseBuffer();
	Value.ReleaseBuffer();

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::ReadInt(CString ValueName, int *Value)
{
	//char *SP = new char[200];
	LPDWORD Size = new DWORD;
	*Size = (DWORD)sizeof(int);
	LONG RetVal = RegQueryValueEx(key[CurPos],ValueName.GetBuffer(),NULL,NULL,(unsigned char*)Value,Size);
	ValueName.ReleaseBuffer();
	delete Size;
	if(RetVal == ERROR_SUCCESS)
		return true;
	else if(RetVal == ERROR_FILE_NOT_FOUND)
	{
		OutputDebugString("Error! Couldn't find string value '");
		OutputDebugString(ValueName);
		OutputDebugString("'\n");
	}

	return false;
}

bool CIGRegistry::WriteInt(CString ValueName, int Value)
{
	LONG RetVal = RegSetValueEx(key[CurPos],ValueName.GetBuffer(),NULL,REG_DWORD,(BYTE*)&Value,sizeof(int));
	ValueName.ReleaseBuffer();

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::ReadDWORD(CString ValueName, DWORD *Value)
{
	//char *SP = new char[200];
	LPDWORD Size = new DWORD;
	*Size = (DWORD)sizeof(DWORD);
	LONG RetVal = RegQueryValueEx(key[CurPos],ValueName.GetBuffer(),NULL,NULL,(unsigned char*)Value,Size);
	ValueName.ReleaseBuffer();
	delete Size;
	if(RetVal == ERROR_SUCCESS)
		return true;
	else if(RetVal == ERROR_FILE_NOT_FOUND)
	{
		OutputDebugString("Error! Couldn't find string value '");
		OutputDebugString(ValueName);
		OutputDebugString("'\n");
	}

	return false;
}

bool CIGRegistry::WriteDWORD(CString ValueName, DWORD Value)
{
	LONG RetVal = RegSetValueEx(key[CurPos],ValueName.GetBuffer(),NULL,REG_DWORD,(BYTE*)&Value,sizeof(int));
	ValueName.ReleaseBuffer();

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::ReadBool(CString ValueName, BOOL *Value)
{
	//char *SP = new char[200];
	LPDWORD Size = new DWORD;
	*Size = (DWORD)sizeof(BOOL);
	LONG RetVal = RegQueryValueEx(key[CurPos],ValueName.GetBuffer(),NULL,NULL,(unsigned char*)Value,Size);
	ValueName.ReleaseBuffer();
	delete Size;
	if(RetVal == ERROR_SUCCESS)
		return true;
	else if(RetVal == ERROR_FILE_NOT_FOUND)
	{
		OutputDebugString("Error! Couldn't find string value '");
		OutputDebugString(ValueName);
		OutputDebugString("'\n");
	}

	return false;
}

bool CIGRegistry::WriteBool(CString ValueName, BOOL Value)
{
	LONG RetVal = RegSetValueEx(key[CurPos],ValueName.GetBuffer(),NULL,REG_DWORD,(BYTE*)&Value,sizeof(int));
	ValueName.ReleaseBuffer();

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}

bool CIGRegistry::KeyExists(CString KeyName)
{
	LONG RetVal = RegOpenKeyEx(key[CurPos],KeyName.GetBuffer(),NULL,KEY_READ | KEY_WRITE,&key[CurPos+1]);
	KeyName.ReleaseBuffer();
	RegCloseKey(key[CurPos+1]);

	if(RetVal == ERROR_SUCCESS)
		return true;

	return false;
}
#endif