// FLModManager.h : main header file for the application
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

#pragma once

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#define FLMM_VERSION 2.0

#include "resource.h"		// main symbols
#include "singleinstance.h"
#include "FLModManagerDlg.h"

// CFLModManagerApp:
// See FLModManager.cpp for the implementation of this class
//

class CFLModManagerApp : public CWinApp, public CSingleInstance
{
public:
	CFLModManagerApp();

	virtual void WakeUp(LPCTSTR aCommandLine) const;

	CFLModManagerDlg *dlg;
	CString AppDir;
	int AppRetVal;
// Overrides
public:
	virtual BOOL InitInstance();
	bool IsFreelancerRunning();
	bool IsFLServerRunning();

// Implementation

	DECLARE_MESSAGE_MAP()
	virtual int ExitInstance();
};

void CreateNewDirectories(CString Path, bool MarkNewFolders = true);
void RemoveNewDirectories(CString Path);
bool SHCopyFile(CString ExistingFile,CString NewFile, bool MarkNewFolders = true, bool HardLink = false);
bool SHMoveFile(CString ExistingFile,CString NewFile, bool MarkNewFolders);
bool SHRenameFile(CString ExistingFile,CString NewFile, bool MarkNewFolders = true);
bool SHDeleteFile(CString ExistingFile, bool UseShellFunction = false);
void MakeReadOnly(CString Filename,bool ReadOnly = true);
bool IsReadOnly(CString Filename);
bool FilesEqual(CString filename1, CString filename2);
bool IsDirectoryEmpty(CString Path);

bool CompareStringArrays(CStringArray &SA1, CStringArray &SA2);
void SortStringArray(CStringArray& SA);

CString ItoCS(int Int);
CString DtoCS(double D);
int ToInt(const CString& String);
double ToDouble(const CString& String);

int CountFileLines(const CString& Filename);

extern CFLModManagerApp theApp;
