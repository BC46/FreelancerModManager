// FLModManager.cpp : Defines the class behaviors for the application.
//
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
#include "FLModManager.h"
#include "FLModManagerDlg.h"
#include "..\ZipArchive\ZipArchive.h"
#include "Shlwapi.h"
#include "IGRegistry.h"
#include "MultiTimer.h"
#include <Winuser.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

HMODULE LoadUnicowsProc(void);

#ifdef _cplusplus
extern "C" {
#endif
extern FARPROC _PfnLoadUnicows = (FARPROC) &LoadUnicowsProc;
#ifdef _cplusplus
}
#endif


HMODULE LoadUnicowsProc(void)
{
    return(LoadLibraryA("unicows.dll"));
}


// CFLModManagerApp

BEGIN_MESSAGE_MAP(CFLModManagerApp, CWinApp)
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()


// CFLModManagerApp construction

CFLModManagerApp::CFLModManagerApp():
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
	if ( CSingleInstance::Create (_T("BB61ED5C-CFBC-4216-934D-7A1BF4F224B5"))== FALSE )
		return FALSE;

	// InitCommonControls() is required on Windows XP if an application
	// manifest specifies use of ComCtl32.dll version 6 or later to enable
	// visual styles.  Otherwise, any window creation will fail.
	InitCommonControls();
	CWinApp::InitInstance();

	free((void*)m_pszRegistryKey);
	//Change the name of the .INI file.
	//The CWinApp destructor will free the memory.
	m_pszRegistryKey=_tcsdup(_T("Freelancer Mod Manager"));

	HANDLE hMutex = CreateMutex(NULL,FALSE,"Local\\FLMM");
	if(GetLastError() == ERROR_ALREADY_EXISTS)
	{
		AfxMessageBox("Another instance of Freelancer Mod Manager is running.\n\nClick 'OK' once you've closed all other instances of FLMM.");
	}



	char buf[300];
	CString tmp;
	GetModuleFileName(NULL,buf,300);
	tmp = buf;
	int pos = tmp.ReverseFind('\\');
	if(pos >= 0)
	{
		tmp = tmp.Left(pos);
	}
	SetCurrentDirectory(tmp.GetBuffer());
	tmp.ReleaseBuffer();
	AppDir = tmp;

	//int *iPtr = 0;
	//*iPtr = 0;
	/*
	// alpha check, don't foget to remove!
	DWORD nSize; 
	char user_name[255]; 
	char user_tmp[255];
	strcpy (user_tmp,"G");
	strcat (user_tmp,"n");
	strcat (user_tmp,"R");
	puts(user_tmp);
	nSize = sizeof(user_name); 
	GetUserName(user_name, &nSize);
	//if(strcmp(user_name, user_tmp) == 0)
//	{
	*/
		dlg = new CFLModManagerDlg();
		m_pMainWnd = dlg;
		theDlg = dlg;
		dlg->Create(IDD_FLMODMANAGER_DIALOG);
//	}
/*
	CFLModManagerDlg dlg;
	m_pMainWnd = &dlg;
	theDlg = &dlg;
	INT_PTR nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with OK
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with Cancel
	}

	ReleaseMutex(hMutex);
	TIMER_DUMP("FLMM_Log.txt", SORT_CALLORDER)
*/
	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return TRUE;
}

void CFLModManagerApp::WakeUp (LPCTSTR aCommandLine ) const
{
   // Call parent class to handle the basic
   // functionality, (set foreground)
   CSingleInstance::WakeUp ( aCommandLine ) ;       
 
   // Process command line, for this sample send
   // new command line to the dialog
   if ( theDlg )
   {
		char *tmpchar = new char[501];
		strcpy(tmpchar,aCommandLine);
		theDlg->PostMessage(FLMM_PROCESSCMDLINE,(WPARAM)tmpchar,NULL);
   }
}

void CreateNewDirectories(CString Path, bool MarkNewFolders)
{
	int pos1 = 0,pos2 = 0;
	while(true)
	{
		pos1 = Path.Find("\\",pos1);
		if(pos1 < 0)
			break;
		pos2 = Path.Find("\\",pos1+1);
		if(pos2 < 0)
			break;

		if(!PathFileExists(Path.Left(pos2)))
		{
			CreateDirectory(Path.Left(pos2),NULL);
			if(MarkNewFolders)
			{
				CFile myFile;
				if(myFile.Open(Path.Left(pos2) + "\\autodeletefolder.flmmbak",CFile::modeCreate,NULL))
					myFile.Close();
			}
		}
		pos1++;
	}
}

bool SHCopyFile(CString ExistingFile, CString NewFile, bool MarkNewFolders)
{
	TIME_SCOPE("SHCopyFile");

	CreateNewDirectories(NewFile, MarkNewFolders);
/*
	SHFILEOPSTRUCT FileOp;
	ZeroMemory ( &FileOp, sizeof ( FileOp ) );
	if(theDlg != NULL)
		FileOp.hwnd = theDlg->m_hWnd;
	FileOp.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI;
	FileOp.wFunc = FO_COPY;

	FileOp.pFrom = new char[300];
	memset((void*)FileOp.pFrom,0,300);
	strcpy((char*)FileOp.pFrom,ExistingFile.GetBuffer());

	FileOp.pTo = new char[300];
	memset((void*)FileOp.pTo,0,300);
	strcpy((char*)FileOp.pTo,NewFile.GetBuffer());

	int RetVal = SHFileOperation(&FileOp);
	delete[] FileOp.pFrom;
	delete[] FileOp.pTo;
*/
	MakeReadOnly(NewFile,false);
	TIMER_START("SHCopyFile_SHFileOperation")
	bool RetBool = CopyFile(ExistingFile.GetBuffer(),NewFile.GetBuffer(),FALSE);
	TIMER_STOP("SHCopyFile_SHFileOperation")

	return RetBool;
}

bool SHMoveFile(CString ExistingFile, CString NewFile, bool MarkNewFolders)
{
	TIME_SCOPE("SHMoveFile");
	SHFILEOPSTRUCT FileOp;
	ZeroMemory ( &FileOp, sizeof ( FileOp ) );
	if(theDlg != NULL)
		FileOp.hwnd = theDlg->m_hWnd;
	FileOp.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI;
	FileOp.wFunc = FO_MOVE;

	CreateNewDirectories(NewFile, MarkNewFolders);

	FileOp.pFrom = new char[300];
	memset((void*)FileOp.pFrom,0,300);
	strcpy((char*)FileOp.pFrom,ExistingFile.GetBuffer());

	FileOp.pTo = new char[300];
	memset((void*)FileOp.pTo,0,300);
	strcpy((char*)FileOp.pTo,NewFile.GetBuffer());

	int RetVal = SHFileOperation(&FileOp);

	delete[] FileOp.pFrom;
	delete[] FileOp.pTo;
	return RetVal == 0;
}

bool SHRenameFile(CString ExistingFile, CString NewFile)
{
	TIME_SCOPE("SHRenameFile");

	CreateNewDirectories(NewFile);
/*
	SHFILEOPSTRUCT FileOp;
	ZeroMemory ( &FileOp, sizeof ( FileOp ) );
	if(theDlg != NULL)
		FileOp.hwnd = theDlg->m_hWnd;
	FileOp.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI;
	FileOp.wFunc = FO_RENAME;

	FileOp.pFrom = new char[300];
	memset((void*)FileOp.pFrom,0,300);
	strcpy((char*)FileOp.pFrom,ExistingFile.GetBuffer());

	FileOp.pTo = new char[300];
	memset((void*)FileOp.pTo,0,300);
	strcpy((char*)FileOp.pTo,NewFile.GetBuffer());

	int RetVal = SHFileOperation(&FileOp);

	delete[] FileOp.pFrom;
	delete[] FileOp.pTo;
*/
	return MoveFile(ExistingFile.GetBuffer(), NewFile.GetBuffer());
}

bool SHDeleteFile(CString ExistingFile, bool UseShellFunction)
{
	TIME_SCOPE("SHDeleteFile");
	
	bool RetBool;
	if(UseShellFunction)
	{
		SHFILEOPSTRUCT FileOp;
		ZeroMemory ( &FileOp, sizeof ( FileOp ) );
		if(theDlg != NULL)
			FileOp.hwnd = theDlg->m_hWnd;
		FileOp.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI;
		FileOp.wFunc = FO_DELETE;

		FileOp.pFrom = new char[300];
		memset((void*)FileOp.pFrom, 0, 300);
		strcpy((char*)FileOp.pFrom, ExistingFile.GetBuffer());

		RetBool = !SHFileOperation(&FileOp);
		delete[] FileOp.pFrom;
	}
	else
	{
		MakeReadOnly(ExistingFile,false);
		RetBool = DeleteFile(ExistingFile.GetBuffer());
	}

	if(!RetBool)
		return false;

	CFileFind finder;
	CString tmp;
	int pos = -1;
	CString CurDir = ExistingFile;

	LPSTR AppPath = new char[300];
	GetCurrentDirectory(300,AppPath);

	while(true)
	{
		bool DeleteFolder = false;

		pos = CurDir.ReverseFind('\\');
		if(pos < 0)
			break;
		CurDir = CurDir.Left(pos);
		SetCurrentDirectory(CurDir.GetBuffer());
		BOOL bWorking = finder.FindFile("*.*");

		while (bWorking)
		{
			bWorking = finder.FindNextFile();

			// skip . and .. files; otherwise, we'd
			// recur infinitely!
			if (finder.IsDots())
				continue;
			// if it's a directory, recursively search it
			else if (finder.IsDirectory())
			{
				DeleteFolder = false;
				break;
			}
			else if(finder.GetFileName() == "autodeletefolder.flmmbak")
			{
				DeleteFolder = true;
			}
			else
			{
				DeleteFolder = false;
				break;
			}
		}

		finder.Close();

		if(DeleteFolder)
		{
			SetCurrentDirectory(theApp.AppDir.GetBuffer());
			int tmp2 = MAX_PATH;
			tmp = CurDir + "\\autodeletefolder.flmmbak";
			DeleteFile(tmp.GetBuffer());
			if(!RemoveDirectory(CurDir.GetBuffer()))
				OutputDebugString("Unable to remove a directory\n");
		}
		else
			break;
	}

	if(AppPath)
	{
		SetCurrentDirectory(AppPath);
		delete AppPath;
	}

	return true;
}

void MakeReadOnly(CString Filename,bool ReadOnly)
{
	CFileStatus status;
	CFile::GetStatus(Filename.GetBuffer(), status);

	if(ReadOnly)
	{
		if(status.m_attribute & 0x01)
			return;
		status.m_attribute |= 0x01;
	}
	else
	{
		if(!(status.m_attribute & 0x01))
			return;
		status.m_attribute &= ~0x01;
	}

	try
	{
		CFile::SetStatus(Filename.GetBuffer(), status);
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

	CFile::GetStatus(Filename.GetBuffer(),status );

	return status.m_attribute & 0x01;
}

bool FilesEqual(CString filename1, CString filename2)
{
	CFileStatus status1, status2;

	if(!CFile::GetStatus(filename1.GetBuffer(), status1) || !CFile::GetStatus(filename2.GetBuffer(), status2))
		return false;

	return status1.m_mtime == status2.m_mtime;
}

bool IsDirectoryEmpty(CString Path)
{
	bool Empty = true;
	CFileFind finder;

	LPSTR AppPath = new char[300];
	GetCurrentDirectory(300,AppPath);

	SetCurrentDirectory(Path.GetBuffer());

	BOOL bWorking = finder.FindFile("*.*");
	while (bWorking)
	{
		bWorking = finder.FindNextFile();

		// skip . and .. files; otherwise, we'd
		// recur infinitely!
		if (finder.IsDots())
			continue;
		else
		{
			Empty = false;
			break;
		}
	}
	finder.Close();

	SetCurrentDirectory(AppPath);
	delete AppPath;

	return Empty;
}

bool CompareStringArrays(CStringArray &SA1, CStringArray &SA2)
{
	if(SA1.GetCount() != SA2.GetCount())
		return false;

	for(int i=0;i<SA1.GetCount();i++)
		if(SA1[i] != SA2[i])
			return false;

	return true;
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

int CFLModManagerApp::ExitInstance()
{
	CWinApp::ExitInstance();

	return AppRetVal;
}

bool CFLModManagerApp::IsFreelancerRunning()
{
	CWnd *FLWindow = CWnd::FindWindow(_T("Freelancer"),NULL);
	if(FLWindow)
	{
		//WINDOWINFO WI;
		//WI.cbSize = sizeof(WINDOWINFO);
		//FLWindow->GetWindowInfo(&WI);
		
		return true;
	}

	return false;
}

bool CFLModManagerApp::IsFLServerRunning()
{
	CWnd *FLWindow = CWnd::FindWindow(NULL, _T("FLServer - Version 1.0 Build 11 - FLServer"));
	return FLWindow != NULL;
}