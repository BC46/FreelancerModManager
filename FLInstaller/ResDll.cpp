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

#include <stdafx.h>
#include "resdll.h"
#include "FLModManager.h"
#include "FLModManagerDlg.h"
#include "Bini.h"
#include "Shlwapi.h"

CString Error3 = "Error: ";
#define LOGERROR(x) return theDlg->Log(Error3 + x)

StringResourceDll::StringResourceDll()
{
	m_base = 0;
}

int StringResourceDll::AddStringResource(CString string)
{
	ConvertNewlines(string);

	if(m_new_resources.GetSize() == 0)
	{
		if(!FindDllNumber())
		{
			return -1;
		}
	}

	bool found = false;
	for(int id = 0;id < m_new_resources.GetSize();id++)
	{
		if ( m_new_resources[id] == string )
		{
			found = true;
			break;
		}
	}
	if(!found)
	{
		if(id>=2000)
		{
			theDlg->Log("Error: too many string resources! (>=2000)");
			return 0;
		}
		m_new_resources.Add(string);
	}

	return id+m_base+1;
}

int StringResourceDll::AddXMLResource(CString string)
{
	ConvertNewlines(string);

	if(m_new_resources.GetSize() == 0 && m_new_xmlresources.GetSize() == 0 )
	{
		if(!FindDllNumber())
		{
			return -1;
		}
	}

	bool found = false;
	for(int id = 0;id < m_new_xmlresources.GetSize();id++)
	{
		if ( m_new_xmlresources[id] == string )
		{
			found = true;
			break;
		}
	}
	if ( !found )
	{
		m_new_xmlresources.Add(string);
	}
	return (id+2000)+m_base+1;
}

bool StringResourceDll::MakeResourceDLL()
{
	if(m_new_resources.GetSize() <= 0 && m_new_xmlresources.GetSize() <= 0)
		return false;

	CString DLLPath = theDlg->Directory + "\\EXE\\" + DestDllFileName;

	if(!SHCopyFile(theApp.AppDir + "\\template.dll",DLLPath))
	{
		MessageBox(NULL,"SHCopyFile failed in MakeResourceDLL: '" + theApp.AppDir + "\\template.dll" + "' to '" + DLLPath + "'","Error",MB_OK);
		theDlg->Log("Error: SHCopyFile failed in MakeResourceDLL: '" + theApp.AppDir + "\\template.dll" + "' to '" + DLLPath + "'");
		return false;
	}

	USES_CONVERSION;
	HANDLE resources_handle = BeginUpdateResourceW(A2CW(DLLPath.GetBuffer()),TRUE);
	DLLPath.ReleaseBuffer();

	if ( resources_handle == NULL )
	{
		CString tmp;
		tmp.FormatMessage("Error #%1!d!",GetLastError());
		AfxMessageBox(tmp);
		MessageBox(NULL,"BeginUpdateResource failed; possibly missing Unicode dll?","Error",MB_OK | MB_ICONHAND );
		theDlg->Log("Error: BeginUpdateResource failed; possibly missing Unicode dll?");
		return false;
	}

	BOOL no_error = TRUE;
	for(int i = 0; i<= m_new_resources.GetSize(); i+= 16 )
	{
		CString value[16];
		int buff_length = 0;
		for(int j=0;j<16;j++)
		{			
			value[j].Empty();
			if ( i == 0 && j == 0)
				buff_length ++;
			else
			{
				if ( i+j <= m_new_resources.GetSize() )
				{
					value[j] = m_new_resources[i+j-1];
					buff_length += 1 + value[j].GetLength() * 1;
				}
				else
					buff_length ++;
			}
		}

		if ( buff_length != 0 )
		{
			short *buffer = new short[buff_length];

			int index = 0;
			for(int j=0;j<16;j++)
			{
				if ( value[j].IsEmpty() )
				{
					buffer[index] = 0;
					index++;
				}
				else
				{
					OutputDebugString(value[j]);
					OutputDebugString("\n");

					int ssize = value[j].GetLength();
					BSTR b = value[j].AllocSysString();
					buffer[index] = (short)ssize;
					index++;
					memcpy(buffer+index,b,ssize*2);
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

			delete buffer;
		}
	}

	for(int i = 0; i< m_new_xmlresources.GetSize(); i++)
	{
		int buff_length = (m_new_xmlresources[i].GetLength());

		short *buffer = new short[buff_length];
		
		BSTR b = m_new_xmlresources[i].AllocSysString();
		//buffer[0] = (short)ssize;
		memcpy(buffer,b,buff_length*2);
		SysFreeString(b);

		no_error &= UpdateResourceW(
			resources_handle,  // update-file handle
			(LPCWSTR)23,   // address of resource type to update
			(LPCWSTR)(const unsigned short *)MAKEINTRESOURCE(i+1+2000), // address of resource name to update
			(unsigned short)MAKELANGID(LANG_NEUTRAL,SUBLANG_NEUTRAL) , // language identifier of resource
			(void *)buffer,  // address of resource data
			buff_length*2   // length of resource data, in bytes
			);

		if(i%60==0 && i < m_new_xmlresources.GetSize()-1)
		{
			no_error &= EndUpdateResourceW(resources_handle, FALSE );
			resources_handle = BeginUpdateResourceW(A2CW(DLLPath.GetBuffer()),FALSE);
			DLLPath.ReleaseBuffer();
		}

		delete buffer;
	}

	no_error &= EndUpdateResourceW(resources_handle, FALSE );
	if ( !no_error )
	{
		DWORD tmp = GetLastError();
		LPVOID lpMsgBuf;
		FormatMessage( 
			FORMAT_MESSAGE_ALLOCATE_BUFFER | 
			FORMAT_MESSAGE_FROM_SYSTEM | 
			FORMAT_MESSAGE_IGNORE_INSERTS,
			NULL,
			GetLastError(),
			MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // Default language
			(LPTSTR) &lpMsgBuf,
			0,
			NULL 
			);
		// Process any inserts in lpMsgBuf.
		// ...
		// Display the string.
		::MessageBox(NULL,"An error occured during the creation of the resource dll.","Error",MB_OK | MB_ICONHAND );
		MessageBox( NULL, (LPCTSTR)lpMsgBuf, "Error description:", MB_OK | MB_ICONINFORMATION );
		// Free the buffer.
		LocalFree( lpMsgBuf );

		return false;
	}		


	int LineNumber = 0;
	CStdioFile myFile;
	CFileException fileException;
	CStringArray FileBuffer;
	CString buffer;

	CString FLIni = theDlg->Directory + "\\EXE\\Freelancer.ini";

	if(!myFile.Open(FLIni,CFile::modeNoTruncate | CFile::modeRead | CFile::shareDenyNone,&fileException))
	{
		char buf[300];
		sprintf(buf, "Can't open file %s, error = %u\n",FLIni, fileException.m_cause );
		fileException.ReportError();
		LOGERROR(buf);
	}

	FileBuffer.RemoveAll();
	while(myFile.ReadString(buffer))
	{
		buffer.Trim();
		FileBuffer.Add(buffer);
	}
	myFile.Close();


	CStringArray TmpArray;
	TmpArray.Add("[Resources]");
	CModScript::FileSearch(TmpArray,FileBuffer,LineNumber);
	if(LineNumber <= 0)
	{
		LOGERROR("can't find [Resources] section in freelancer.ini!");
	}

	TmpArray.RemoveAll();
	TmpArray.Add("");
	CModScript::FileSearch(TmpArray,FileBuffer,LineNumber);
	if(LineNumber <= 0)
	{
		LOGERROR("can't find an empty line after the [Resources] section in freelancer.ini!");
	}
	FileBuffer.InsertAt(LineNumber,"DLL = " + DestDllFileName + " ;added by FLMM. DO NOT EDIT");



	char buf[400];
	strcpy(buf,FLIni.GetBuffer());
	FLIni.ReleaseBuffer();
	strcat(buf,".flmmbak");
	if(PathFileExists(FLIni.GetBuffer()) && !PathFileExists(buf))
	{
		FLIni.ReleaseBuffer();
		SHCopyFile(FLIni,buf);
	}
	else
	{
		FLIni.ReleaseBuffer();
	}


	MakeReadOnly(FLIni,false);

	if(!myFile.Open(FLIni,CFile::modeCreate | CStdioFile::modeWrite,&fileException))
	{
		char buf[300];
		sprintf(buf, "Can't open file %s, error = %u\n", FLIni, fileException.m_cause );
		fileException.ReportError();
		LOGERROR(buf);
	}
	for(int j=0;j<FileBuffer.GetCount();j++)
	{
		if(j==FileBuffer.GetCount()-1)
			myFile.WriteString(FileBuffer[j]);
		else
			myFile.WriteString(FileBuffer[j]+"\n");
	}
	myFile.Close();

	return true;
}

bool StringResourceDll::FindDllNumber()
{
	int LineNumber = 0,numDLLs = 0;
	CStdioFile myFile;
	CFileException fileException;
	CStringArray FileBuffer;
	CString buffer;

	CString FLIni = theDlg->Directory + "\\EXE\\Freelancer.ini";

	if(!myFile.Open(FLIni,CFile::modeNoTruncate | CFile::modeRead | CFile::shareDenyNone,&fileException))
	{
		char buf[300];
		sprintf(buf, "Can't open file %s, error = %u\n",FLIni, fileException.m_cause );
		fileException.ReportError();
		LOGERROR(buf);
	}

	FileBuffer.RemoveAll();
	while(myFile.ReadString(buffer))
	{
		buffer.Trim();
		FileBuffer.Add(buffer);
	}
	myFile.Close();


	CStringArray TmpArray;
	TmpArray.Add("[Resources]");

	CModScript::FileSearch(TmpArray,FileBuffer,LineNumber);

	if(LineNumber <= 0)
	{
		LOGERROR("unable to find '[Resources]' in freelancer.ini");
	}

	LineNumber++;
	while(FileBuffer[LineNumber++].Left(3).CompareNoCase("DLL") == 0)
		numDLLs++;

	switch(numDLLs)
	{
	case 5:
		m_base = 0x60000;
		break;
	case 6:
		m_base = 0x70000;
		break;
	case 7:
		m_base = 0x80000;
		break;
	case 8:
		m_base = 0x90000;
		break;
	case 9:
		m_base = 0xA0000;
		break;
	case 10:
		m_base = 0xB0000;
		break;
	case 11:
		m_base = 0xC0000;
		break;
	case 12:
		m_base = 0xD0000;
		break;
	case 13:
		m_base = 0xE0000;
		break;
	case 14:
		m_base = 0xF0000;
		break;
	default:
		LOGERROR("too many resource DLL's listed in freelancer.ini; deactivate some mods and try again");
	}

	CString Tmp;
	int i=1;
	while(true)
	{
		Tmp.FormatMessage(theDlg->Directory + "\\EXE\\flmm%1!d!.dll",i);
		if(!PathFileExists(Tmp.GetBuffer()))
		{
			Tmp.ReleaseBuffer();
			DestDllFileName.FormatMessage("flmm%1!d!.dll",i);
			break;
		}
		else
		{
			Tmp.ReleaseBuffer();
			i++;
		}
	}

	return true;
}

bool StringResourceDll::RemoveResourceDLL(void)
{
	if(!SHDeleteFile(theDlg->Directory + "\\EXE\\" + DestDllFileName))
	{
		MessageBox(NULL,"SHDeleteFile failed in RemoveResourceDLL: '" + theDlg->Directory + "\\EXE\\" + DestDllFileName + "'","Error",MB_OK);
		theDlg->Log("SHDeleteFile failed in RemoveResourceDLL: '" + theDlg->Directory + "\\EXE\\" + DestDllFileName + "'");
		return false;
	}

	int LineNumber = 0;
	CStdioFile myFile;
	CFileException fileException;
	CStringArray FileBuffer;
	CString buffer;

	CString FLIni = theDlg->Directory + "\\EXE\\Freelancer.ini";

	char tmp[300];
	strcpy(tmp,FLIni.GetBuffer());
	FLIni.ReleaseBuffer();
	strcat(tmp,".flmmbak");
	if(PathFileExists(tmp))
	{
		SHDeleteFile(FLIni);
		if(!SHRenameFile(tmp,FLIni))
		{
			LOGERROR("SHRenameFile failed ('" + tmp + "' to '" + FLIni + "')");
		}
	}
	CModScript::IgnoreFiles.AddTail(FLIni.MakeLower());

	return true;
}

void StringResourceDll::ConvertNewlines(CString &string)
{
	//int pos = string.Find("\\n");
	string.Replace("\\n","\n");
	//while(pos >= 0)
	//{
	//	string = string.Left(pos) + string.Mid(pos+2);
	//	pos = string.Find("\\n");
	//}
}
