// ModOptionsDlg.cpp : implementation file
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
#include "ModOptionsDlg.h"
#define ANOTHER_TIMER_FILE
#include "MultiTimer.h"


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
}


BEGIN_MESSAGE_MAP(CModOptionsDlg, CDialog)
END_MESSAGE_MAP()


// CModOptionsDlg message handlers

void CModOptionsDlg::OnOK()
{
	for (int i=0;i<ComboBox.GetCount();i++)
	{
		CComboBox *aComboBox = (CComboBox*)ComboBox[i];
		if (aComboBox)
			ModScript->ModOption[i].selectedItem = (int)aComboBox->GetItemData(aComboBox->GetCurSel());
	}
	for (int i=0;i<CheckBox.GetCount();i++)
	{
		COptionTreeItemCheckBox *aCheckBox = (COptionTreeItemCheckBox*)CheckBox[i];
		if (aCheckBox)
			ModScript->ModOption[i].selectedItem = aCheckBox->GetCheck();
	}

	CDialog::OnOK();
}

BOOL CModOptionsDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Declare variables
    CRect rcClient;
    DWORD dwStyle, dwOptions;
    
	// Get the client's rectangle
	GetDlgItem(IDC_OPTIONTREELOC)->GetClientRect(&rcClient);
    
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

	COptionTreeItem *otiRoot;
	COptionTreeItemComboBox *otiCombo;
	COptionTreeItemCheckBox *otiCheck;
	COptionTreeItemStatic *otiStatic;

	otiRoot = OptionTree.InsertItem(new COptionTreeItem());
	otiRoot->SetLabelText("Mod Options");
	otiRoot->Expand();

	for (int i=0;i<ModScript->ModOption.GetCount();i++)
	{
		if (ModScript->ModOption[i].Id < 0)
		{
			if (!ModScript->ModOption[i].Name.IsEmpty() && ModScript->ModOption[i].Item[0].Name.IsEmpty())
			{
				otiRoot = OptionTree.InsertItem(new COptionTreeItem());
				otiRoot->SetLabelText(ModScript->ModOption[i].Name);
				otiRoot->Expand();
			}
			else
			{
				otiStatic = (COptionTreeItemStatic*)OptionTree.InsertItem(new COptionTreeItemStatic(), otiRoot);
				otiStatic->SetLabelText(ModScript->ModOption[i].Name);
				otiStatic->SetStaticText(ModScript->ModOption[i].Item[0].Name);
			}
			CheckBox.Add(NULL);
			ComboBox.Add(NULL);
		}
		else if (ModScript->ModOption[i].Item.GetCount() == 2 &&
			ModScript->ModOption[i].Item[0].Name.IsEmpty() && ModScript->ModOption[i].Item[1].Name.IsEmpty())
		{
			otiCheck = (COptionTreeItemCheckBox*)OptionTree.InsertItem(new COptionTreeItemCheckBox(), otiRoot);
			otiCheck->SetLabelText(ModScript->ModOption[i].Name);
			otiCheck->CreateCheckBoxItem(ModScript->ModOption[i].Item[0].Id, OT_CHECKBOX_SHOWCHECK);
			CheckBox.Add(otiCheck);
			ComboBox.Add(NULL);
		}
		else
		{
			otiCombo = (COptionTreeItemComboBox*)OptionTree.InsertItem(new COptionTreeItemComboBox(), otiRoot);
			otiCombo->SetLabelText(ModScript->ModOption[i].Name);

			if (otiCombo->CreateComboItem())
			{
				for (int j=0;j<ModScript->ModOption[i].Item.GetCount();j++)
				{
					int id = otiCombo->AddString(ModScript->ModOption[i].Item[j].Name);
					if (id >= 0)
						otiCombo->SetItemData(id,ModScript->ModOption[i].Item[j].Id);
				}
				otiCombo->SetCurSel(0);

			}
			else
				otiCombo = NULL;

			ComboBox.Add(otiCombo);
			CheckBox.Add(NULL);
		}
	}

	OptionTree.SetColumn(350);

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}
