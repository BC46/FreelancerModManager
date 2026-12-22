// ModOptionsDlg.cpp : implementation file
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
#include "ModOptionsDlg.h"
#include ".\modoptionsdlg.h"


// CModOptionsDlg dialog

IMPLEMENT_DYNAMIC(CModOptionsDlg, CDialog)
CModOptionsDlg::CModOptionsDlg(CWnd* pParent /*=NULL*/, CModScript *MS)
	: CDialog(CModOptionsDlg::IDD, pParent)
{
	ModScript = MS;
}

CModOptionsDlg::~CModOptionsDlg()
{
}

void CModOptionsDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//DDX_Control(pDX, IDC_TREE1, OptionTree);
}


BEGIN_MESSAGE_MAP(CModOptionsDlg, CDialog)
END_MESSAGE_MAP()


// CModOptionsDlg message handlers

void CModOptionsDlg::OnOK()
{
	for(int i=0;i<ComboBox.GetCount();i++)
	{
		CComboBox *aComboBox = (CComboBox*)ComboBox[i];
		ModScript->ModOption[i].selectedItem = (int)aComboBox->GetItemData(aComboBox->GetCurSel());
	}


	CDialog::OnOK();
}

BOOL CModOptionsDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Declare variables
    CRect rcClient;
    DWORD dwStyle, dwOptions;
    
    // Get the clients rectangle
	GetDlgItem(IDC_OPTIONTREELOC)->GetClientRect(&rcClient);
    //rcClient.left = 7;
	//rcClient.top = 7;
	//rcClient.right = 280;
	//rcClient.bottom = 158;
    
    // Setup the window style
    dwStyle = WS_CHILD | WS_VISIBLE;

    // Setup the tree options 
    dwOptions =  OT_OPTIONS_SHADEEXPANDCOLUMN | OT_OPTIONS_SHADEROOTITEMS;

    // Create tree options
    if (OptionTree.Create(dwStyle, rcClient, this, dwOptions, IDC_TREE1) == FALSE)
    {
        TRACE0("Failed to create options control.\r\n");
        return FALSE;
    }


	COptionTreeItem *otiRoot = NULL;
	COptionTreeItemComboBox *otiCombo = NULL;

	otiRoot = OptionTree.InsertItem(new COptionTreeItem());
	otiRoot->SetLabelText(_T("Mod Options"));
	//otiRoot->SetInfoText(_T("These are examples of combo box items."));
	otiRoot->Expand();

	for(int i=0;i<ModScript->ModOption.GetCount();i++)
	{
		otiCombo = (COptionTreeItemComboBox*)OptionTree.InsertItem(new COptionTreeItemComboBox(), otiRoot);
		otiCombo->SetLabelText(ModScript->ModOption[i].Name);
		//otiCombo->SetInfoText("test");

		if(otiCombo->CreateComboItem(NULL) == TRUE)
		{
			for(int j=0;j<ModScript->ModOption[i].Item.GetCount();j++)
			{
				int id = otiCombo->AddString(ModScript->ModOption[i].Item[j].Name);
				if(id >= 0)
					otiCombo->SetItemData(id,ModScript->ModOption[i].Item[j].Id);
			}
			otiCombo->SetCurSel(0);

			ComboBox.Add((void*)otiCombo);
		}
	}

	OptionTree.SetColumn(350);

/*
	DWORD dwStyle;
	CRect rc;

	// PTS_NOTIFY - CPropTree will send notification messages to the parent window
	dwStyle = WS_CHILD|WS_VISIBLE|PTS_NOTIFY;

	// Init the control's size to cover the entire client area
	GetClientRect(rc);

	// Create CPropTree control
	PropTree.Create(dwStyle, rc, this, IDC_TREE1);
*/
/*
	CPropTreeItem* pRoot;

	pRoot = PropTree.InsertItem(new CPropTreeItem());
	pRoot->SetLabelText("Properties");
	pRoot->SetInfoText("This is a root level item");
	pRoot->Expand(); // have this item expanded by default


	CPropTreeItemCombo* pCombo;

	pCombo = (CPropTreeItemCombo*)PropTree.InsertItem(new CPropTreeItemCombo(), pRoot);
	pCombo->SetLabelText("Combo Item");
	pCombo->SetInfoText("This is a TRUE/FALSE dropdown combo list");
	pCombo->CreateComboBoxBool();	// create the ComboBox control and auto fill with TRUE/FALSE values
	pCombo->SetItemValue(TRUE);		// set the combo box to default as TRUE
*/
/*
	CComboBox *ComboBox = NULL;
	for(int i=0;i<5;i++)
	{
		if(i<ModScript->ModOption.GetCount())
		{
			GetDlgItem(IDC_MOC1+i)->ShowWindow(TRUE);
			GetDlgItem(IDC_MOT1+i)->ShowWindow(TRUE);

			SetDlgItemText(IDC_MOT1+i,ModScript->ModOption[i].Name);

			ComboBox = (CComboBox*)GetDlgItem(IDC_MOC1+i);
			for(int j=0;j<ModScript->ModOption[i].Item.GetCount();j++)
			{
				int id = ComboBox->AddString(ModScript->ModOption[i].Item[j].Name);
				if(id >= 0)
					ComboBox->SetItemData(id,ModScript->ModOption[i].Item[j].Id);
			}
			ComboBox->SetCurSel(0);
		}
		else
		{
			GetDlgItem(IDC_MOC1+i)->ShowWindow(FALSE);
			GetDlgItem(IDC_MOT1+i)->ShowWindow(FALSE);
		}
	}
*/

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}
