// ModInformationDlg.cpp : implementation file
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
#include "ModInformationDlg.h"
#include ".\modinformationdlg.h"


// CModInformationDlg dialog

IMPLEMENT_DYNAMIC(CModInformationDlg, CDialog)
CModInformationDlg::CModInformationDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CModInformationDlg::IDD, pParent)
	, HeaderText(_T(""))
	, InfoText(_T(""))
	, QuestionText(_T(""))
{
}

CModInformationDlg::~CModInformationDlg()
{
}

void CModInformationDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_MODINFOTEXT1, HeaderText);
	DDX_Text(pDX, IDC_MODINFOEDIT1, InfoText);
	DDX_Text(pDX, IDC_INFOQUESTION, QuestionText);
}


BEGIN_MESSAGE_MAP(CModInformationDlg, CDialog)
END_MESSAGE_MAP()


// CModInformationDlg message handlers

BOOL CModInformationDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	if(!infoBuf)
		return TRUE;

	int loc = infoBuf.Find('\n');
	if(loc >= 0)
	{
		HeaderText = infoBuf.Left(loc-1);
		int loc2 = infoBuf.Find('\n',loc+1);
		if(loc2 >= 0)
		{
			QuestionText = infoBuf.Mid(loc+1,loc2-loc-2);
			InfoText = infoBuf.Mid(loc2+1);
		}
	}
	UpdateData(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}
