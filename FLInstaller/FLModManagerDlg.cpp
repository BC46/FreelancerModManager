// FLModManagerDlg.cpp : implementation file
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
#include "FLModManagerDlg.h"
#include "ProgressDlg.h"
#include "bini.h"
#include "..\ZipArchive\ZipArchive.h"
#include "ExtractWrapper.h"
#include "Shlwapi.h"
#include "IGRegistry.h"
#include "hyperlink.h"
#include "FolderDialog.h"
#include "ModOptionsDlg.h"
#include "ModInformationDlg.h"
#include ".\flmodmanagerdlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CFLModManagerDlg *theDlg;

bool ErrorLoading = false;

class CMySplashWnd : public CSplashWnd
{
public:
//Constructors / Destructors
  CMySplashWnd();

  virtual BOOL Create();

  DECLARE_DYNCREATE(CMySplashWnd);
};

IMPLEMENT_DYNCREATE(CMySplashWnd, CSplashWnd);

CMySplashWnd::CMySplashWnd()
{
  //Use the following 2 lines of code if you would like a transparent splash screen
  SetBitmapToUse(IDB_SPLASH);
  //SetTransparent(RGB(255,255,255));

  //Use the following section if you would like a standard rectangular window
  //SetBitmapToUse(IDB_SPLASH);
  //SetDropShadow(); //Please note that using a drop shadow in addition to transparency
                     //will produce unwanted visual artifacts as Windows is not smart enough
                     //to properly do drop shadows for transparent windows. You would be
                     //better advised to produce a drop shadow in your bitmap using your
                     //favorite graphics editor (Just like what the IDB_TRANSPARENT_SPLASH
                     //bitmap
}

BOOL CMySplashWnd::Create()
{
	BOOL RetVal = CSplashWnd::Create();

	if(RetVal)
	{
		SetWindowPos(&wndNoTopMost, 0, 0, 0, 0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
		return true;
	}
	else
		return false;
}

// CAboutDlg dialog used for App About
class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	DECLARE_MESSAGE_MAP()
public:
	virtual BOOL OnInitDialog();
	CHyperLink JesusLink;
	CHyperLink EmailLink;
	afx_msg void OnBnClickedPaypal();
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{

}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_JESUS, JesusLink);
	DDX_Control(pDX, IDC_EMAILME1, EmailLink);
}

void CAboutDlg::OnBnClickedPaypal()
{
	ShellExecute(m_hWnd,"open","https://www.paypal.com/cgi-bin/webscr?cmd=_s-xclick&hosted_button_id=3510737","",theApp.AppDir,SW_RESTORE);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	ON_BN_CLICKED(IDC_PAYPAL, OnBnClickedPaypal)
END_MESSAGE_MAP()


// CFLModManagerDlg dialog



CFLModManagerDlg::CFLModManagerDlg(CWnd* pParent /*=NULL*/)
	: CResizableDialog(CFLModManagerDlg::IDD, pParent)
	, Directory(_T(""))
	, LogString(_T(""))
	, ConflictText(_T(""))
	, UnzippedMod(-1)
	, DemoVersion(false)
	, ShowSplash(true)
	, CloseFLMM(true)
	, MakeFilesReadOnly(true)
	, MoveSGs(true)
	, bEnableSaveRestore(false)
	, bEnableModCaching(false)
	, bAutoCheckforUpdates(true)
	, bUseNewListserver(true)
	, Initialized(false)
	, AutoInfo()
	, bModProcessingThreadActive(false)
{

	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	numScripts = -1;
	for(int i=0;i<MAX_NUM_MODS;i++)
		ModScript[i] = NULL;

	ImageList.Create(16,16,ILC_COLOR24 | ILC_MASK,25,5);
	ImageList.SetBkColor(CLR_NONE);
	ImageList.Add(theApp.LoadIcon(IDI_ENABLED));
	ImageList.Add(theApp.LoadIcon(IDI_DISABLED));

	SavedGameDirs.SetSize(3);

}

CFLModManagerDlg::~CFLModManagerDlg()
{
	CIGRegistry *myReg = new CIGRegistry(HKEY_LOCAL_MACHINE,"Software",false);
	myReg->DownLevel("Freelancer Mod Manager",true);
	myReg->WriteBool("ShowSplash",ShowSplash);
	myReg->WriteBool("CloseFLMM",CloseFLMM);
	myReg->WriteBool("MakeFilesReadOnly",MakeFilesReadOnly);
	myReg->WriteBool("MoveSavedGames",MoveSGs);
	myReg->WriteBool("EnableSaveRestore",bEnableSaveRestore);
	myReg->WriteBool("EnableModCaching",bEnableModCaching);
	myReg->WriteBool("AutoCheckforUpdates",bAutoCheckforUpdates);
	myReg->WriteBool("UseNewListserver",bUseNewListserver);
	myReg->WriteString("FLDir",Directory);
	myReg->WriteString("User#2SGfolder",SavedGameDirs[1]);
	myReg->WriteString("User#3SGfolder",SavedGameDirs[2]);
	myReg->WriteDWORD("DMColor",DMColor);
	myReg->WriteDWORD("AMColor",AMColor);
	myReg->WriteDWORD("IMColor",IMColor);
	myReg->WriteDWORD("PMColor",PMColor);
	delete myReg;

	for(int i=0;i<numScripts;i++)
	{
		if(ModScript[i])
		{
			delete ModScript[i];
			ModScript[i] = NULL;
		}
	}
}

void CFLModManagerDlg::DoDataExchange(CDataExchange* pDX)
{
	CResizableDialog::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_LOG, LogString);
	DDX_Control(pDX, IDC_MODLIST, ModListCtrl);
	DDX_Control(pDX, IDC_LOG, LogCtrl);
	DDX_Text(pDX, IDC_CONFLICTS, ConflictText);
	DDX_Control(pDX, IDC_DELETEMOD, DeleteBtn);
	DDX_Control(pDX, IDC_PROCESS, ProcessBtn);
	DDX_Control(pDX, IDOK, CloseBtn);
	DDX_Control(pDX, IDC_VIEWREADME, ReadmeBtn);
	DDX_Control(pDX, IDC_PROGRESS1, ProgressCtrl);
	DDX_Control(pDX, IDC_MODLINK, ModLinkBtn);
	DDX_Control(pDX, IDC_LAUNCHFL, LaunchFLBtn);
	DDX_Control(pDX, IDC_MODDOC, ModDocBtn);
	DDX_Control(pDX, IDC_FAQ, FAQBtn);
	DDX_Control(pDX, IDC_FLMMLINK, NewVersionBtn);
}

BEGIN_MESSAGE_MAP(CFLModManagerDlg, CResizableDialog)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(IDOK, OnBnClickedOk)
	ON_BN_CLICKED(IDC_PROCESS, OnBnClickedProcess)
	ON_BN_CLICKED(IDC_VIEWREADME, OnBnClickedViewreadme)
	ON_MESSAGE(WM_DEACTIVATEMOD, AutoDeactivateMod)
	ON_MESSAGE(WM_CONTINUEAUTOMATION, ContinueAutomation)
	ON_MESSAGE(WM_UPDATEDATA, UpdateDataMessage)
	ON_COMMAND(ID_FILE_EXIT, OnFileExit)
	ON_COMMAND(ID_HELP_ABOUT, OnHelpAbout)
	ON_COMMAND(ID_TOOLS_RESTOREBACKUPS, OnToolsRestorebackups)
	ON_COMMAND(ID_HELP_README, OnHelpReadme)
	ON_COMMAND(ID_FILE_LAUNCHFREELANCER, OnFileLaunchfreelancer)
	ON_COMMAND(ID_FILE_LAUNCHFLSERVER, OnFileLaunchflserver)
	ON_BN_CLICKED(IDC_DELETEMOD, OnBnClickedDeletemod)
	ON_COMMAND(ID_TOOLS_OPENMODSFOLDER, OnToolsOpenmodsfolder)
	ON_COMMAND(ID_HELP_HOWDOIMAKEAMODWORKWITHFLMM, OnHelpHowdoimakeamodworkwithflmm)
	ON_COMMAND(ID_TOOLS_DELETEAUTOSAVE, OnToolsDeleteautosave)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_MODLIST, OnLvnItemchangedModlist)
	ON_COMMAND(ID_HELP_CHECKFORNEWVERSION, OnHelpCheckfornewversion)
	ON_COMMAND(ID_HELP_VISITLANCERSREACTOR, OnHelpVisitlancersreactor)
	ON_NOTIFY(NM_CUSTOMDRAW, IDC_MODLIST, OnNMCustomdrawModlist)
	ON_COMMAND(ID_OPTIONS_CLOSEFLMMWHENLAUNCHINGFREELANCERORFLSERVER, OnOptionsCloseflmm)
	ON_COMMAND(ID_OPTIONS_MAKEMODIFIEDFILESREAD, OnOptionsMakemodifiedfilesreadonly)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_MODLIST, OnLvnItemActivateModlist)
	ON_COMMAND(ID_OPTIONS_DISABLEAUTOSAVE, OnOptionsDisableautosave)
	ON_COMMAND(ID_HELP_VIEWF, OnHelpViewf)
	ON_COMMAND(ID_OPTIONS_CHOOSEADIFFERENTFREELANCERDIRECTORY, OnOptionsChooseadifferentfreelancerdirectory)
	ON_COMMAND(ID_CHANGECOLORS_DEACTIVATEDMOD, OnChangecolorsDeactivatedmod)
	ON_COMMAND(ID_CHANGECOLORS_ACTIVATEDMOD, OnChangecolorsActivatedmod)
	ON_COMMAND(ID_CHANGECOLORS_INCOMPATIBLEMOD, OnChangecolorsIncompatiblemod)
	ON_MESSAGE(_HYPERLINK_EVENT, OnHyperlinkClick)
	ON_COMMAND(ID_CHANGECOLORS_POSSIBLYINCOMPATIBLEMOD, OnChangecolorsPossiblyincompatiblemod)
	ON_COMMAND(ID_OPTIONS_AUTOMATICALLYMOVESAVEDGAMES, OnOptionsAutomaticallymovesavedgames)
	ON_COMMAND(ID_TOOLS_OPENSAVEDGAMEFOLDER, OnToolsOpensavedgamefolder)
	ON_COMMAND(ID_USER2FOLDER, OnUser2folder)
	ON_COMMAND(ID_USER3FOLDER, OnUser3folder)
	ON_COMMAND(ID_OPTIONS_SHOWSPLASHSCREEN, OnOptionsShowsplashscreen)
	ON_MESSAGE(FLMM_PROCESSCMDLINE, ProcessCmdLine)
	ON_WM_DROPFILES()
	ON_COMMAND(ID_OPTIONS_ENABLESAVERESTORE, OnOptionsEnablesaverestore)
	ON_NOTIFY(NM_RCLICK, IDC_MODLIST, OnNMRclickModlist)
	ON_COMMAND(ID_MM_SHOWMODFOLDER, OnModMenuShowFolder)
	ON_COMMAND(ID_MM_VIEWMODSTATS, OnModMenuViewStats)
	ON_COMMAND(ID_MM_CLEARMODSCACHE, OnModMenuClearModsCache)
	ON_COMMAND(ID_MM_MODUPDATE, OnModMenuModUpdate)
	ON_COMMAND(ID_OPTIONS_ENABLEMODCACHING, OnOptionsEnablemodcaching)
	ON_COMMAND(ID_TOOLS_CLEARMODCACHE, OnToolsClearmodcache)
	ON_COMMAND(ID_TOOLS_RELOADMODS, OnToolsReloadmods)
	ON_COMMAND(ID_TOOLS_CREATEVERSIONXML, OnToolsCreateVersionXML)
	ON_COMMAND(ID_OPTIONS_CHECKFORMODUPDATESONACTIVATING, OnOptionsCheckformodupdatesonactivating)
	ON_COMMAND(ID_OPTIONS_USENEWLISTSERVER, OnOptionsUsenewlistserver)
	ON_COMMAND(ID_TOOLS_ERASELOG, OnToolsEraselog)
END_MESSAGE_MAP()


BOOL CFLModManagerDlg::OnInitDialog()
{
	CResizableDialog::OnInitDialog();

	// Add "About..." menu item to system menu.
	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu = "&About FLModManager...";
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Load accelerator keys...
	m_hAccel = ::LoadAccelerators(AfxGetInstanceHandle(),MAKEINTRESOURCE(IDR_ACCELERATOR1));
	ASSERT(m_hAccel);

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	ModListCtrl.SetImageList(&ImageList,LVSIL_SMALL);
	ModListCtrl.DragAcceptFiles();

	//CButtonST initialization
	ProcessBtn.SetIcon(IDI_OK,NULL);
	CloseBtn.SetIcon(IDI_NO,NULL);
	ReadmeBtn.SetIcon(IDI_TEXT,NULL);
	DeleteBtn.SetIcon(IDI_TRASH,NULL);

	LaunchFLBtn.SetColours(LaunchFLBtn.GetLinkColour(),LaunchFLBtn.GetLinkColour(),LaunchFLBtn.GetHoverColour());
	LaunchFLBtn.SetURL("");
	ModDocBtn.SetColours(ModDocBtn.GetLinkColour(),ModDocBtn.GetLinkColour(),ModDocBtn.GetHoverColour());
	ModDocBtn.SetURL("");
	FAQBtn.SetColours(FAQBtn.GetLinkColour(),FAQBtn.GetLinkColour(),FAQBtn.GetHoverColour());
	FAQBtn.SetURL("");
	NewVersionBtn.SetColours(NewVersionBtn.GetLinkColour(),NewVersionBtn.GetLinkColour(),NewVersionBtn.GetHoverColour());
	NewVersionBtn.SetURL("");
	ModLinkBtn.SetColours(ModLinkBtn.GetLinkColour(),ModLinkBtn.GetLinkColour(),ModLinkBtn.GetHoverColour());

	
	AddAnchor(IDC_PROCESS,MIDDLE_RIGHT);
	AddAnchor(IDOK,MIDDLE_RIGHT);
	AddAnchor(IDC_CONFLICTS,MIDDLE_LEFT,MIDDLE_RIGHT);
	AddAnchor(IDC_PROGRESS1,MIDDLE_LEFT,MIDDLE_RIGHT);
	AddAnchor(IDC_DELETEMOD,TOP_RIGHT);
	AddAnchor(IDC_MODLIST,TOP_LEFT,MIDDLE_RIGHT);
	AddAnchor(IDC_LOGLABEL,MIDDLE_LEFT);
	AddAnchor(IDC_LOG,MIDDLE_LEFT,BOTTOM_RIGHT);
	AddAnchor(IDC_LAUNCHFL,BOTTOM_LEFT);
	AddAnchor(IDC_MODDOC,CSize(33,100));
	AddAnchor(IDC_FAQ,CSize(66,100));
	AddAnchor(IDC_FLMMLINK,BOTTOM_RIGHT);
	AddAnchor(IDC_GROUPBOX1,TOP_LEFT,MIDDLE_LEFT);
	AddAnchor(IDC_DESCRIPTION,TOP_LEFT,MIDDLE_LEFT);
	AddAnchor(IDC_VIEWREADME,MIDDLE_LEFT);

	CIGRegistry *myReg = new CIGRegistry(HKEY_LOCAL_MACHINE,"Software",false);
	BOOL tmp = FALSE;
	if(!myReg->DownLevel("Freelancer Mod Manager",true))
	{
		AfxMessageBox("Unable to access/create 'HKLM\\Software\\Freelancer Mod Manager'!\nPossibly you're on a limited NT account that doesn't have permission to access HKLM?",NULL, MB_OK | MB_ICONERROR);
		EndDialog(1);
		return TRUE;
	}

	if(myReg->ReadBool("ShowSplash",&tmp))
		ShowSplash = static_cast<bool>(tmp);
	if(myReg->ReadBool("CloseFLMM",&tmp))
		CloseFLMM = (bool)tmp;
	if(myReg->ReadBool("MakeFilesReadOnly",&tmp))
		MakeFilesReadOnly = (bool)tmp;
	if(myReg->ReadBool("MoveSavedGames",&tmp))
		MoveSGs = (bool)tmp;
	if(myReg->ReadBool("EnableSaveRestore",&tmp))
		bEnableSaveRestore = (bool)tmp;
	if(myReg->ReadBool("EnableModCaching",&tmp))
		bEnableModCaching = (bool)tmp;
	if(myReg->ReadBool("AutoCheckforUpdates",&tmp))
		bAutoCheckforUpdates = (bool)tmp;
	if(myReg->ReadBool("UseNewListserver",&tmp))
		bUseNewListserver = (bool)tmp;
	myReg->ReadString("FLDir",Directory);
	myReg->ReadString("User#2SGfolder",SavedGameDirs[1]);
	myReg->ReadString("User#3SGfolder",SavedGameDirs[2]);
	if(!myReg->ReadDWORD("DMColor",&DMColor))
		DMColor = RGB(0,0,0);
	if(!myReg->ReadDWORD("AMColor",&AMColor))
		AMColor = RGB(0,128,64);
	if(!myReg->ReadDWORD("IMColor",&IMColor))
		IMColor = RGB(255,0,0);
	if(!myReg->ReadDWORD("PMColor",&PMColor))
		PMColor = RGB(255,128,0);
	myReg->UpLevel();

	if(Directory.GetLength() <= 0)
	{
		if(myReg->DownLevel("Microsoft") && myReg->DownLevel("Microsoft Games"))
		{
			if(myReg->DownLevel("Freelancer"))
			{
				if(myReg->DownLevel("1.0"))
					myReg->ReadString("AppPath",Directory);
			}
			else if(myReg->DownLevel("Freelancer Trial"))
			{
				if(myReg->DownLevel("1.0"))
					myReg->ReadString("AppPath",Directory);
				DemoVersion = true;
			}
		}
	}
	delete myReg;

	if(Directory.GetLength() <= 0)
	{
		if(!ValidateFLDir(true))
		{
			EndDialog(1);
			return TRUE;
		}
	}

	if(bEnableSaveRestore)
		EnableSaveRestore("Freelancer Mod Manager",TRUE);

	CString AutoSaveLoc = GetSavedGameDir() + "\\Autosave.fl";
	bool exists = PathFileExists(AutoSaveLoc.GetBuffer());
	AutoSaveLoc.ReleaseBuffer();
	if(exists && IsReadOnly(AutoSaveLoc))
	{
		AutoSaveDisabled = true;
	}
	else
		AutoSaveDisabled = false;

	UpdateMenuChecks();


	char *tmpchar = new char[301];
	strcpy(tmpchar,theApp.m_lpCmdLine);
	if(ProcessCmdLine((WPARAM)tmpchar) != 0)
	{
		EndDialog(1);
		return TRUE;
	}
	//use new listserver if chosen
	if(bUseNewListserver)
	{
		theDlg->ReplaceListserver();
	}

	Initialized = true;
	return FALSE;  // return TRUE unless you set the focus to a control
}

void CFLModManagerDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CResizableDialog::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CFLModManagerDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CResizableDialog::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CFLModManagerDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

bool CFLModManagerDlg::Log(CString text, bool NewLine)
{
	//LogString += text;
	//if(NewLine)
	//	LogString += "\r\n";
	if(NewLine)
		LogString = text + "\r\n" + LogString;
	else
		LogString = text + LogString;

	SendMessage(WM_UPDATEDATA);
	//LogCtrl.SetSel(0,-1,FALSE);
	//CEdit *Edit = (CEdit*)GetDlgItem(IDC_LOG);//->SendMessage(WM_COMMAND,EN_VSCROLL,((LPARAM)GetDlgItem(IDC_LOG)->m_hWnd));
	//Edit->LineScroll(1);//Edit->GetLineCount());
	//LogCtrl.LineScroll(-1);
	//UpdateData(FALSE);
	return false;
}

bool CFLModManagerDlg::ClearLog()
{
	LogString = "";

	SendMessage(WM_UPDATEDATA);
	return true;
}


afx_msg LRESULT CFLModManagerDlg::UpdateDataMessage(WPARAM, LPARAM)
{
	UpdateData(FALSE);
	return 0;
}

void CFLModManagerDlg::OnBnClickedOk()
{
	OnOK();
}


afx_msg LRESULT CFLModManagerDlg::AutoDeactivateMod(WPARAM wParam, LPARAM lParam)
{
	ShowWindow(TRUE);
	
	if(AutoInfo.state == AUTOFLMM_WAITING)
		ContinueAutomation(AUTOFLMM_DEACTIVATING);

	return 0;
}

bool Waiting = false;
UINT FLExit( LPVOID pParam )
{
	HANDLE handle = (HANDLE)pParam;

	Waiting = true;

	if(WaitForSingleObject(handle,INFINITE) == WAIT_OBJECT_0)
		theDlg->PostMessage(WM_DEACTIVATEMOD);
	CloseHandle(handle);

	Waiting = false;

	return 0;
}

void CFLModManagerDlg::UpdateThreadingState(bool bStart)
{
	ProcessBtn.ShowWindow(!bStart);
	CloseBtn.EnableWindow(!bStart);
	DeleteBtn.EnableWindow(!bStart);

	CMenu *pMenu = GetMenu();
	pMenu->EnableMenuItem(ID_FILE_LAUNCHFREELANCER, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_FILE_LAUNCHFLSERVER, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_FILE_EXIT, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(150, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_OPTIONS_AUTOMATICALLYMOVESAVEDGAMES, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_OPTIONS_ENABLEMODCACHING, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_OPTIONS_CHOOSEADIFFERENTFREELANCERDIRECTORY, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_USER2FOLDER, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_USER3FOLDER, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_TOOLS_RESTOREBACKUPS, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_TOOLS_CLEARMODCACHE, bStart ? MF_GRAYED : MF_ENABLED);
	pMenu->EnableMenuItem(ID_TOOLS_DELETEAUTOSAVE, bStart ? MF_GRAYED : MF_ENABLED);
}

UINT CFLModManagerDlg::ModProcessingThread( LPVOID pParam )
{
	CFLModManagerDlg *pDlg = (CFLModManagerDlg*)pParam;
	pDlg->bModProcessingThreadActive = true;

	int CurSel = pDlg->ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
		return 0;

	CString LastCombinedName = pDlg->CombineModNames();
	bool RestoreBackups = false;
	bool Error = false;

	if(pDlg->ModScript[CurSel]->Activated)
	{
		int Range = 0;
		CList<int,int> ModsToDeactivate;

		ModsToDeactivate.AddTail(CurSel);
		Range += pDlg->ModScript[CurSel]->Data.GetCount()*2;

		int modIndex;
		for(int i=0;i<ModsToDeactivate.GetCount();i++)
		{
			modIndex = ModsToDeactivate.GetAt(ModsToDeactivate.FindIndex(i));
			for(int j=0;j<pDlg->numScripts;j++)
			{
				if(modIndex == j || !pDlg->ModScript[j]->Activated || (pDlg->Conflicts[modIndex][j] == 0 && (pDlg->ModScript[modIndex]->Header.SaveSafe || !pDlg->ModScript[j]->bModifiesRestart)))
					continue;

				if(ModsToDeactivate.Find(j) == NULL)
				{
					ModsToDeactivate.AddTail(j);
					Range += pDlg->ModScript[j]->Data.GetCount()*2;
				}
			}
		}

		if(ModsToDeactivate.GetCount() > 1 && pDlg->AutoInfo.state != AUTOFLMM_DEACTIVATING)
		{
			CString Msg = "Because other mods modify the same files, the following mods will also be deactivated:\n";
			for(i=0;i<ModsToDeactivate.GetCount();i++)
			{
				if(ModsToDeactivate.GetAt(ModsToDeactivate.FindIndex(i)) == CurSel)
					continue;
				Msg += pDlg->ModScript[ModsToDeactivate.GetAt(ModsToDeactivate.FindIndex(i))]->Header.Name + "\n";
			}
			if(Msg.GetLength() > 0 && AfxMessageBox(Msg + "\nContinue deactivation?", MB_YESNO | MB_ICONQUESTION) == IDNO)
			{
				pDlg->bModProcessingThreadActive = false;
				return 0;
			}
			//pDlg->UpdateWindow();
		}

		pDlg->UpdateThreadingState(true);

		pDlg->ProgressCtrl.ShowWindow(TRUE);
		pDlg->ProgressCtrl.SetPos(0);
		pDlg->ProgressCtrl.SetRange(0,Range);
		pDlg->ProgressCtrl.SetStep(1);
		//pDlg->ProgressCtrl.RedrawWindow();

		for(int i=0;i<ModsToDeactivate.GetCount();i++)
		{
			int CurMod = ModsToDeactivate.GetAt(ModsToDeactivate.FindIndex(i));

			if(!pDlg->ModScript[CurMod]->Deactivate(true))
			{
				pDlg->Log("Error: FLMM has determined that '" + pDlg->ModScript[CurMod]->Header.Name + "' won't properly deactivate.");
				AfxMessageBox("Error: FLMM has determined that '" + pDlg->ModScript[CurMod]->Header.Name + "' won't properly deactivate.\n\nThis was only the test run, so no files were changed (besides being decompressed).\nLook in the log for more details.", MB_OK | MB_ICONEXCLAMATION);
				Error = true;
			}
			else
			{
				if(!pDlg->ModScript[CurMod]->Deactivate(false))
				{
					pDlg->Log("Error: problem deactivating '" + pDlg->ModScript[CurMod]->Header.Name + "'");
					if(AfxMessageBox("Error: problem deactivating '" + pDlg->ModScript[CurMod]->Header.Name + "'\nLook in the log for more details.\n\n Do you wish to restore backups? (strongly recommended)", MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
					{
						RestoreBackups = true;
					}
					Error = true;
					break;
				}
				else
				{
					pDlg->Log("Deactivation of '" + pDlg->ModScript[CurMod]->Header.Name + "' successful.");
				}
			}
		}

		if(pDlg->MoveSGs && (LastCombinedName != pDlg->CombineModNames()))
		{
			pDlg->MoveSavedGames("",LastCombinedName);
			pDlg->MoveSavedGames(pDlg->CombineModNames(),"");
		}
	}
	else
	{
		pDlg->UpdateThreadingState(true);

		pDlg->ProgressCtrl.ShowWindow(TRUE);
		pDlg->ProgressCtrl.SetPos(0);
		pDlg->ProgressCtrl.SetRange(0,pDlg->ModScript[CurSel]->Data.GetCount()*2);
		pDlg->ProgressCtrl.SetStep(1);
		//pDlg->ProgressCtrl.RedrawWindow();

		if(pDlg->MoveSGs && !pDlg->ModScript[CurSel]->Header.SaveSafe)
			pDlg->MoveSavedGames("", LastCombinedName);

		if(!pDlg->ModScript[CurSel]->Activate(true))
		{
			pDlg->Log("Error: FLMM has determined that '" + pDlg->ModScript[CurSel]->Header.Name + "' won't properly activate.");
			AfxMessageBox("Error: FLMM has determined that '" + pDlg->ModScript[CurSel]->Header.Name + "' won't properly activate.\n\nThis was only the test run, so no files were changed (besides being decompressed).\nLook in the log for more details.", MB_OK | MB_ICONEXCLAMATION);
			Error = true;
		}
		else
		{
			if(!pDlg->ModScript[CurSel]->Activate())
			{
				pDlg->Log("Error: problem activating '" + pDlg->ModScript[CurSel]->Header.Name + "'");
				if(AfxMessageBox("Error: problem activating '" + pDlg->ModScript[CurSel]->Header.Name + "'\nLook in the log for more details.\n\n Do you wish to restore backups? (strongly recommended)", MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
				{
					RestoreBackups = true;
				}
				Error = true;
			}
			else
			{
				pDlg->Log("Activation of '" + pDlg->ModScript[CurSel]->Header.Name + "' successful.");
			}
		}

		if(pDlg->MoveSGs && !pDlg->ModScript[CurSel]->Header.SaveSafe)
		{
			if(Error)
				pDlg->MoveSavedGames(LastCombinedName, "");
			else
				pDlg->MoveSavedGames(pDlg->CombineModNames(), "");
		}
	}

	CModScript::IgnoreFiles.RemoveAll();

	pDlg->bModProcessingThreadActive = false;
	pDlg->RefreshModList();
	pDlg->ProgressCtrl.ShowWindow(FALSE);
	pDlg->UpdateThreadingState(false);

	if(RestoreBackups)
		pDlg->OnToolsRestorebackups();

	pDlg->PostMessage(WM_CONTINUEAUTOMATION, Error ? AUTOFLMM_ERROR : AUTOFLMM_CONTINUE);

	return 0;
}

void CFLModManagerDlg::OnBnClickedProcess()
{
	if(bModProcessingThreadActive)
	{
		AutoInfo.Clear();
		return;
	}

	if(AutoInfo.state == AUTOFLMM_WAITING)
		AutoInfo.Clear();

	CString ScriptDir;
	int CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
	{
		AutoInfo.Clear();
		return;
	}

	//TODO: figure out how to make this work!
	//if(GetForegroundWindow() != this)
	//	EnableWindow();

	if(theApp.IsFreelancerRunning())
	{
		MessageBox("Please close Freelancer before activating/deactivating mods.");
		AutoInfo.Clear();
		return;
	}
	else if(theApp.IsFLServerRunning())
	{
		if(MessageBox(CString("Are you sure you want to ") + (ModScript[CurSel]->Activated ? "deactivate" : "activate")
			+ " a mod while FLServer is running?", "Freelancer Mod Manager", MB_YESNO | MB_ICONQUESTION) == IDNO)
		{
			AutoInfo.Clear();
			return;
		}
	}

	if(!ModScript[CurSel]->Activated)
	{
		//Check for mod update
		if ((bAutoCheckforUpdates) && (ModScript[CurSel]->Header.ModUpdateURL.GetLength() > 0))
		{
			if(ModUpdater.UpdateMod(CurSel, true))
			{
				LoadMod(CurSel);
				if(ErrorLoading)
				{
					MessageBox("There was a problem while reloading the mod. Please read the log for more information.");
					ErrorLoading = false;
				}
			}
		}

		if(ModScript[CurSel]->ModOption.GetCount() > 0)
		{
			// if automatically activating a mod, use any specified mod options instead
			bool skipOptionDlg = false;
			if(AutoInfo.state == AUTOFLMM_ACTIVATING)
			{
				for(int i=0;i<AutoInfo.GetModCount();i++)
				{
					if(AutoInfo.GetMod(i).index == CurSel)
					{
						if(AutoInfo.GetMod(i).options.size() > 0)
						{
							for(int j=0;j<(int)AutoInfo.GetMod(i).options.size();j++)
							{
								for(int k=0;k<ModScript[CurSel]->ModOption.GetCount();k++)
								{
									if(AutoInfo.GetMod(i).options[j].OptionId == ModScript[CurSel]->ModOption[k].Id)
									{
										ModScript[CurSel]->ModOption[k].selectedItem = AutoInfo.GetMod(i).options[j].ItemId;
										break;
									}
								}
							}

							ModScript[CurSel]->CheckForSkips();
							CheckConflicts();

							skipOptionDlg = true;
						}
						break;
					}
				}
			}

			if(!skipOptionDlg)
			{
				CModOptionsDlg MODlg(NULL,ModScript[CurSel]);
				int retVal = MODlg.DoModal();
				if(retVal == IDCANCEL)
				{
					ProgressCtrl.ShowWindow(FALSE);
					ProcessBtn.ShowWindow(TRUE);
					ProcessBtn.RedrawWindow();
					AutoInfo.Clear();
					return;
				}
				Invalidate();
				RedrawWindow();
				ModScript[CurSel]->CheckForSkips();
				CheckConflicts();
			}
		}

		// if the mod modifies an existing Restart.fl file, make sure it exists
		for(int i=0;i<ModScript[CurSel]->Data.GetCount();i++)
		{
			if(!ModScript[CurSel]->Data[i].Skip && ModScript[CurSel]->Data[i].subType == MSData::SubType::Restart)
			{
				if(ModScript[CurSel]->Data[i].MethodType != 2 && !ModScript[CurSel]->Data[i].newFile && !PathFileExists(ModScript[CurSel]->Data[i].FileToModify.GetBuffer()))
				{
					ModScript[CurSel]->Data[i].FileToModify.ReleaseBuffer();

					MessageBox("This mod requires an existing Restart.fl file. Please run Freelancer first before trying to activate this mod again.", "Freelancer Mod Manager", MB_ICONINFORMATION);

					AutoInfo.Clear();
					return;
				}
				else
					break;
			}
		}

		if(!ModScript[CurSel]->Activated && !ModScript[CurSel]->Header.SaveSafe)
		{
			for(int i=0;i<numScripts;i++)
			{
				if(ModScript[i]->Activated && ModScript[i]->bModifiesRestart)
				{
					MessageBox("Please deactivate '" + ModScript[i]->Header.Name + "' before activating any non-savesafe mods.", "Freelancer Mod Manager", MB_ICONINFORMATION);
					AutoInfo.Clear();
					return;
				}
			}
		}


		CString ConflictText2, PossibleText, ExclusiveText;
		for(int i=0;i<numScripts;i++)
		{
			if(Conflicts[i][CurSel] == 1)
			{
				if(PossibleText.GetLength() <= 0)
					PossibleText = "Because certain other mods modify the same files (namely ";
				PossibleText += ModScript[i]->Header.Name + ", ";
			}
			else if(Conflicts[i][CurSel] == 2)
			{
				if(ModScript[CurSel]->Header.Exclusive)
				{
					if(ExclusiveText.GetLength() <= 0)
						ExclusiveText = "This mod is exclusive, meaning that no other mods can be active. Please deactivate ";
					ExclusiveText += ModScript[i]->Header.Name + ", ";
				}
				else if(ModScript[i]->Header.Exclusive)
				{
					if(ExclusiveText.GetLength() <= 0)
						ExclusiveText = "Please deactivate the exclusive mod '" + ModScript[i]->Header.Name + "'";
				}
				else
				{
					if(ConflictText2.GetLength() <= 0)
						ConflictText2 = "FLMM has determined that this mod conflicts with the following mods: ";
					ConflictText2 += ModScript[i]->Header.Name + (ModScript[i]->Header.Exclusive ? " (exclusive), " : ", ");
				}
			}
		}
		if(ExclusiveText.GetLength() > 0)
		{
			if(ExclusiveText.Right(2) == ", ")
				ExclusiveText = ExclusiveText.Left(ExclusiveText.GetLength()-2);
			ExclusiveText += " before trying to activate this mod.";
			MessageBox(ExclusiveText,"Freelancer Mod Manager",MB_OK | MB_ICONERROR);
			AutoInfo.Clear();
			return;
		}
		else if(ConflictText2.GetLength() > 0)
		{
			ConflictText2 = ConflictText2.Left(ConflictText2.GetLength()-2);
			ConflictText2 += "\nThere is a very good chance that this mod won't activate properly, and it might cause weird things to happen in-game.\n\nDo you still wish to activate this mod?";
			if(MessageBox(ConflictText2,"Freelancer Mod Manager",MB_YESNO | MB_ICONERROR) == IDYES && MessageBox("Are you really sure that you want to do this?",NULL,MB_YESNO | MB_ICONQUESTION) == IDYES)
			{

			}
			else
			{
				AutoInfo.Clear();
				return;
			}
			UpdateWindow();
		}
		else if(PossibleText.GetLength() > 0)
		{
			PossibleText = PossibleText.Left(PossibleText.GetLength()-2);
			PossibleText += "),\nFLMM cannot guarantee that this mod will work correctly with those other activated mods.\nIt'll probably work, but there's a chance it might not.\n\nDo you still wish to activate this mod?";
			if(MessageBox(PossibleText,"Freelancer Mod Manager",MB_YESNO | MB_ICONEXCLAMATION) == IDNO)
			{
				AutoInfo.Clear();
				return;
			}
			UpdateWindow();
		}
	}

	ConflictText = "";
	UpdateData(FALSE);

	AfxBeginThread(&CFLModManagerDlg::ModProcessingThread, (LPVOID)this);
}

afx_msg LRESULT CFLModManagerDlg::ContinueAutomation(WPARAM state, LPARAM)
{
	if(state != AUTOFLMM_CONTINUE)
		AutoInfo.state = state;

	switch(AutoInfo.state)
	{
	case AUTOFLMM_START:
		if(AutoInfo.type == CAutomationInfo::Type::Toggle)
		{
			ModListCtrl.SetItemState(AutoInfo.GetMod(0).index, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
			ModListCtrl.EnsureVisible(AutoInfo.GetMod(0).index, FALSE);
			AutoInfo.state = AUTOFLMM_ACTIVATING;
			PostMessage(WM_COMMAND,IDC_PROCESS);
			return 0;
		}
		// Purposely fall through for the other states)

	case AUTOFLMM_PREDEACTIVATING:
			//Deactivate all mods (except any specified mods) first
			for(int i=0;i<numScripts;i++)
			{
				if(ModScript[i]->Activated)
				{
					bool foundDup = false;
					for(int j=0;j<AutoInfo.GetModCount();j++)
						if(AutoInfo.GetMod(j).index == i)
							foundDup = true;

					if(!foundDup)
					{
						ModListCtrl.SetItemState(i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
						ModListCtrl.EnsureVisible(i, FALSE);
						PostMessage(WM_COMMAND,IDC_PROCESS);
						return 0;
					}
				}
			}
			AutoInfo.state = AUTOFLMM_ACTIVATING;
			// Purposely fall through, since no more mods need to be deactivated

	case AUTOFLMM_ACTIVATING:
		{
			if(AutoInfo.type == CAutomationInfo::Type::Toggle)
			{
				AutoInfo.Clear();

				if(ExitApp)
					PostMessage(WM_COMMAND, IDOK);
			}
			else
			{
				//Activate the specified mod(s)
				for(int i=0;i<AutoInfo.GetModCount();i++)
				{
					if(!ModScript[AutoInfo.GetMod(i).index]->Activated)
					{
						ModListCtrl.SetItemState(AutoInfo.GetMod(i).index, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
						ModListCtrl.EnsureVisible(AutoInfo.GetMod(i).index, FALSE);
						PostMessage(WM_COMMAND, IDC_PROCESS);
						return 0;
					}
				}

				//Now that all the proper mods have been activated, launch Freelancer or FLServer
				STARTUPINFO si;
				PROCESS_INFORMATION pi;

				ZeroMemory( &si, sizeof(si) );
				si.cb = sizeof(si);
				ZeroMemory( &pi, sizeof(pi) );

				CString CmdLine = Directory;
				if(AutoInfo.type == CAutomationInfo::Type::AALGame || AutoInfo.type == CAutomationInfo::Type::ALDGame)
					CmdLine += "\\EXE\\Freelancer.exe";
				else if(AutoInfo.type == CAutomationInfo::Type::AALServer || AutoInfo.type == CAutomationInfo::Type::ALDServer)
					CmdLine += "\\EXE\\flserver.exe";

				CString ExeDir = Directory + "\\EXE";

				BOOL result = CreateProcess(NULL,CmdLine.GetBuffer(),NULL,NULL,false,NULL,NULL,ExeDir.GetBuffer(),&si,&pi);
				CmdLine.ReleaseBuffer();
				ExeDir.ReleaseBuffer();
				if(result)
				{
					if(AutoInfo.type == CAutomationInfo::Type::ALDGame || AutoInfo.type == CAutomationInfo::Type::ALDServer)
					{
						AfxBeginThread(FLExit,(LPVOID)pi.hProcess);
						AutoInfo.state = AUTOFLMM_WAITING;
						CloseWindow();
					}
					else
					{
						PostMessage(WM_COMMAND, IDOK);
						return 1;
					}
				}
				else
				{
					MessageBox("Error launching '" + CmdLine + "'!","Error",MB_OK);
					AutoInfo.Clear();
				}
			}
		}
		break;

	case AUTOFLMM_WAITING:
		if(AutoInfo.type == CAutomationInfo::Type::Toggle)
			AutoInfo.Clear();
		break;

	case AUTOFLMM_DEACTIVATING:
		for(int i=0;i<AutoInfo.GetModCount();i++)
		{
			if(ModScript[AutoInfo.GetMod(i).index]->Activated)
			{
				ModListCtrl.SetItemState(AutoInfo.GetMod(i).index, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
				ModListCtrl.EnsureVisible(AutoInfo.GetMod(i).index, FALSE);
				PostMessage(WM_COMMAND,IDC_PROCESS);

				return 0;
			}
		}

		AutoInfo.Clear();

		if(ExitApp)
			PostMessage(WM_COMMAND, IDOK);

		break;

	case AUTOFLMM_ERROR:
		theApp.AppRetVal = 1;

		AutoInfo.Clear();
		break;
	}

	return 0;
}

void CFLModManagerDlg::OnLvnItemchangedModlist(NMHDR *pNMHDR, LRESULT *pResult)
{
	if(bModProcessingThreadActive)
		return;

	int CurSel = -1;
	//if(pNMHDR)
	//{
	//	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	//	CurSel = pNMLV->iItem;
	//}
	//else
		CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
	{
		ProcessBtn.EnableWindow(FALSE);
		DeleteBtn.EnableWindow(FALSE);
		return;
	}

	ProcessBtn.EnableWindow(TRUE);
	DeleteBtn.EnableWindow(TRUE);

	//if(!ProcessBtn.IsWindowVisible())
	//	ProcessBtn.ShowWindow(TRUE);

	ConflictText = "";
	for(int i=0;i<numScripts;i++)
	{
		if(Conflicts[i][CurSel] == 2)
		{
			if(ConflictText.GetLength() <= 0)
				ConflictText = "This mod conflicts with the following mods: ";
			ConflictText += ModScript[i]->Header.Name + ", ";
		}
	}
	if(ConflictText.GetLength() > 0)
	{
		ConflictText = ConflictText.Left(ConflictText.GetLength()-2);
		//GetDlgItem(IDC_PROCESS)->ShowWindow(FALSE);
	}
	CWnd::FromHandle(m_hWnd)->UpdateData(FALSE);

	if(ModScript[CurSel]->Header.URL.GetLength() > 0)
	{
		ModLinkBtn.SetURL(ModScript[CurSel]->Header.URL);
		ModLinkBtn.ShowWindow(TRUE);
	}
	else
		ModLinkBtn.ShowWindow(FALSE);
	ModLinkBtn.Invalidate(TRUE);

	


	GetDlgItem(IDC_AUTHORS)->SetWindowText(ModScript[CurSel]->Header.Author);
	GetDlgItem(IDC_DESCRIPTION)->SetWindowText(ModScript[CurSel]->Header.Description);
	if(ModScript[CurSel]->ReadmeLoc.GetLength() > 0)
		ReadmeBtn.EnableWindow(TRUE);
	else
		ReadmeBtn.EnableWindow(FALSE);

	if(ModScript[CurSel]->Activated)
	{
		GetDlgItem(IDC_PROCESS)->SetWindowText("Deactivate mod");
		ProcessBtn.SetIcon(IDI_CANCEL,NULL);
		//GetDlgItem(IDC_PROCESS)->EnableWindow(FALSE);
		//GetDlgItem(IDC_RESTORE)->EnableWindow(TRUE);
	}
	else
	{
		GetDlgItem(IDC_PROCESS)->SetWindowText("Activate mod");
		ProcessBtn.SetIcon(IDI_OK,NULL);
		//GetDlgItem(IDC_PROCESS)->EnableWindow(TRUE);
		//GetDlgItem(IDC_RESTORE)->EnableWindow(FALSE);
	}
	
	ModListCtrl.SetFocus();

	if(pResult)
		*pResult = 0;
}

void CFLModManagerDlg::RefreshModList(void)
{
	CString tmp;

	CheckConflicts();

	int LastSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(LastSel < 0)
		LastSel = 0;

	ModListCtrl.SetRedraw(FALSE);
	ModListCtrl.DeleteAllItems();

	LVITEM Item;
	for(int i=0;i<numScripts;i++)
	{
		tmp = ModScript[i]->Header.Name;
		Item.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM;
		Item.iItem = i;
		Item.lParam = i;
		Item.iSubItem = 0;
		Item.pszText = tmp.GetBuffer();
		tmp.ReleaseBuffer();
		if(ModScript[i]->Activated)
		{
			Item.iImage = 0;
		}
		else
			Item.iImage = 1;

		ModListCtrl.InsertItem(&Item);
	}

	if(ModListCtrl.GetItemCount() > 0)
	{
		ModListCtrl.SetItemState(LastSel, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		ModListCtrl.EnsureVisible(LastSel, FALSE);
	}

	ModListCtrl.SetRedraw(TRUE);

	//OnLbnSelchangeModlist();
	OnLvnItemchangedModlist(NULL,NULL);
}

bool CFLModManagerDlg::LoadMods(void)
{
	CWaitCursor wc;
	CFileFind finder;
	CString tmp,ScriptPath;

	for(int i=0;i<numScripts;i++)
	{
		if(ModScript[i])
			delete ModScript[i];
		ModScript[i] = NULL;
	}
	numScripts = 0;

	LPSTR AppPath = new char[200];
	//GetModuleFileName(NULL,AppPath,200);
	GetCurrentDirectory(200,AppPath);
	ScriptPath = AppPath;
	ScriptPath += "\\mods";

	if(!SetCurrentDirectory(ScriptPath.GetBuffer()))
	{
		ScriptPath.ReleaseBuffer();
		Log("Unable to find \\mods subdirectory!");
		return false;
	}
	ScriptPath.ReleaseBuffer();
	BOOL bWorking = finder.FindFile("*.*");

	while (bWorking)
	{
		bWorking = finder.FindNextFile();

		// skip . and .. files; otherwise, we'd
		// recur infinitely!
		if (finder.IsDots())
			continue;

		// if it's a directory, recursively search it
		if (finder.IsDirectory())
		{
			ModScript[numScripts] = new CModScript();
			Log("--------------------");
			Log("Found mod: " + finder.GetFilePath());
			SetCurrentDirectory(finder.GetFilePath());
			if(!ModScript[numScripts]->Load(finder.GetFilePath(), finder.GetFileTitle()))
			{
				SetCurrentDirectory(ScriptPath.GetBuffer());
				ScriptPath.ReleaseBuffer();
				Log("Unable to load mod!");
				//Log("--------------------");
				if(ModScript[numScripts])
					delete ModScript[numScripts];
				ModScript[numScripts] = NULL;
				ErrorLoading = true;
				continue;
			}
			SetCurrentDirectory(ScriptPath.GetBuffer());
			ScriptPath.ReleaseBuffer();
			Log("'" + ModScript[numScripts]->Header.Name + "' successfully loaded");
			//Log("--------------------");
			numScripts++;
			if(numScripts >= MAX_NUM_MODS)
			{
				Log("Maximum number of mods reached; stopping search");
				break;
			}
		}
	}
	Log("--------------------");
	finder.Close();
	SetCurrentDirectory(AppPath);
	delete AppPath;

	RefreshModList();
	UpdateData(FALSE);

	return true;
}

bool CFLModManagerDlg::LoadMod(int CurSel)
{
	CWaitCursor wc;
	CFileFind finder;
	CString ScriptPath;

	ScriptPath = ModScript[CurSel]->ScriptDir;

	if(!SetCurrentDirectory(ScriptPath.GetBuffer()))
	{
		ScriptPath.ReleaseBuffer();
		Log("Unable to find \\mods\\" + ModScript[CurSel]->ScriptDirTitle + " subdirectory!");
		return false;
	}

	
	if(ModScript[CurSel])
		delete ModScript[CurSel];
	ModScript[CurSel] = NULL;

	ScriptPath.ReleaseBuffer();
	finder.FindFile("*.*");

		
	ModScript[CurSel] = new CModScript();
	Log("--------------------");
	Log("Reloading mod: " + finder.GetFilePath());
	SetCurrentDirectory(finder.GetFilePath());
	if(!ModScript[CurSel]->Load(finder.GetFilePath(), finder.GetFileTitle()))
	{
		SetCurrentDirectory(ScriptPath.GetBuffer());
		ScriptPath.ReleaseBuffer();
		Log("Unable to reload mod!");
		//Log("--------------------");
		if(ModScript[CurSel])
			delete ModScript[CurSel];
		ModScript[CurSel] = NULL;
		ErrorLoading = true;
	}
	SetCurrentDirectory(ScriptPath.GetBuffer());
	ScriptPath.ReleaseBuffer();
	Log("'" + ModScript[CurSel]->Header.Name + "' successfully reloaded");

	Log("--------------------");
	finder.Close();

	RefreshModList();
	UpdateData(FALSE);

	return true;
}

void CFLModManagerDlg::RestoreBackups(CString Path,int &numFilesRestored,int &numDirsDeleted)
{
	CFileFind finder;
	CString tmp;
	int numFiles = 0;
	bool DeleteFolder = false;

	LPSTR AppPath = new char[300];
	GetCurrentDirectory(300,AppPath);

	SetCurrentDirectory(Path);
	BOOL bWorking = finder.FindFile("*.*");

	while (bWorking)
	{
		bWorking = finder.FindNextFile();

		// skip . and .. files; otherwise, we'd
		// recur infinitely!
		if (finder.IsDots())
			continue;
		// if it's a directory, recursively search it
		else if (finder.IsDirectory())
		{
			RestoreBackups(finder.GetFilePath(),numFilesRestored,numDirsDeleted);
		}
		else if(finder.GetFileName() == "autodeletefolder.flmmbak")
		{
			DeleteFolder = true;
			SHDeleteFile(finder.GetFilePath());
		}
		else if(finder.GetFileName().Right(8) == ".flmmbak")
		{
			tmp = finder.GetFilePath();
			tmp = tmp.Mid(0,tmp.GetLength()-8);
			if(SHCopyFile(finder.GetFilePath(),tmp))
			{
				SHDeleteFile(finder.GetFilePath());
				numFilesRestored++;
			}
			numFiles++;
		}
		else
		{
			numFiles++;
		}
	}
	finder.Close();
	SetCurrentDirectory(AppPath);
	delete AppPath;

	if(numFiles == 0 && DeleteFolder)
	{
		RemoveDirectory(Path.GetBuffer());
		Path.ReleaseBuffer();
		numDirsDeleted++;
	}
}

void CFLModManagerDlg::OnBnClickedViewreadme()
{
	int CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
		return;

	if(ModScript[CurSel]->ReadmeLoc.GetLength() <= 0)
		return;

	ShellExecute(m_hWnd,"open",ModScript[CurSel]->ReadmeLoc.GetBuffer(),"",ModScript[CurSel]->ScriptDir.GetBuffer(),SW_RESTORE);
	ModScript[CurSel]->ReadmeLoc.ReleaseBuffer();
	ModScript[CurSel]->ScriptDir.ReleaseBuffer();
}

void CFLModManagerDlg::OnFileExit()
{
	OnOK();
}

void CFLModManagerDlg::OnHelpAbout()
{
	CAboutDlg dlgAbout;
	dlgAbout.DoModal();
}

void CFLModManagerDlg::OnToolsRestorebackups()
{
/*
	bool Found = false;
	for(int i=0;i<numScripts;i++)
	{
		if(ModScript[i]->Activated)
		{
			Found = true;
			break;
		}
	}

	if(MessageBox("This will restore all the backup files created when activating mods.\nUse this feature only if you couldn't properly deactivate a mod. Continue?","Freelancer Mod Manager",MB_YESNO | MB_ICONEXCLAMATION) == IDNO)
		return;

	if(Found)
	{
		if(MessageBox("There are mods currently activated. Are you sure that you wish to restore all backups?","Freelancer Mod Manager",MB_YESNO | MB_ICONEXCLAMATION) == IDNO)
			return;
	}
*/
	if(theApp.IsFreelancerRunning())
	{
		MessageBox("Please close Freelancer before restoring backups.");
		return;
	}
	else if(theApp.IsFLServerRunning())
	{
		MessageBox("Please close FLServer before restoring backups.");
		return;
	}

	int numRestored = 0,numDirsDeleted = 0;
	CWaitCursor wc;
	RestoreBackups(Directory,numRestored,numDirsDeleted);

	CString Tmp;
	int j=1;
	while(true)
	{
		Tmp.FormatMessage(theDlg->Directory + "\\EXE\\flmm%1!d!.dll",j);
		if(PathFileExists(Tmp.GetBuffer()))
		{
			Tmp.ReleaseBuffer();
			SHDeleteFile(Tmp);
		}
		else
		{
			Tmp.ReleaseBuffer();
		}
		j++;
		if(j>=20)
			break;
	}

	char buf[80];
	sprintf(buf,"%d files restored and %d directories deleted",numRestored,numDirsDeleted);
	Log(buf);
	MessageBox(buf);
	CString LastMod = CombineModNames();
	if(MoveSGs)
		MoveSavedGames("",LastMod);
	for(int i=0;i<numScripts;i++)
		ModScript[i]->SetActivationState(false);
	RefreshModList();
	if(MoveSGs)
		MoveSavedGames(CombineModNames(),"");
}

void CFLModManagerDlg::OnHelpReadme()
{
	ShellExecute(m_hWnd,"open",theApp.AppDir + "\\readme.txt","",theApp.AppDir,SW_RESTORE);
}

void CFLModManagerDlg::OnFileLaunchfreelancer()
{
	if(!bModProcessingThreadActive)
	{
		ShellExecute(m_hWnd,"open",Directory + "\\EXE\\Freelancer.exe","",Directory + "\\EXE",SW_RESTORE);
		if(CloseFLMM)
			OnOK();
	}
}

void CFLModManagerDlg::OnFileLaunchflserver()
{
	if(!bModProcessingThreadActive)
	{
		ShellExecute(m_hWnd,"open",Directory + "\\EXE\\flserver.exe","",Directory + "\\EXE",SW_RESTORE);
		if(CloseFLMM)
			OnOK();
	}
}

void CFLModManagerDlg::CheckConflicts(void)
{
	for(int i=0;i<MAX_NUM_MODS;i++)
		for(int j=0;j<MAX_NUM_MODS;j++)
			Conflicts[i][j] = 0;

	for(i=0;i<numScripts;i++)
	{
		if(ModScript[i]->Activated)
		{
			for(int j=0;j<numScripts;j++)
			{
				if(ModScript[i] != ModScript[j])
				{
					Conflicts[i][j] = ModScript[i]->CheckForConflicks(ModScript[j]);
				}
			}
		}
	}
}

void CFLModManagerDlg::OnBnClickedDeletemod()
{
	int CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
		return;

	if(ModScript[CurSel]->Activated == true)
		return;

	CString Name = ModScript[CurSel]->Header.Name;

	if(MessageBox("Are you sure that you wish to delete '" + Name + "'?","Delete Mod",MB_YESNO) == IDNO)
		return;

	if(!SHDeleteFile(ModScript[CurSel]->ScriptDir,true))
	{
		Log("Error: unable to delete mod '" + Name + "'");
		MessageBox("Unable to delete mod '" + Name + "'!");
		return;
	}
	LoadMods();
	RefreshModList();

	Log("Mod '" + Name + "' deleted");
	MessageBox("Mod '" + Name + "' deleted");
}

void CFLModManagerDlg::OnToolsOpenmodsfolder()
{
	ShellExecute(m_hWnd,"open",theApp.AppDir + "\\mods","",theApp.AppDir + "\\mods",SW_RESTORE);
}

void CFLModManagerDlg::OnToolsOpensavedgamefolder()
{
	ShellExecute(m_hWnd,"open",GetSavedGameDir(),"",GetSavedGameDir(),SW_RESTORE);
}

void CFLModManagerDlg::OnHelpHowdoimakeamodworkwithflmm()
{
	ShellExecute(m_hWnd,"open",theApp.AppDir + "\\howto.html","",theApp.AppDir,SW_RESTORE);
}

void CFLModManagerDlg::OnHelpViewf()
{
	ShellExecute(m_hWnd,"open",theApp.AppDir + "\\faq.html","",theApp.AppDir,SW_RESTORE);
}

void CFLModManagerDlg::OnToolsDeleteautosave()
{
	if(MessageBox("This will delete the singleplayer AutoSave, which can cause Freelancer to crash when loading up.\nContinue?","Delete AutoSave",MB_YESNO) == IDNO)
		return;

	CString AutoSaveLoc = GetSavedGameDir() + "\\Autosave.fl";

	if(PathFileExists(AutoSaveLoc.GetBuffer()))
	{
		AutoSaveLoc.ReleaseBuffer();
		if(SHDeleteFile(AutoSaveLoc))
		{
			//MessageBox("AutoSave.fl successfully deleted.");
		}
		else
		{
			MessageBox("Unable to delete '" + AutoSaveLoc + "'!");
		}
	}
	else
	{
		AutoSaveLoc.ReleaseBuffer();
		MessageBox("No autosave exists.");
	}
}
void CFLModManagerDlg::OnHelpCheckfornewversion()
{
	//ShellExecute(m_hWnd,"open","http://flmm.hopto.org","",theApp.AppDir,SW_RESTORE);
	ShellExecute(m_hWnd,"open","http://flmm.fllistserver.com","",theApp.AppDir,SW_RESTORE);
}

void CFLModManagerDlg::OnHelpVisitlancersreactor()
{
	ShellExecute(m_hWnd,"open","http://www.lancersreactor.com","",theApp.AppDir,SW_RESTORE);
}

void CFLModManagerDlg::OnNMCustomdrawModlist(NMHDR *pNMHDR, LRESULT *pResult)
{
	NMLVCUSTOMDRAW* pLVCD = reinterpret_cast<NMLVCUSTOMDRAW*>( pNMHDR );

	*pResult = CDRF_DODEFAULT;

	// If this is the beginning of the control's paint cycle, request
	// notifications for each item.

	if ( CDDS_PREPAINT == pLVCD->nmcd.dwDrawStage )
	{
		*pResult = CDRF_NOTIFYITEMDRAW;
	}
	else if ( CDDS_ITEMPREPAINT == pLVCD->nmcd.dwDrawStage )
	{
		//COLORREF crText = RGB(0,128,0);
		COLORREF crText = DMColor;

		if(ModScript[pLVCD->nmcd.dwItemSpec]->Activated)
		{
			crText = AMColor;
		}
		else
		{
			for(int i=0;i<numScripts;i++)
			{
				if(Conflicts[i][pLVCD->nmcd.dwItemSpec] == 1)
				{
					crText = PMColor;
				}
				else if(Conflicts[i][pLVCD->nmcd.dwItemSpec] == 2)
				{
					crText = IMColor;
					break;
				}
			}
		}

		// Store the color back in the NMLVCUSTOMDRAW struct.
		pLVCD->clrText = crText;

		// Tell Windows to paint the control itself.
		*pResult = CDRF_DODEFAULT;
	}
}

void CFLModManagerDlg::OnOptionsShowsplashscreen()
{
	ShowSplash = ShowSplash ? 0 : 1;

	UpdateMenuChecks();
}

void CFLModManagerDlg::OnOptionsCloseflmm()
{
	CloseFLMM = CloseFLMM ? 0 : 1;

	UpdateMenuChecks();
}

void CFLModManagerDlg::OnOptionsMakemodifiedfilesreadonly()
{
	MakeFilesReadOnly = MakeFilesReadOnly ? 0 : 1;

	UpdateMenuChecks();
}

void CFLModManagerDlg::OnLvnItemActivateModlist(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMIA = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);

	OnBnClickedProcess();

	*pResult = 0;
}

void CFLModManagerDlg::UpdateMenuChecks(void)
{
	CMenu *appMenu = GetMenu();
	appMenu = appMenu->GetSubMenu(1);

	appMenu->CheckMenuItem(ID_OPTIONS_SHOWSPLASHSCREEN,ShowSplash ? MF_CHECKED : MF_UNCHECKED);
	appMenu->CheckMenuItem(ID_OPTIONS_CLOSEFLMMWHENLAUNCHINGFREELANCERORFLSERVER,CloseFLMM ? MF_CHECKED : MF_UNCHECKED);
	appMenu->CheckMenuItem(ID_OPTIONS_MAKEMODIFIEDFILESREAD,MakeFilesReadOnly ? MF_CHECKED : MF_UNCHECKED);
	appMenu->CheckMenuItem(ID_OPTIONS_DISABLEAUTOSAVE,AutoSaveDisabled ? MF_CHECKED : MF_UNCHECKED);
	appMenu->CheckMenuItem(ID_OPTIONS_AUTOMATICALLYMOVESAVEDGAMES,MoveSGs ? MF_CHECKED : MF_UNCHECKED);
	appMenu->CheckMenuItem(ID_OPTIONS_ENABLESAVERESTORE,bEnableSaveRestore ? MF_CHECKED : MF_UNCHECKED);
	appMenu->CheckMenuItem(ID_OPTIONS_ENABLEMODCACHING,bEnableModCaching ? MF_CHECKED : MF_UNCHECKED);
	appMenu->CheckMenuItem(ID_OPTIONS_CHECKFORMODUPDATESONACTIVATING,bAutoCheckforUpdates ? MF_CHECKED : MF_UNCHECKED);
	appMenu->CheckMenuItem(ID_OPTIONS_USENEWLISTSERVER,bUseNewListserver ? MF_CHECKED : MF_UNCHECKED);
	
}

void CFLModManagerDlg::OnOptionsDisableautosave()
{
	CString AutoSaveLoc = GetSavedGameDir() + "\\Autosave.fl";

	if(!PathFileExists(AutoSaveLoc.GetBuffer()))
	{
		AutoSaveLoc.ReleaseBuffer();
		AutoSaveDisabled = false;
		MessageBox("No Autosave found! Please make one before disabling it.");
		return;
	}
	else
		AutoSaveLoc.ReleaseBuffer();

	if(AutoSaveDisabled)
	{
		MakeReadOnly(AutoSaveLoc,false);
		AutoSaveDisabled = false;
	}
	else
	{
		MakeReadOnly(AutoSaveLoc,true);
		AutoSaveDisabled = true;
	}

	UpdateMenuChecks();
}

void CFLModManagerDlg::OnOptionsAutomaticallymovesavedgames()
{
	for(int i=0;i<numScripts;i++)
	{
		if(ModScript[i]->Activated)
		{
			MessageBox("Please deactivated all mods before changing this option.");
			return;
		}
	}

	MoveSGs = !MoveSGs;

	UpdateMenuChecks();
}

CString CFLModManagerDlg::GetSavedGameDir()
{
	LPSTR MyDocDir = new char[200];
	SHGetSpecialFolderPath(this->m_hWnd, MyDocDir, CSIDL_PERSONAL, true);

	CString AutoSaveLoc = MyDocDir;
	CString tmp;
	delete[] MyDocDir;


	tmp = AutoSaveLoc + "\\My Games\\Freelancer\\Accts\\SinglePlayer";
	if(PathFileExists(tmp.GetBuffer()))
	{
		tmp.ReleaseBuffer();
		AutoSaveLoc += "\\My Games\\Freelancer\\Accts\\SinglePlayer";
	}
	else
	{
		tmp.ReleaseBuffer();
		tmp = AutoSaveLoc + "\\My Games\\Freelancer Trial\\Accts\\SinglePlayer";
		if(PathFileExists(tmp.GetBuffer()))
		{
			tmp.ReleaseBuffer();
			AutoSaveLoc += "\\My Games\\Freelancer Trial\\Accts\\SinglePlayer";

		}
		else
		{
			tmp.ReleaseBuffer();
			AutoSaveLoc += "\\My Games\\Freelancer\\Accts\\SinglePlayer";
		}
	}

	return AutoSaveLoc;
}

BOOL CAboutDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	JesusLink.SetURL("http://www.greatcom.org/resources/whoisjesusorig/hiscoming.html");
	JesusLink.SetColours(JesusLink.GetLinkColour(),JesusLink.GetLinkColour(),JesusLink.GetHoverColour());

	EmailLink.SetURL("mailto:flmmsupport@gmail.com?subject=FLMM donation");
	EmailLink.SetColours(EmailLink.GetLinkColour(),EmailLink.GetLinkColour(),EmailLink.GetHoverColour());

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}

bool CFLModManagerDlg::ChangeFLDir(void)
{
	CFolderDialog dlg(_T("Find Freelancer's folder:"), Directory, this);
	if(dlg.DoModal() == IDOK)
	{	
		Directory = dlg.GetFolderPath();
		//csDisplayName = dlg.GetFolderDisplayName();
		// Use folder path and display name here ...
	}

	return ValidateFLDir(true);
}

bool CFLModManagerDlg::ValidateFLDir(bool AskForFolder)
{
	CString tmp = Directory;
	tmp += "\\EXE\\Freelancer.exe";
	if(PathFileExists(tmp.GetBuffer()))
	{
		tmp.ReleaseBuffer();
		return true;
	}
	else
	{
		tmp.ReleaseBuffer();
		if(AskForFolder)
		{
			if(MessageBox("Unable to find Freelancer's directory ('" + tmp + "' doesn't exist).\nDo you wish to locate Freelancer's directory yourself?",NULL,MB_YESNO) == IDYES)
				return ChangeFLDir();
		}
		return false;
	}
}

void CFLModManagerDlg::OnOptionsChooseadifferentfreelancerdirectory()
{
	for(int i=0;i<numScripts;i++)
	{
		if(ModScript[i]->Activated)
		{
			MessageBox("Please deactivate all mods (or do 'Tools/Restore Backups') before changing directories.");
			return;
		}
	}

	CString tmp = Directory;
	if(!ChangeFLDir())
		Directory = tmp;
	if(tmp != Directory)
		LoadMods();
}

void CFLModManagerDlg::OnChangecolorsDeactivatedmod()
{
	CColorDialog dlg(DMColor);
	if(dlg.DoModal() == IDOK)
	{
		DMColor = dlg.GetColor();
	}
	ModListCtrl.RedrawWindow();
}

void CFLModManagerDlg::OnChangecolorsActivatedmod()
{
	CColorDialog dlg(AMColor);
	if(dlg.DoModal() == IDOK)
	{
		AMColor = dlg.GetColor();
	}
	ModListCtrl.RedrawWindow();
}

void CFLModManagerDlg::OnChangecolorsPossiblyincompatiblemod()
{
	CColorDialog dlg(PMColor);
	if(dlg.DoModal() == IDOK)
	{
		PMColor = dlg.GetColor();
	}
	ModListCtrl.RedrawWindow();
}

void CFLModManagerDlg::OnChangecolorsIncompatiblemod()
{
	CColorDialog dlg(IMColor);
	if(dlg.DoModal() == IDOK)
	{
		IMColor = dlg.GetColor();
	}
	ModListCtrl.RedrawWindow();
}

afx_msg LRESULT CFLModManagerDlg::OnHyperlinkClick(WPARAM wparam, LPARAM lparam)
{
	switch(wparam)
	{
	case IDC_LAUNCHFL:
		OnFileLaunchfreelancer();
		break;
	case IDC_MODDOC:
		OnHelpHowdoimakeamodworkwithflmm();
		break;
	case IDC_FAQ:
		OnHelpViewf();
		break;
	case IDC_FLMMLINK:
		OnHelpCheckfornewversion();
		break;
	}
	return 0;
}

bool CFLModManagerDlg::MoveSavedGames(CString LastMod, CString NewMod)
{
	CString LastModDir,NewModDir;

	CString SGDir = GetSavedGameDir();
	if(!PathFileExists(SGDir.GetBuffer()))
	{
		SGDir.ReleaseBuffer();
		return false;
	}
	SGDir.ReleaseBuffer();

	SavedGameDirs[0] = SGDir;

	for(int i=0;i<3;i++)
	{
		if(SavedGameDirs[i].GetLength() <= 0)
			continue;

		if(LastMod.GetLength() <= 0)
			LastModDir = SavedGameDirs[i];
		else
			LastModDir = SavedGameDirs[i] + "\\" + LastMod;

		if(NewMod.GetLength() <= 0)
			NewModDir = SavedGameDirs[i];
		else
			NewModDir = SavedGameDirs[i] + "\\" + NewMod;

		bool RetVal = SHMoveFile(LastModDir + "\\*.fl",NewModDir + "\\",false);
		if(RetVal)
		{
			if(LastModDir != SavedGameDirs[i])
			{
				RemoveDirectory(LastModDir.GetBuffer());
				LastModDir.ReleaseBuffer();
			}
			if(IsDirectoryEmpty(NewModDir))
			{
				RemoveDirectory(NewModDir.GetBuffer());
				NewModDir.ReleaseBuffer();	
			}
		}
		else
			return false;
	}

	return true;
}

CString CFLModManagerDlg::CombineModNames(void)
{
	CString CombinedName;
	CString ModOptions;
	CString Tmp;
	for(int i=0;i<numScripts;i++)
	{
		if(ModScript[i]->Activated && !ModScript[i]->Header.SaveSafe)
		{
			if(CombinedName.GetLength() > 0)
				CombinedName += "_";
			CombinedName += ModScript[i]->ScriptDir.Mid(theApp.AppDir.GetLength()+6);
			ModOptions = "";
			for(int j=0;j<ModScript[i]->ModOption.GetCount();j++)
			{
				if(!ModScript[i]->ModOption[j].SaveSafe)
				{
					if(ModOptions != "")
						ModOptions += "-";
					Tmp.Format("%d,%d",ModScript[i]->ModOption[j].Id,ModScript[i]->ModOption[j].selectedItem);
					ModOptions += Tmp;
				}
			}
			CombinedName += "-" + ModOptions;
		}
	}
	if(CombinedName.GetLength() <= 0)
		CombinedName = "OriginalSavedGames";

	return CombinedName;
}

void CFLModManagerDlg::OnUser2folder()
{
	CFolderDialog dlg(_T("Find user #2's saved game folder:"), SavedGameDirs[1], this);
	if(dlg.DoModal() == IDOK)
	{	
			SavedGameDirs[1] = dlg.GetFolderPath();
	}
}

void CFLModManagerDlg::OnUser3folder()
{
	CFolderDialog dlg(_T("Find user #2's saved game folder:"), SavedGameDirs[2], this);
	if(dlg.DoModal() == IDOK)
	{	
			SavedGameDirs[2] = dlg.GetFolderPath();
	}
}
void CFLModManagerDlg::PostNcDestroy()
{
	CResizableDialog::PostNcDestroy();

	delete this;
}

void CFLModManagerDlg::OnOK()
{
	DestroyWindow();
}

void CFLModManagerDlg::OnCancel()
{
	if(bModProcessingThreadActive)
		AfxMessageBox("Please wait for the activation/deactivation process to finish before exiting FLMM.\nIt may take up to a couple minutes to complete.", MB_OK);
	else
		DestroyWindow();
}

BOOL CFLModManagerDlg::PreTranslateMessage(MSG* pMsg)
{
	static bool SpaceDown = false, SpaceDownML = false;
	//static bool F5Down = false, F5DownML = false;

	if(m_hAccel)
	{
	  if(::TranslateAccelerator(m_hWnd, m_hAccel, pMsg))
		return(TRUE);
	}

	if(pMsg->message == WM_KEYDOWN)
	{
		if(pMsg->wParam == VK_SPACE)
		{
			//OutputDebugString("Spacebar down\n");
			if(!SpaceDown && GetFocus() == &ModListCtrl)
			{
				SpaceDownML = true;
			}
			SpaceDown = true;
		}
		/*
		else if(pMsg->wParam == VK_F5)
		{
			if(!F5Down && GetFocus() == &ModListCtrl)
			{
				F5DownML = true;
			}
			F5Down = true;
		}
		*/
	}
	else if(pMsg->message == WM_KEYUP)
	{
		if(pMsg->wParam == VK_SPACE)
		{
			//OutputDebugString("Spacebar up\n");
			SpaceDown = false;
			if(SpaceDownML && GetFocus() == &ModListCtrl)
			{
				OnBnClickedProcess();
			}
			SpaceDownML = false;
		}
		/*
		else if(pMsg->wParam == VK_F5)
		{
			F5Down = false;
			if(F5DownML && GetFocus() == &ModListCtrl)
			{
				LoadMods();
				if(ErrorLoading)
				{
					MessageBox("There was a problem while inspecting one or more mods in the \\mods folder. Please read the log for more information.");
					ErrorLoading = false;
				}
			}
			F5DownML = false;
		}
		*/
	}

	return CResizableDialog::PreTranslateMessage(pMsg);
}

bool CFLModManagerDlg::InstallMod(CString Filename, bool bLoadMods)
{
	if(numScripts < 0)
		LoadMods();

	bool Install = false;
	if(Filename.GetLength() <= 0)
		return true;

	ExtractWrapper *wrapper = NULL;
	if(LZMAExtractWrapper::SupportsFormat(Filename))
		wrapper = new LZMAExtractWrapper();
	else if(ZipExtractWrapper::SupportsFormat(Filename) || Filename.Right(6) == ".flmod")
		wrapper = new ZipExtractWrapper();
	else
		return true;

	if(!PathFileExists(Filename))
	{
		delete wrapper;
		Log("Error: unable to find file '" + Filename + "'");
		::MessageBox(NULL,"Unable to find file '" + Filename + "'","Freelancer Mod Manager",MB_ICONERROR);
		return true;
	}

	if(!wrapper->Open(Filename))
	{
		delete wrapper;

		if(Filename.Right(6) == ".flmod")
		{
			wrapper = new LZMAExtractWrapper();
			if(!wrapper->Open(Filename))
			{
				delete wrapper;
				wrapper = NULL;
			}
		}
		else
			wrapper = NULL;
	}

	if(!wrapper)
	{
		Log("Error: archive '" + Filename + "' is not in a recognizable format (possibly corrupt)");
		::MessageBox(NULL,"Archive '" + Filename + "' is not in a recognizable format (possibly corrupt).","Freelancer Mod Manager",MB_ICONERROR);
		return true;
	}

	bool FileInRoot = false;
	bool ValidDirs = false;
	CStringArray DirNames;
	for(int i=0;i<wrapper->GetFileCount();i++)
	{
		CString tmp = wrapper->GetFileName(i);
		if(tmp.GetLength() > 0)
		{
			int Pos = tmp.Find("\\");
			if(Pos >= 0)
			{
				if(tmp.Find("\\",Pos+1) < 0 && tmp.Right(1) == "\\")
				{
					DirNames.Add(tmp.Left(Pos));
					if(tmp.CompareNoCase("data\\") == 0 || tmp.CompareNoCase("dlls\\") == 0 || tmp.CompareNoCase("exe\\") == 0)
					{
						ValidDirs = true;
					}
				}
			}
			else
			{
				FileInRoot = true;
			}
			Pos = tmp.ReverseFind('\\');							
			if(tmp.Mid(Pos+1).CompareNoCase("installinfo.txt") == 0)
			{
				char *buf = NULL;
				if(wrapper->ExtractFile(i, &buf))
				{
					CModInformationDlg ModInfoDlg;
					ModInfoDlg.infoBuf = buf;
					delete[] buf;
					if(ModInfoDlg.DoModal() != IDOK)
					{
						wrapper->Close();
						delete wrapper;
						return true;
					}
				}
			}
		}
	}

	Install = true;
	int pos2 = Filename.ReverseFind('\\');
	int pos1 = Filename.Find(".",pos2);
	CString ModName = Filename.Mid(pos2+1,pos1-pos2-1);
	if(ModName.Right(3) == "[1]" || ModName.Right(3) == "[2]")
		ModName = ModName.Left(ModName.GetLength()-3);

	if(!FileInRoot && !ValidDirs && DirNames.GetCount() > 0)
	{
		Filename = "";
		//CStringArray DeleteList;
		for(int i=0;i<DirNames.GetCount();i++)
		{
			CString ModLoc = theApp.AppDir + "\\mods\\" + DirNames[i];
			if(PathFileExists(ModLoc.GetBuffer()))
			{
				ModLoc.ReleaseBuffer();
				for(int j=0;j<numScripts;j++)
				{
					if(ModScript[j]->Activated && ModScript[j]->ScriptDir == ModLoc)
					{
						if(::MessageBox(NULL,"A mod in this archive overwrites the activated mod '" + ModScript[j]->Header.Name + "'. Should I deactivate it?","Problem",MB_YESNO | MB_ICONQUESTION) == IDYES)
							Install = ModScript[j]->Deactivate(true) && ModScript[j]->Deactivate(false);
						else
							Install = false;

						break;
					}
				}
				if(Install)
				{
					if(::MessageBox(NULL,"One of the mods ('" + DirNames[i] + "') in this archive will overwrite another mod.\nShould I still unzip this archive?","Freelancer Mod Manager",MB_YESNO) == IDYES)
						;//DeleteList.Add(ModLoc);
					else
						Install = false;
				}
			}
			else
				ModLoc.ReleaseBuffer();
		}
		//if(Install)
		//{
		//	for(int j=0;j<DeleteList.GetCount();j++)
		//		SHDeleteFile(DeleteList[j]);
		//}
	}
	else
	{
		Filename = theApp.AppDir + "\\mods\\" + ModName;
		if(PathFileExists(Filename.GetBuffer()))
		{
			Filename.ReleaseBuffer();
			for(int i=0;i<numScripts;i++)
			{
				if(ModScript[i]->Activated && ModScript[i]->ScriptDir == Filename)
				{
					if(::MessageBox(NULL,"This mod overwrites the activated mod '" + ModScript[i]->Header.Name + "'. Should I deactivate it?","Problem",MB_YESNO) == IDYES)
					{
						if(ModScript[i]->Deactivate(true) && ModScript[i]->Deactivate(false))
							Install = true;
						else
							Install = false;
					}
					else
					{
						Install = false;
					}
					break;
				}
			}
			if(Install)
			{
				if(::MessageBox(NULL,"The mod '" + ModName + "' will overwrite an existing mod. Continue?", "Freelancer Mod Manager",MB_YESNO) == IDNO)
					Install = false;
			}
		}
		else
			Filename.ReleaseBuffer();
	}
	if(Install)
	{
		bool Success = true;
		if(Filename.GetLength() <= 0 )
			Filename = theApp.AppDir + "\\mods";
		CreateDirectory(Filename.GetBuffer(), NULL);

		CProgressDlg *ProgressDlg = new CProgressDlg();
		ProgressDlg->Create(IDD_PROGRESS);
		ProgressDlg->SetWindowText("Unzipping mod archive '" + ModName + "'...");
		ProgressDlg->ShowWindow(TRUE);
		ProgressDlg->ProgressCtrl.SetPos(0);
		ProgressDlg->ProgressCtrl.SetRange(0,wrapper->GetFileCount());
		ProgressDlg->ProgressCtrl.SetStep(1);
		ProgressDlg->RedrawWindow();

		for(int i=0;i<wrapper->GetFileCount();i++)
		{
			try
			{
				ProgressDlg->InfoCtrl.SetWindowText(wrapper->GetFileName(i));
				ProgressDlg->InfoCtrl.RedrawWindow();

				if(!wrapper->ExtractFile(i, Filename))
				{
					Success = false;
					break;
				}
			}
			catch(CException *pEx)
			{
				Success = false;
				pEx->ReportError();
				pEx->Delete();
			}
			ProgressDlg->ProgressCtrl.StepIt();
			ProgressDlg->ProgressCtrl.RedrawWindow();
		}
		ProgressDlg->DestroyWindow();
		delete ProgressDlg;

		if(Success && i>0)
		{
			Log("Mod archive '" + ModName + "' successfully extracted");
			::MessageBox(NULL,"Mod archive '" + ModName + "' successfully extracted","Freelancer Mod Manager",MB_OK);
			UnzippedMod = 0;
		}
		else if(Success)
		{
			Log("Error: unable to extract any files from mod archive '" + ModName + "'");
			::MessageBox(NULL,"Error: unable to extract any files from mod archive '" + ModName + "'","Freelancer Mod Manager",MB_OK);
		}
		else
		{
			Log("Error: unable to extract a file from mod archive '" + ModName + "'. File possibly corrupt.");
			::MessageBox(NULL,"Error: unable to extract a file from mod archive '" + ModName + "'\nFile possibly corrupt.","Freelancer Mod Manager",MB_OK);
		}
	}

	wrapper->Close();
	delete wrapper;

	if(Install && bLoadMods)
	{
		ErrorLoading = false;
		if(!LoadMods())
			return false;

		if(UnzippedMod == 0)
		{
			UnzippedMod = -1;
			for(int i=0;i<numScripts;i++)
			{
				if(ModScript[i]->ScriptDir.CompareNoCase(Filename) == 0)
				{
					UnzippedMod = i;
					break;
				}
			}

			if(UnzippedMod >= 0)
			{
				ModListCtrl.SetItemState(UnzippedMod, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
				ModListCtrl.EnsureVisible(UnzippedMod, FALSE);
			}
			ModListCtrl.SetFocus();
		}
	}

	return true;
}

afx_msg LRESULT CFLModManagerDlg::ProcessCmdLine(WPARAM wparam, LPARAM lparam)
{
	if(bModProcessingThreadActive)
	{
		AfxMessageBox("Unable to process command line while activating/deactivating a mod", MB_OK | MB_ICONEXCLAMATION);
		return 1;
	}
	if(AutoInfo.state != AUTOFLMM_NONE)
	{
		AfxMessageBox("Unable to process command line while performing an automation task. Please wait for it to complete, and try again.", MB_OK | MB_ICONEXCLAMATION);
		return 1;
	}

	CSplashFactory factory;
	CString ZipLoc, CmdLine((char*)wparam);
	delete[] (char*)wparam;

	if(CmdLine.Left(1) == "/")
	{
		CString cmd;
		int loc1 = CmdLine.Find("=\"");
		if(loc1 > 0)
		{
			cmd = CmdLine.Mid(1, loc1-1);

			if(cmd.CompareNoCase("toggle") == 0)
				AutoInfo.type = CAutomationInfo::Type::Toggle;
			else if(cmd.CompareNoCase("activateandlaunch") == 0 || cmd.CompareNoCase("al") == 0)
				AutoInfo.type = CAutomationInfo::Type::AALGame;
			else if(cmd.CompareNoCase("activateandlaunchserver") == 0 || cmd.CompareNoCase("als") == 0)
				AutoInfo.type = CAutomationInfo::Type::AALServer;
			else if(cmd.CompareNoCase("ald") == 0)
				AutoInfo.type = CAutomationInfo::Type::ALDGame;
			else if(cmd.CompareNoCase("alsd") == 0)
				AutoInfo.type = CAutomationInfo::Type::ALDServer;
			else
			{
				MessageBox("Command line syntax error encountered: unknown command '" + cmd + "'", "Freelancer Mod Manager", MB_OK | MB_ICONEXCLAMATION);
				return 1;
			}

			int loc2 = CmdLine.Find("\"", loc1+3);
			if(loc2 > 0)
			{
				CString argument = CmdLine.Mid(loc1+2, loc2 - (loc1+2));

				CString modname, buf;
				int optionId = 0, itemId = 0;
				std::vector<MSDataOption> options;
				int bReadingOptions = false;
				for(int i=0;i<=argument.GetLength();i++)
				{
					if(i == argument.GetLength() || argument[i] == ',')
					{
						if(bReadingOptions)
						{
							itemId = CModScript::ToInt(buf.Trim());
							MSDataOption option = {optionId, itemId};
							options.push_back(option);
							optionId = 0;
							continue;
						}
						else if(modname.GetLength() <= 0)
							modname = buf.Trim();
						
						AutoInfo.AddMod(modname, options);

						modname = "";
						buf = "";
					}
					else if(argument[i] == '[')
					{
						modname = buf.Trim();
						buf = "";

						options.clear();
						bReadingOptions = true;
					}
					else if(argument[i] == ':')
					{
						optionId = CModScript::ToInt(buf.Trim());
						buf = "";
					}
					else if(argument[i] == ']')
					{
						itemId = CModScript::ToInt(buf.Trim());
						MSDataOption option = {optionId, itemId};
						options.push_back(option);

						bReadingOptions = false;
						buf = "";
					}
					else
						buf += argument[i];
				}
			}
		}
	}
	else
	{
		ZipLoc = CmdLine;
		ZipLoc.Remove('\"');
	}

	if(ShowSplash && AutoInfo.GetModCount() <= 0 && ZipLoc.Right(6) != ".flmod" && ZipLoc.Right(4) != ".zip" && numScripts < 0)
	{
		if(!factory.Create(RUNTIME_CLASS(CMySplashWnd)))
		{	
			AfxMessageBox(_T("Failed to create splash screen"), MB_OK | MB_ICONSTOP);
			return 1;
		}
	}
	DWORD StartTime = GetTickCount();

	//if(ZipLoc.GetLength() > 0 && ZipLoc.Right(6) == ".flmod")
	//	factory.Close();

	if(!InstallMod(ZipLoc))
	{
		return 1;
	}
	if(ErrorLoading)
	{
		factory.Close();
		MessageBox("There was a problem while inspecting one or more mods in the \\mods folder. Please read the log for more information.");
		ErrorLoading = false;

		CEdit *pEdit = (CEdit*)GetDlgItem(IDC_LOG);
		int loc = LogString.Find("\r\nError");
		if(pEdit && loc >= 0)
		{
			int lineNumber = pEdit->LineFromChar(loc);
			if(lineNumber >= 0)
				pEdit->LineScroll(lineNumber - pEdit->GetFirstVisibleLine());
		}
	}

	if(ShowSplash && !factory.IsClosed())
	{
		DWORD EndTime = GetTickCount();
		if(EndTime-StartTime < 1400)
			Sleep(1400-(EndTime-StartTime));
		factory.Close();
	}

	AutoInfo.CalculateIndices(theApp.AppDir, ModScript, numScripts);
	if(AutoInfo.GetModCount() > 0)
	{
		ExitApp = !Initialized;

		return ContinueAutomation(AUTOFLMM_START);
	}
	else
		ModListCtrl.SetFocus();

	return 0;
}

void CFLModManagerDlg::OnOptionsEnablesaverestore()
{
	if(bEnableSaveRestore)
		bEnableSaveRestore = false;
	else
	{
		bEnableSaveRestore = true;
		EnableSaveRestore("Freelancer Mod Manager",TRUE);
	}

	UpdateMenuChecks();
}

void CFLModManagerDlg::OnOptionsEnablemodcaching()
{
	for(int i=0;i<numScripts;i++)
	{
		if(ModScript[i]->Activated)
		{
			MessageBox("Please deactivate all mods before toggling this feature");
			return;
		}
	}

	if(bEnableModCaching)
	{
		bEnableModCaching = false;

		if(PathFileExists(CString(Directory + "\\DATA\\cache").GetBuffer()))
			if(MessageBox("Do you wish to delete the existing cache files?", "Freelancer Mod Manager", MB_YESNO | MB_ICONQUESTION) == IDYES)
				OnToolsClearmodcache();
	}
	else
		bEnableModCaching = true;

	UpdateMenuChecks();
}

void CFLModManagerDlg::OnNMRclickModlist(NMHDR *pNMHDR, LRESULT *pResult)
{
	CMenu ModMenu;
	LPNMITEMACTIVATE pNMLV = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	//int SelItem = (int)PlayerListCtrl.GetItemData(pNMLV->iItem);
	ModListCtrl.ClientToScreen(&pNMLV->ptAction);

	int CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
		return;

	ModMenu.CreatePopupMenu();
	ModMenu.AppendMenu(MF_STRING,ID_MM_SHOWMODFOLDER,_T("Open mod's &folder"));
	ModMenu.AppendMenu(bModProcessingThreadActive ? (MF_GRAYED | MF_STRING) : MF_STRING,ID_MM_VIEWMODSTATS,_T("View mod's &statistics"));

	bool enableClearCache = !bModProcessingThreadActive && !ModScript[CurSel]->Activated && PathFileExists(CString(Directory + "\\DATA\\cache\\" + ModScript[CurSel]->ScriptDirTitle).GetBuffer());
	ModMenu.AppendMenu(enableClearCache ? MF_STRING : (MF_GRAYED | MF_STRING), ID_MM_CLEARMODSCACHE, _T("&Clear mod's cache"));

	if(ModScript[CurSel]->Header.ModUpdateURL.GetLength() > 0)
		ModMenu.AppendMenu(MF_STRING,ID_MM_MODUPDATE,_T("Check for mod &updates"));
	else
		ModMenu.AppendMenu(MF_GRAYED,ID_MM_MODUPDATE,_T("Check for mod &updates"));
	
	ModMenu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, pNMLV->ptAction.x, pNMLV->ptAction.y, this);

	// TODO: Add your control notification handler code here
	*pResult = 0;
}

afx_msg void CFLModManagerDlg::OnModMenuShowFolder()
{
	int CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
		return;

	ShellExecute(m_hWnd,"open",ModScript[CurSel]->ScriptDir,"",ModScript[CurSel]->ScriptDir,SW_RESTORE);
}

afx_msg void CFLModManagerDlg::OnModMenuViewStats()
{
	int CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
		return;

	CString Format = "Name: %s\nMod version: %.2f\nMinimum FLMM version: %.2f\nSave-safe: %s\nExclusive: %s\nMod update: %s\n\n# of internal data sections: ";
	Format += (ModScript[CurSel]->ModOption.GetCount() > 0 ? "<=" : "");
	Format += "%d";
	Format += ModScript[CurSel]->ModOption.GetCount() > 0 ? "\n# of mod options: %d" : "";
	CString Msg;
	Msg.Format(Format,
		ModScript[CurSel]->Header.Name,
		ModScript[CurSel]->Header.ModVersion,
		ModScript[CurSel]->Header.Version,
		ModScript[CurSel]->Header.SaveSafe ? "true" : "false",
		ModScript[CurSel]->Header.Exclusive ? "true" : "false",
		ModScript[CurSel]->Header.ModUpdateURL.GetLength() > 0 ? "true" : "false",
		ModScript[CurSel]->Data.GetCount(),
		ModScript[CurSel]->ModOption.GetCount());

	MessageBox(Msg,"Freelancer Mod Manager");
}

afx_msg void CFLModManagerDlg::OnModMenuClearModsCache()
{
	int CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
		return;

	if(!SHDeleteFile(Directory + "\\DATA\\cache\\" + ModScript[CurSel]->ScriptDirTitle, true))
		MessageBox("Unable to clear mod's cache!", "Freelancer Mod Manager", MB_ICONEXCLAMATION);
}

afx_msg void CFLModManagerDlg::OnModMenuModUpdate()
{
	int CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
		return;

	if(ModScript[CurSel]->Header.ModUpdateURL.GetLength() <= 0)
	{
		Log("Error: No ModUpdateURL found");
		Log("--------------------");
		return;
	}

	if(ModScript[CurSel]->Activated)
	{
		Log("Error: Deactive the mod first");
		Log("--------------------");
		return;
	}
	
	if(ModUpdater.UpdateMod(CurSel))
	{
		MessageBox("Mod update finished!", "Freelancer Mod Manager",MB_OK | MB_ICONASTERISK);
		LoadMod(CurSel);
		if(ErrorLoading)
		{
			MessageBox("There was a problem while reloading the mod. Please read the log for more information.");
			ErrorLoading = false;
		}
	}
	else
	{
		MessageBox("Mod update failed!", "Freelancer Mod Manager",MB_OK | MB_ICONHAND);
		Log("--------------------");
	}
	
}

void CFLModManagerDlg::OnToolsClearmodcache()
{
	for(int i=0;i<numScripts;i++)
	{
		if(ModScript[i]->Activated)
		{
			MessageBox("Please deactivate all mods first.", "Freelancer Mod Manager");
			return;
		}
	}

	CString cacheDir = Directory + "\\DATA\\cache";
	if(PathFileExists(cacheDir.GetBuffer()))
		MessageBox(SHDeleteFile(cacheDir, true) ? "Mod cache cleared." : "Unable to clear mod cache!", "Freelancer Mod Manager");
	else
		MessageBox("Mod cache is already empty.", "Freelancer Mod Manager");
}

void CFLModManagerDlg::OnToolsReloadmods()
{
	LoadMods();
	if(ErrorLoading)
	{
		MessageBox("There was a problem while inspecting one or more mods in the \\mods folder. Please read the log for more information.");
		ErrorLoading = false;
	}
}

void CFLModManagerDlg::OnToolsCreateVersionXML()
{
	int CurSel = ModListCtrl.GetNextItem(-1,LVNI_SELECTED);
	if(CurSel < 0)
		return;

	if(::MessageBox(NULL,"FLMM will create the needed mod updater structure of '" + ModScript[CurSel]->Header.Name + "'", "Freelancer Mod Manager",MB_OKCANCEL | MB_ICONQUESTION) == IDOK)
	{
		Log("Creating mod updater structure of '" + ModScript[CurSel]->Header.Name + "'");
		
		if (ModScript[CurSel]->Header.ModVersion <= 0)
		{
			Log("Error: No Modversion found!");
			Log("--------------------");
			MessageBox("No Modversion found!");
			return;
		}
		if (ModScript[CurSel]->Header.ModUpdateURL.GetLength() <= 0)
		{
			Log("Error: No Modupdate URL found!");
			Log("--------------------");
			MessageBox("No Modupdate URL found!");
			return;
		}

		if(ModUpdater.CreateStruct(CurSel))
			Log("Done!");
		else
			Log("Error: Failed!");
		Log("--------------------");
	}
}

void CFLModManagerDlg::OnOptionsCheckformodupdatesonactivating()
{
	bAutoCheckforUpdates = bAutoCheckforUpdates ? 0 : 1;

	UpdateMenuChecks();
}

void CFLModManagerDlg::OnOptionsUsenewlistserver()
{
	bUseNewListserver = bUseNewListserver ? 0 : 1;

	UpdateMenuChecks();

	if(theDlg->bUseNewListserver)
	{
		theDlg->ReplaceListserver();
	}
}

void CFLModManagerDlg::ReplaceListserver()
{
	CStdioFile myFile;
	CFileException fileException;
	CStringArray ContentBuffer;
	CString buffer;

	CString FLIni = Directory + "\\EXE\\Freelancer.ini";

	bool bReadOnly = IsReadOnly(FLIni);
	
	if (bReadOnly)
		MakeReadOnly(FLIni, false);

	if(myFile.Open(FLIni,CStdioFile::modeReadWrite,&fileException))
	{
		while(myFile.ReadString(buffer))
		{//TODO
			if ( (buffer.Find("hostname") > -1) /*&& (buffer.Find("gun.fllistserver.com") == -1)*/)
			{
				if ( (buffer.Find(";") > -1) && (!(buffer.Find(";") < buffer.Find("hostname"))) )
				{
					ContentBuffer.Add(buffer);
				}
				else
				{
					ContentBuffer.Add(";;;" + buffer);
					ContentBuffer.Add("hostname = gun.fllistserver.com 			; www.fllistserver.com");
				}
			}
		}

		myFile.Close();

		if(myFile.Open(FLIni,CFile::modeCreate | CStdioFile::modeWrite,&fileException))
		{
			int i = 0;
			int count = ContentBuffer.GetSize();
			while(i < (count))
			{
				myFile.WriteString(ContentBuffer[i]);
				myFile.WriteString("\n");
				i++;
			}
			myFile.Close();	
		}	
		else
		{
			char buf[300];
			sprintf(buf, "Can't open file %s, error = %u\n",FLIni, fileException.m_cause );
			//fileException.ReportError();
			Log(buf);
		}
	}
	else
	{
		char buf[300];
		sprintf(buf, "Can't open file %s, error = %u\n",FLIni, fileException.m_cause );
		//fileException.ReportError();
		Log(buf);
	}
	if(bReadOnly)
		MakeReadOnly(FLIni, true);
}

void CFLModManagerDlg::OnToolsEraselog()
{
	if (!theDlg->ClearLog())
		theDlg->Log("Failed to erase Log");		
}
