// FLModManagerDlg.h : header file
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
#include "afxwin.h"
#include "ResizableDialog.h"
#include "ModScript.h"
#include "btnst.h"
#include "afxcmn.h"
#include "hyperlink.h"
#include "Splasher.h"
#include "ModListCtrl.h"
#include "ModUpdater.h"
#include <vector>

extern CString ItoCS(int); //FLModMangager.h includes this file

#define FLMM_PROCESSCMDLINE		WM_USER+172
#define WM_DEACTIVATEMOD		WM_USER+173
#define ID_MM_SHOWMODFOLDER		WM_USER+174
#define ID_MM_VIEWMODSTATS		WM_USER+175
#define ID_MM_CLEARMODSCACHE	WM_USER+176
#define ID_MM_MODUPDATE			WM_USER+177
#define ID_MM_MODRELOAD			WM_USER+178
#define ID_MM_MODANALYZE		WM_USER+179
#define WM_CONTINUEAUTOMATION	WM_USER+180
#define WM_UPDATEDATA			WM_USER+185


#define AUTOFLMM_NONE				0
#define AUTOFLMM_START				1
#define AUTOFLMM_PREDEACTIVATING	2
#define AUTOFLMM_ACTIVATING			3
#define AUTOFLMM_WAITING			4
#define AUTOFLMM_DEACTIVATING		5
#define AUTOFLMM_ERROR				6
#define AUTOFLMM_CONTINUE			7

class CAutomationInfo
{
public:
	enum Type {Toggle, AALGame, AALServer, ALDGame, ALDServer};

	struct ModInfo
	{
		int index;
		CString name;
		std::vector<MSDataOption> options;
	};

	CAutomationInfo() : type(-1), state(AUTOFLMM_NONE) {}
	
	void AddMod(const CString& name, const std::vector<MSDataOption>& options)
	{
		ModInfo mod;
		mod.index = -1;
		mod.name = name;
		mod.options = options;
		mods.push_back(mod);
	}

	void CalculateIndices(const CArray<CModScript*>& ModScript)
	{
		for (int i=0;i<(int)mods.size();i++)
		{
			for (int j=0;j<ModScript.GetCount();j++)
			{
				if (ModScript[j]->ScriptDirTitle.CompareNoCase(mods[i].name) == 0)
				{
					mods[i].index = j;
					break;
				}
			}

			if (mods[i].index < 0)
			{
				AfxMessageBox("Mod '" + mods[i].name + "' isn't installed.", MB_ICONEXCLAMATION);
				Clear();
				return;
			}

			for (int j=0;j<(int)mods[i].options.size();j++)
			{
				int k = ModScript[mods[i].index]->FindModOption(mods[i].options[j].OptionId);
				if (k < 0)
				{
					AfxMessageBox("Mod '" + mods[i].name + "' has no option id '" + ItoCS(mods[i].options[j].OptionId) + "'.", MB_ICONEXCLAMATION);
					Clear();
					return;
				}
				if (ModScript[mods[i].index]->FindModOptionItem(ModScript[mods[i].index]->ModOption[k].Item, mods[i].options[j].OptionId) < 0)
				{
					AfxMessageBox("Mod '" + mods[i].name + "' has no option '" + ItoCS(mods[i].options[j].OptionId) + ":" + ItoCS(mods[i].options[j].ItemId) + "'.", MB_ICONEXCLAMATION);
					Clear();
					return;
				}
			}
		}
	}

	const ModInfo& GetMod(int localIndex) { return mods[localIndex]; }
	int GetModCount() { return (int)mods.size(); }
	void Clear()
	{
		type = -1;
		state = AUTOFLMM_NONE;
		mods.clear();
	}
	
	int type;
	int state;

private:
	std::vector<ModInfo> mods;
};

// CFLModManagerDlg dialog
class CFLModManagerDlg : public CResizableDialog
{
// Construction
public:
	CFLModManagerDlg(CWnd* pParent = NULL);	// standard constructor
	~CFLModManagerDlg();

	bool Log(CString text);
	bool Logf(CString format, ...);
	bool LogSeparate();
	bool ClearLog();
	afx_msg LRESULT UpdateDataMessage(WPARAM, LPARAM);

// Dialog Data
	enum { IDD = IDD_FLMODMANAGER_DIALOG };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support

// Implementation
protected:
	HICON m_hIcon;

	int UnzippedMod;
	CAutomationInfo AutoInfo;

	HACCEL m_hAccel;

	BYTE** Conflicts;
	int numConflicts;

	CStringArray SavedGameDirs;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	bool ShowSplash;
	bool CloseFLMM;
	bool MakeFilesReadOnly;
	bool AutoSaveDisabled;
	bool MoveSGs;
	bool bEnableSaveRestore;
	bool bEnableModCaching;
	bool bEnableLinking;
	bool bAutoCheckforUpdates;
	bool bUseNewListserver;

	DWORD DMColor;
	DWORD AMColor;
	DWORD IMColor;
	DWORD PMColor;

	bool Initialized;
	bool ExitApp;

	UINT LinkState;

	CArray<CModScript*> ModScript;
	CString Directory;
	CString ExeDir;
	CString FLIni;

	afx_msg LRESULT ContinueAutomation(WPARAM state = AUTOFLMM_CONTINUE, LPARAM lParam = NULL);
	afx_msg LRESULT AutoDeactivateMod(WPARAM wParam, LPARAM lParam);
	afx_msg void OnBnClickedOk();
	afx_msg void OnBnClickedProcess();
	afx_msg void OnBnClickedRestore();
private:
	CString LogString;
	bool LogSeparated;
public:
	CModListCtrl ModListCtrl;
	CModUpdater ModUpdater;
	void RefreshModList(void);
	bool LoadMods(void);
	bool LoadMod(int CurSel);
	bool RestoreBackups();
	afx_msg void OnBnClickedViewreadme();
	afx_msg void OnFileExit();
	afx_msg void OnHelpAbout();
	afx_msg void OnToolsRestorebackups();
	afx_msg void OnHelpReadme();
	afx_msg void OnFileLaunchfreelancer();
	afx_msg void OnFileLaunchflserver();
	CEdit LogCtrl;
	void CheckConflicts(void);
	CString ConflictText;
	CButtonST DeleteBtn;
	afx_msg void OnBnClickedDeletemod();
	afx_msg void OnToolsOpenmodsfolder();
	afx_msg void OnHelpHowdoimakeamodworkwithflmm();
	afx_msg void OnToolsDeleteautosave();
	CButtonST ProcessBtn;
	CButtonST CloseBtn;
	CButtonST ReadmeBtn;
	CImageList ImageList;
	afx_msg void OnLvnItemchangedModlist(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnHelpCheckfornewversion();
	afx_msg void OnNMCustomdrawModlist(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnOptionsCloseflmm();
	afx_msg void OnOptionsMakemodifiedfilesreadonly();
	afx_msg void OnLvnItemActivateModlist(NMHDR *pNMHDR, LRESULT *pResult);
	void UpdateMenuChecks(void);
	CString GetSavedGameDir(void);
	afx_msg void OnHelpViewf();
	CProgressCtrl ProgressCtrl;
	bool ChangeFLDir(void);
	bool ValidateFLDir(bool AskForFolder);
	afx_msg void OnOptionsChooseadifferentfreelancerdirectory();
	afx_msg void OnChangecolorsDeactivatedmod();
	afx_msg void OnChangecolorsActivatedmod();
	afx_msg void OnChangecolorsIncompatiblemod();
	afx_msg void OnChangecolorsPossiblyincompatiblemod();
	CHyperLink ModLinkBtn;
	CHyperLink LaunchFLBtn;
	afx_msg LRESULT OnHyperlinkClick(WPARAM wparam, LPARAM lparam);
	CHyperLink ModDocBtn;
	CHyperLink FAQBtn;
	CHyperLink NewVersionBtn;
	bool MoveSavedGames(CString LastMod, CString NewMod);
	CString CombineModNames(void);
	afx_msg void OnOptionsAutomaticallymovesavedgames();
	afx_msg void OnToolsOpensavedgamefolder();
	afx_msg void OnUser2folder();
	afx_msg void OnUser3folder();
	afx_msg void OnOptionsShowsplashscreen();
protected:
	virtual void PostNcDestroy();
	virtual void OnOK();
	virtual void OnCancel();
public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	bool InstallMod(CString Filename,bool bLoadMods = true);
	afx_msg LRESULT ProcessCmdLine(WPARAM wparam, LPARAM lparam = NULL);
	afx_msg void OnOptionsEnablesaverestore();
	afx_msg void OnNMRclickModlist(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnModMenuShowFolder();
	afx_msg void OnModMenuViewStats();
	afx_msg void OnModMenuClearModsCache();
	afx_msg void OnModMenuModUpdate();
	afx_msg void OnModMenuModReload();
	afx_msg void OnModMenuModAnalyze();

private:
	static UINT ModProcessingThread(LPVOID pParam);
	void UpdateThreadingState(bool bStart);
	bool bModProcessingThreadActive;

	static UINT ExtractThread(LPVOID pParam);

public:
	afx_msg void OnOptionsEnablemodcaching();
	afx_msg void OnOptionsEnableLinking();
	afx_msg void OnToolsClearmodcache();
	afx_msg void OnToolsReloadmods();
	afx_msg void OnToolsCreateVersionXML();
	afx_msg void OnOptionsCheckformodupdatesonactivating();
	afx_msg void OnOptionsUsenewlistserver();
	void ReplaceListserver();
	afx_msg void OnToolsEraselog();
};

extern CFLModManagerDlg *theDlg;
