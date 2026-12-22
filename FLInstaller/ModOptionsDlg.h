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

#include "..\COptionTree\OptionTree.h"
#include "afxcmn.h"

// CModOptionsDlg dialog

class CModOptionsDlg : public CDialog
{
	DECLARE_DYNAMIC(CModOptionsDlg)

public:
	CModOptionsDlg(CWnd* pParent = NULL, CModScript *MS = NULL);   // standard constructor
	virtual ~CModOptionsDlg();

// Dialog Data
	enum { IDD = IDD_MODOPTIONS };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	CModScript *ModScript;
	COptionTree OptionTree;
	CPtrArray ComboBox, CheckBox;

	DECLARE_MESSAGE_MAP()
	virtual void OnOK();
	virtual BOOL OnInitDialog();
};
