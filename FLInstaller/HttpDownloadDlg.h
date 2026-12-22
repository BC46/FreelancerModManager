/*
Module : HTTPDOWNLOADDLG.H
Purpose: Defines the interface for an MFC dialog which performs HTTP downloads
         similiar to the Internet Explorer download dialog using Wininet

Copyright (c) 1999 - 2008 by PJ Naughter (Web: www.naughter.com, Email: pjna@naughter.com)

All rights reserved.

Copyright / Usage Details:

You are allowed to include the source code in any product (commercial, shareware, freeware or otherwise) 
when your product is released in binary form. You are allowed to modify the source code in any way you want 
except you cannot modify the copyright details at the top of each module. If you want to distribute source 
code with your application, then you are only allowed to distribute versions released by the author. This is 
to maintain a single distribution point for the source code. 

*/


////////////////////////////////// Macros ///////////////////////////

#pragma once

#ifndef __HTTPDOWNLOADDLG_H__
#define __HTTPDOWNLOADDLG_H__

#ifndef CHTTPDOWNLOADDLG_EXT_CLASS
#define CHTTPDOWNLOADDLG_EXT_CLASS
#endif


/////////////////////////// Includes ////////////////////////////////

#ifndef __HTTPDOWNLOADDER_H__
#include "HttpDownloader.h"
#endif


/////////////////////////// Classes /////////////////////////////////

//The dialog class which does the HTTP downloading

class CHTTPDOWNLOADDLG_EXT_CLASS CHttpDownloadDlg : public CDialog, 
                                                    public CHttpDownloader
{
public:
//Constructors / Destructors
	CHttpDownloadDlg(CWnd* pParent = NULL);

protected:
	enum { IDD = IDD_HTTPDOWNLOAD };
	CStatic	m_ctrlStatus;
	CStatic	m_ctrlTransferRate;
	CStatic	m_ctrlTimeLeft;
	CProgressCtrl	m_ctrlProgress;
	CStatic	m_ctrlFileStatus;
	CAnimateCtrl m_ctrlAnimate;

	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	
	afx_msg void OnDestroy();
	virtual void OnCancel();
	afx_msg void OnClose();
  afx_msg LRESULT OnThreadFinished(WPARAM wParam, LPARAM lParam);

	DECLARE_MESSAGE_MAP()
  DECLARE_DYNAMIC(CHttpDownloadDlg);

//Methods
  static UINT _DownloadThread(LPVOID pParam);
  virtual void OnWininetStatusCallBack(HINTERNET hInternet, DWORD dwInternetStatus, LPVOID lpvStatusInformation, DWORD dwStatusInformationLength);
  virtual void DownloadThread();
  virtual void HandleError(UINT nID, DWORD dwError);
  virtual void HandleStatusCode(UINT nID, DWORD dwStatusCode);
  virtual void OnProgress(ULONGLONG nBytesRead, BOOL bGotFileSize, ULONGLONG nFileSize);
  virtual void SetPercentage(int nPercentage);
  virtual void SetTimeLeft(DWORD dwSecondsLeft, ULONGLONG nBytesRead, ULONGLONG nFileSize);
  virtual void SetStatus(LPCTSTR pszStatus);
  virtual void SetTransferRate(double KbPerSecond);
  virtual BOOL DoCertificateSelection();
  virtual BOOL HandlePrompt(DWORD& dwError);
  virtual void OnGotContentLength(ULONGLONG nContentLength);

//Member variables
  CString       m_sFilename;
  CString       m_sError;
  BOOL          m_bSafeToClose;
  CWinThread*   m_pThread;
  ULONGLONG     m_nLastTotalBytes;
  DWORD         m_dwLastPercentage;
  DWORD         m_dwLastProgressTicks;
  DWORD         m_dwStartProgressTicks;
};

#endif //__HTTPDOWNLOADDLG_H__
