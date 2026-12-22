// Freelancer Mod Manager
// Copyright (C) 2009 Kevin 'Crazy' Köllner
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


// CModUpdater
class CModUpdater
{
public:
	CModUpdater(void);
	~CModUpdater(void);

	bool Download(CString url, CString path);
	bool UpdateMod(int CurSel, bool stealth = false);
	void CleanUp(CString path);
	bool CreateStruct(int CurSel);
	void ScanFolder(CString path);
	bool VerifyFile(int CurSel, CString path, CString hash, CString filename, bool stealth = false);
	bool CheckForUpdate(int CurSel);

	CWnd Wnd;
	CModScript ModScript[MAX_NUM_MODS];

protected:
	CString GetHash(CString path);
	CStdioFile myFile;

};
