// ProgressDlg.cpp : implementation file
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
#include "ProgressDlg.h"


// CProgressDlg dialog

IMPLEMENT_DYNAMIC(CProgressDlg, CDialog)
CProgressDlg::CProgressDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CProgressDlg::IDD, pParent)
{
}

CProgressDlg::~CProgressDlg()
{
}

void CProgressDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_UNZIPPROGRESS, ProgressCtrl);
	DDX_Control(pDX, IDC_INFO, InfoCtrl);
	DDX_Control(pDX, IDC_PROGRESSTEXT, ProgressText);
}


BEGIN_MESSAGE_MAP(CProgressDlg, CDialog)
	ON_WM_TIMER()
END_MESSAGE_MAP()


// CProgressDlg message handlers
void CProgressDlg::OnCancel()
{
	cancelled = true;
}

BOOL CProgressDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	cancelled = finished = false;
	SetTimer(1, 100, 0);

	return TRUE;
}

BOOL CProgressDlg::DestroyWindow()
{
	KillTimer(1);

	return CDialog::DestroyWindow();
}

void CProgressDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == 1)
	{
		if (finished)
			EndDialog((cancelled) ? IDCANCEL : IDOK);
		return;
	}

	CDialog::OnTimer(nIDEvent);
}
