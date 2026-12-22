// FLModManager.cpp : Defines the class behaviors for the application.
//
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

#include "stdafx.h"
#include "FLModManager.h"
#include "FLModManagerDlg.h"
#include "MultiTimer.h"
#include <curl/curl.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CFLModManagerApp

BEGIN_MESSAGE_MAP(CFLModManagerApp, CWinApp)
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()


// CFLModManagerApp construction

CFLModManagerApp::CFLModManagerApp():
	CWinApp("Freelancer Mod Manager"),
	AppRetVal(0)
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}


// The one and only CFLModManagerApp object

CFLModManagerApp theApp;


// CFLModManagerApp initialization

BOOL CFLModManagerApp::InitInstance()
{
	if (!CSingleInstance::Create("BB61ED5C-CFBC-4216-934D-7A1BF4F224B5"))
		return FALSE;

	// InitCommonControls() is required on Windows XP if an application
	// manifest specifies use of ComCtl32.dll version 6 or later to enable
	// visual styles.  Otherwise, any window creation will fail.
	InitCommonControls();
	CWinApp::InitInstance();

	//Change the name of the .INI file.
	SetRegistryKey("Freelancer Mod Manager");

	CreateMutex(NULL,FALSE,"Local\\FLMM");
	if (GetLastError() == ERROR_ALREADY_EXISTS)
	{
		AfxMessageBox("Another instance of Freelancer Mod Manager is running.\n\nClick 'OK' once you've closed all other instances of FLMM.");
	}

	curl_global_init(CURL_GLOBAL_ALL);

	char buf[MAX_PATH];
	GetModuleFileName(NULL,buf,MAX_PATH);
	AppDir = buf;
	AppDir.Truncate(AppDir.ReverseFind('\\')+1);
	SetCurrentDirectory(AppDir);

	dlg = new CFLModManagerDlg();
	m_pMainWnd = dlg;
	theDlg = dlg;
	dlg->Create(IDD_FLMODMANAGER_DIALOG);

	return TRUE;
}

int CFLModManagerApp::ExitInstance()
{
	CWinApp::ExitInstance();

	curl_global_cleanup();

	TIMER_DUMP("FLMM_log.txt", SORT_TIMES);
	TIMER_DUMP_FILE("FLMM_log.txt", SORT_CALLORDER, FILE_APPEND);

	return AppRetVal;
}

bool CFLModManagerApp::IsFreelancerRunning()
{
	CWnd *FLWindow = CWnd::FindWindow(_T("Freelancer"),NULL);
	return FLWindow != NULL;
}

bool CFLModManagerApp::IsFLServerRunning()
{
	CWnd *FLWindow = CWnd::FindWindow(NULL, _T("FLServer - Version 1.0 Build 11 - FLServer"));
	return FLWindow != NULL;
}

void CFLModManagerApp::WakeUp(LPCTSTR aCommandLine) const
{
	// Call parent class to handle the basic
	// functionality (set foreground)
	CSingleInstance::WakeUp(aCommandLine);

	// Process command line, for this sample send
	// new command line to the dialog
	if (theDlg)
	{
		char* tmpchar = _strdup(aCommandLine);
		theDlg->PostMessage(FLMM_PROCESSCMDLINE,(WPARAM)tmpchar,NULL);
	}
}

void CreateNewDirectories(CString Path, bool MarkNewFolders)
{
	int pos1, pos2;

	pos1 = Path.ReverseFind('\\');
	if (pos1 < 0 || PathFileExists(Path.Left(pos1)))
		return;

	bool created = false;
	pos1 = Path.Find('\\');
	while (true)
	{
		pos2 = Path.Find('\\', ++pos1);
		if (pos2 < 0)
			break;
		pos1 = pos2;

		CString path = Path.Left(pos2);
		if (created || !PathFileExists(path))
		{
			created = true;
			CreateDirectory(path, NULL);
			if (MarkNewFolders)
			{
				CloseHandle(CreateFile(path + "\\autodeletefolder.flmmbak",
										GENERIC_WRITE, 0, NULL,
										CREATE_NEW, FILE_ATTRIBUTE_HIDDEN,
										NULL));
			}
		}
	}
}

void RemoveNewDirectories(CString Path)
{
	CFileFind finder;
	int pos;

	CUIntArray seps;
	pos = 0;
	while (true)
	{
		pos = Path.Find('\\', pos);
		if (pos < 0)
			break;
		seps.Add(pos++);
	}
	for (int i = seps.GetCount(); --i >= 0;)
	{
		Path.Truncate(seps[i]);
		if (!PathFileExists(Path + "\\autodeletefolder.flmmbak"))
			return;

		BOOL bWorking = finder.FindFile(Path + "\\*");
		while (bWorking)
		{
			bWorking = finder.FindNextFile();

			if (finder.IsDots())
				continue;

			if (finder.GetFileName() != "autodeletefolder.flmmbak")
				return;
		}
		finder.Close();

		DeleteFile(Path + "\\autodeletefolder.flmmbak");
		if (!RemoveDirectory(Path))
		{
			OutputDebugString("Unable to remove '" + Path + "'.\n");
			return;
		}
	}
}

bool SHCopyFile(CString ExistingFile, CString NewFile, bool MarkNewFolders, bool HardLink)
{
	CreateNewDirectories(NewFile, MarkNewFolders);

	MakeReadOnly(NewFile,false);

	bool RetBool;
	if (HardLink)
	{
		DeleteFile(NewFile);
		RetBool = CreateHardLink(NewFile,ExistingFile,NULL);
		if (!RetBool)
			RetBool = CopyFile(ExistingFile,NewFile,FALSE);
	}
	else
		RetBool = CopyFile(ExistingFile,NewFile,FALSE);

	return RetBool;
}

bool SHMoveFile(CString ExistingFile, CString NewFile, bool MarkNewFolders)
{
	CreateNewDirectories(NewFile, MarkNewFolders);

	SHFILEOPSTRUCT FileOp;
	ZeroMemory ( &FileOp, sizeof ( FileOp ) );
	if (theDlg != NULL)
		FileOp.hwnd = theDlg->m_hWnd;
	FileOp.fFlags = FOF_FILESONLY | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
	FileOp.wFunc = FO_MOVE;

	ExistingFile += '\0';
	FileOp.pFrom = ExistingFile;

	NewFile += '\0';
	FileOp.pTo = NewFile;

	bool RetVal = !SHFileOperation(&FileOp);

	if (RetVal)
		RemoveNewDirectories(ExistingFile);

	return RetVal;
}

bool SHRenameFile(CString ExistingFile, CString NewFile, bool MarkNewFolders)
{
	CreateNewDirectories(NewFile, MarkNewFolders);

	bool RetVal = MoveFile(ExistingFile, NewFile);

	if (RetVal)
		RemoveNewDirectories(ExistingFile);

	return RetVal;
}

bool SHDeleteFile(CString ExistingFile, bool UseShellFunction)
{
	bool RetBool;
	if (UseShellFunction)
	{
		SHFILEOPSTRUCT FileOp;
		ZeroMemory ( &FileOp, sizeof ( FileOp ) );
		if (theDlg != NULL)
			FileOp.hwnd = theDlg->m_hWnd;
		FileOp.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
		FileOp.wFunc = FO_DELETE;

		ExistingFile += '\0';
		FileOp.pFrom = ExistingFile;

		RetBool = !SHFileOperation(&FileOp);
	}
	else
	{
		MakeReadOnly(ExistingFile,false);
		RetBool = DeleteFile(ExistingFile);
	}

	if (RetBool)
		RemoveNewDirectories(ExistingFile);

	return RetBool;
}

void MakeReadOnly(CString Filename,bool ReadOnly)
{
	CFileStatus status;
	CFile::GetStatus(Filename, status);

	if (ReadOnly)
	{
		if (status.m_attribute & 0x01)
			return;
		status.m_attribute |= 0x01;
	}
	else
	{
		if (!(status.m_attribute & 0x01))
			return;
		status.m_attribute &= ~0x01;
	}

	try
	{
		CFile::SetStatus(Filename, status);
	}
	catch(CFileException *pEx)
	{
		//pEx->ReportError();
		pEx->Delete();
	}
}

bool IsReadOnly(CString Filename)
{
	CFileStatus status;

	CFile::GetStatus(Filename,status );

	return status.m_attribute & 0x01;
}

bool FilesEqual(CString filename1, CString filename2)
{
	CFileStatus status1, status2;

	if (!CFile::GetStatus(filename1, status1) || !CFile::GetStatus(filename2, status2))
		return false;

	return status1.m_mtime == status2.m_mtime;
}

bool IsDirectoryEmpty(CString Path)
{
	bool Empty = true;
	CFileFind finder;

	BOOL bWorking = finder.FindFile(Path + "\\*");
	while (bWorking)
	{
		bWorking = finder.FindNextFile();

		if (!finder.IsDots())
			return false;
	}
	return true;
}

bool CompareStringArrays(CStringArray &SA1, CStringArray &SA2)
{
	if (SA1.GetCount() != SA2.GetCount())
		return false;

	for (int i=0;i<SA1.GetCount();i++)
		if (SA1[i].CompareNoCase(SA2[i]) != 0)
			return false;

	return true;
}

void SortStringArray(CStringArray& SA)
{
	// This was originally a bubble sort, which was fine for the small number of
	// resource DLLs and scripts, but I now sort the entire mod file list, so
	// switch to a Shell sort.
	for (int h = SA.GetCount(); h > 1;)
	{
		h = (h < 5) ? 1 : (h * 5 - 1) / 11;
		for (int i = h; i < SA.GetCount(); i++)
		{
			CString tmp = SA[i];
			int j = i;
			while (j >= h && tmp.CompareNoCase(SA[j-h]) < 0)
			{
				SA[j] = SA[j-h];
				j -= h;
			}
			SA[j] = tmp;
		}
	}
}

CString ItoCS(int Int)
{
	CString Tmp;
	Tmp.Format("%d",Int);
	return Tmp;
}

CString DtoCS(double D)
{
	CString Tmp;
	Tmp.Format("%.2f",D);
	return Tmp;
}

int ToInt(const CString& String)
{
	return atoi(String);
}

double ToDouble(const CString& String)
{
	return atof(String);
}

int CountFileLines(const CString& FileName)
{
	CFile myFile;
	if (!myFile.Open(FileName, CFile::modeRead | CFile::shareDenyNone))
		return 0;

	int size = (int)myFile.GetLength();
	if (size == 0)
	{
		myFile.Close();
		return 0;
	}
	
	char* buf = new char[size];
	myFile.Read(buf, size);
	myFile.Close();

	int lines = 0;
	char* start = buf;
	char* bufend = buf+size;
	while (true)
	{
		lines++;
		char* nl = (char*)memchr(start, '\n', bufend - start);
		if (nl == NULL || ++nl >= bufend)
			break;
		start = nl;
	}
	delete[] buf;
	return lines;
}
