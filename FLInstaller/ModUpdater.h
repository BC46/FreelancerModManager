// Freelancer Mod Manager
// Copyright (C) 2011 Kevin 'Crazy' Köllner, Jason Hood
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
#include "ProgressDlg.h"
#include <curl/curl.h>
#include "ModScript.h"

// CModUpdater
class CModUpdater
{
public:
	CModUpdater(void);
	~CModUpdater(void);

	bool Download(CString url, CString path, bool resume = false);
	double UpdateMod(int CurSel, bool stealth = false);
	bool UpdateMod();
	double CreateStruct(int CurSel, int& deletedCnt, int& addedCnt, int& modifiedCnt);
	void ScanFolder(CString path);
	bool CheckForUpdate(int CurSel);

	static UINT UpdateThread(void* pParam);
	static int Progress(void* clientp, double dltotal, double dlnow, double, double);
	CProgressDlg* ProgressDlg;
	long StartPos;

protected:
	CModScript* ModScript;
	bool bStealth;
	double version;
	CStringArray FileList;
	CURL* easyhandle;
};
