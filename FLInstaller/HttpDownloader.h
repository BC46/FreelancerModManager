/*
Module : HTTPDOWNLOADER.H
Purpose: Defines the interface for an MFC class which provides a wrapping for downloading HTTP requests in a 
         synchronous manner via Wininet

Copyright (c) 2006 - 2008 by PJ Naughter (Web: www.naughter.com, Email: pjna@naughter.com)

All rights reserved.

Copyright / Usage Details:

You are allowed to include the source code in any product (commercial, shareware, freeware or otherwise) 
when your product is released in binary form. You are allowed to modify the source code in any way you want 
except you cannot modify the copyright details at the top of each module. If you want to distribute source 
code with your application, then you are only allowed to distribute versions released by the author. This is 
to maintain a single distribution point for the source code. 

*/


////////////////////////////////// Macros /////////////////////////////////////

#pragma once

#ifndef __HTTPDOWNLOADDER_H__
#define __HTTPDOWNLOADDER_H__

#ifndef CHTTPDOWNLOADDER_EXT_CLASS
#define CHTTPDOWNLOADDER_EXT_CLASS
#endif


/////////////////////////// Includes //////////////////////////////////////////

#ifndef __AFXINET_H_
#pragma message("To avoid this message, please put afxinet.h in your pre compiled header (normally stdafx.h)")
#include <afxinet.h>
#endif

#ifndef __AFXMT_H__
#pragma message("To avoid this message, please put afxmt.h in your pre compiled header (normally stdafx.h)")
#include <afxmt.h>
#endif

#ifndef HTTPDOWNLOADER_NO_CERTIFICATE_SUPPORT
#ifndef __WINCRYPT_H__
#pragma message("To avoid this message, please put WinCrypt.h in your pre compiled header (normally stdafx.h)")
#include <WinCrypt.h>
#endif
#endif


/////////////////////////// Classes ///////////////////////////////////////////

//The synchronous downloading API which ChttpDownloadDlg incorporates. If you do not want
//any UI then you can use this class directly
class CHTTPDOWNLOADDER_EXT_CLASS CHttpDownloader
{
public:
//Constructors / Destructors
  CHttpDownloader();
  ~CHttpDownloader();
  
//Methods
  BOOL      Download();  
  BOOL      DeleteDownloadedFile();
  void      AttachSession(HINTERNET hInternetSession);
  HINTERNET DetachSession(); 

//Enums
  enum ConnectionType
  {
    UsePreConfig,  
    DirectToInternet,
    UseProxy,
  };

//Member variables
  CString          m_sURLToDownload;               //The URL to download
  CString          m_sFileToDownloadInto;          //Where to download it to
  CString          m_sProxyServer;                 //The proxy server to use
  CString          m_sProxyUserName;               //The proxy server username to use
  CString          m_sProxyPassword;               //The proxy server password to use
  CString          m_sHTTPUserName;                //The HTTP server username to use
  CString          m_sHTTPPassword;                //The HTTP server password to use
  CString          m_sUserAgent;                   //The HTTP_USER_AGENT header to use
  CString          m_sReferrer;                    //Allows you to customize the HTTP_REFERRER header
  CString          m_sHTTPVerb;                    //The HTTP verb to use (normally would be "GET")
  CString          m_sHTTPVersion;                 //The HTTP version to use (e.g. "HTTP/1.0", "HTTP/1.1" etc)
  ConnectionType   m_ConnectionType;               //The connection type to use  
  BOOL             m_bPromptFileOverwrite;         //Should overwrites result in a prompt, the base CHttpDownloader does not support this
  BOOL             m_bPromptForProxyDetails;       //Should we prompt for proxy credentials if required
  BOOL             m_bPromptForHTTPDetails;        //Should we prompt for HTTP server credentials if required
  BOOL             m_bPromptForCertificateDetails; //Should we prompt for a client certificate if required
  double		       m_dbLimit;                      //For BANDWIDTH Throptling, The value in Bytes / Second to limit the connection to
  ULONGLONG        m_nStartPos;                    //Offset to resume the download at   
  BOOL             m_bNoURLRedirect;               //Set to TRUE, if you do not want 302 redirects to be followed
  DWORD            m_dwReadBufferSize;             //The size of the receive buffer when we read the HTTP response
  BOOL             m_bProxyPreauthentication;      //Should we supply credentials on the first request for the Proxy rather than starting out with anonymous credentials
                                                   //and only authenticating when challenged
  BOOL             m_bHTTPPreauthentication;       //Should we supply credentials on the first request for the HTTP Server rather than starting out with anonymous credentials
                                                   //and only authenticating when challenged
  CString          m_sAcceptTypes;                 //The AcceptTypes header to send
  
//Methods
#ifndef HTTPDOWNLOADER_NO_CERTIFICATE_SUPPORT
  BOOL SetClientCertificate(PCCERT_CONTEXT pClientCertContext); //The client certificate we will use. Note the code makes a copy of the cert context through 
                                                                //CertDuplicateCertificateContext, so client code still needs to destroy the passed in cert context parameter
                                                                //using CertFreeCertificateContext
#endif

protected:
//Member variables
  DWORD            m_dwServiceType;
  HINTERNET        m_hInternetSession;
  HINTERNET        m_hHttpConnection;
  HINTERNET        m_hHttpFile;
  CString          m_sServer;
  CString          m_sObject;
  INTERNET_PORT    m_nPort;
  volatile LONG    m_lAbort;
  CFile            m_FileToDownloadInto;
  CCriticalSection m_csHandles;             //Critical section we use to serialize access to the Wininet handles
#ifndef HTTPDOWNLOADER_NO_CERTIFICATE_SUPPORT  
  PCCERT_CONTEXT   m_pCertContext;
#endif  
 
//Static methods
  static void CALLBACK _OnWininetStatusCallBack(HINTERNET hInternet, DWORD_PTR dwContext, DWORD dwInternetStatus, LPVOID lpvStatusInformation, DWORD dwStatusInformationLength);
  static BOOL QueryStatusNumber(HINTERNET hInternet, DWORD dwFlag, DWORD& dwCode);
  static BOOL QueryStatusCode(HINTERNET hInternet, DWORD& dwCode);
  static BOOL QueryContentLength(HINTERNET hInternet, ULONGLONG& nCode);
  static CString GetErrorMessage(DWORD dwError);
  
//Standard methods
  void ReleaseHandles();
#ifndef HTTPDOWNLOADER_NO_CERTIFICATE_SUPPORT  
  void ReleaseCertContext();
#endif  
  void SetAbort();
  BOOL _Download();  

//Virtual methods
  virtual BOOL    CreateSession();
  virtual BOOL    CreateConnection();
  virtual BOOL    CreateRequest();
  virtual BOOL    DoHTTPAuthentication();
  virtual BOOL    DoProxyAuthentication();
  virtual BOOL    DoCertificateSelection();
  virtual void    OnWininetStatusCallBack(HINTERNET hInternet, DWORD dwInternetStatus, LPVOID lpvStatusInformation, DWORD dwStatusInformationLength);
  virtual void    HandleError(UINT nID, DWORD dwError);
  virtual void    HandleStatusCode(UINT nID, DWORD dwStatusCode);
  virtual DWORD   GetOpenRequestFlags();
  virtual CString GetOptionalHeaders();
  virtual BOOL    HandlePrompt(DWORD& dwError);
  virtual void    SetStatus(UINT nID);
  virtual void    SetStatus(UINT nID, LPCTSTR lpsz1);
  virtual void    SetStatus(LPCTSTR pszStatus);
  virtual BOOL    Abort();
  virtual void    OnGotContentLength(ULONGLONG nContentLength);
  virtual void    OnProgress(ULONGLONG nBytesRead, BOOL bGotFileSize, ULONGLONG nFileSize);
  virtual BOOL    OnDownloadData(const BYTE* pbyData, DWORD dwSize);
};

#endif //__HTTPDOWNLOADDER_H__
