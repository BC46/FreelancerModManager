// ModListCtrl.cpp : implementation file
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
#include "ModListCtrl.h"


// CModListCtrl

IMPLEMENT_DYNAMIC(CModListCtrl, CListCtrl)
CModListCtrl::CModListCtrl()
{
}

CModListCtrl::~CModListCtrl()
{
}


BEGIN_MESSAGE_MAP(CModListCtrl, CListCtrl)
	ON_WM_DROPFILES()
END_MESSAGE_MAP()



// CModListCtrl message handlers


void CModListCtrl::OnDropFiles(HDROP hDropInfo)
{
	UINT nNumFilesDropped = DragQueryFile(hDropInfo, 0xFFFFFFFF, NULL, 0);

	theDlg->ActivateTopParent();

	TCHAR szFilename[MAX_PATH + 1];
	for (UINT nFile = 0 ; nFile < nNumFilesDropped; nFile++)
	{
		DragQueryFile(hDropInfo, nFile, szFilename, MAX_PATH + 1);

		if(nFile+1 == nNumFilesDropped)
			theDlg->InstallMod(szFilename);
		else
			theDlg->InstallMod(szFilename,false);
	}

	DragFinish(hDropInfo);

	CListCtrl::OnDropFiles(hDropInfo);
}
