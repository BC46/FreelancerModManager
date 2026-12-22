// Freelancer Mod Manager
// Copyright (C) 2009 Kevin 'Crazy' Köllner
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
#include "ModUpdater.h"
#include "Crc32Dynamic.h"
#include "XMLParser.h"
#include <stdio.h>
//#include <dir.h>
#include "readahead.h"


CModUpdater::CModUpdater(void)
{
}

CModUpdater::~CModUpdater(void)
{
}

bool CModUpdater::UpdateMod(int CurSel, bool stealth)
{
	double version = 0;
	char updatexmlpath[300];
	char tmp[300];
	CString tmppath;
	CString tmphash;
	DWORD dwRetVal;
	DWORD dwBufSize=512;
	TCHAR lpPathBuffer[512];

	theDlg->Log("Starting '" + theDlg->ModScript[CurSel]->Header.Name + "' mod update");

	 // Get the temp path.
    dwRetVal = GetTempPath(dwBufSize, lpPathBuffer);
    if (dwRetVal > dwBufSize || (dwRetVal == 0))
    {
        return false;
    }

	strcpy(updatexmlpath,lpPathBuffer);
	strcat(updatexmlpath, "update.xml");

	if(!Download(theDlg->ModScript[CurSel]->Header.ModUpdateURL + "/update.xml", updatexmlpath))
	{
		theDlg->Log( "Error: Unable to download update.xml");
		CleanUp(updatexmlpath);
		return false;
	}
	theDlg->Log("Debug: downloaded update.xml. Starting to parse it");

	//parse update.xml
	CXMLParser XP;
	if(!XP.Load(updatexmlpath))
	{
		theDlg->Log( "Error: Unable to load update.xml");
		CleanUp(updatexmlpath);
		return false;	
	}

	if(!XP.FindTag("update"))
	{
		theDlg->Log( "Error: unable to find 'update' tag in update.xml");	
		return false;
	}

	if(XP.FindTag("version",false))
	{
		version = ModScript->ToDouble(XP.GetTagDataString());
	}
	else
	{
		theDlg->Log( "Error: unable to find 'version' tag in update.xml");	
		return false;
	}

	if (version == 0)
	{
		theDlg->Log( "Error: no mod version found in update.xml");	
		return false;
	}

	if (version <= theDlg->ModScript[CurSel]->Header.ModVersion)
	{
		theDlg->Log( "Aborted: no mod update needed (local mod version is higher or equals remote mod version)");	
		return true;
	}

	while(XP.FindTag("file"))
	{
		if(XP.FindTag("path",false))
			tmppath = XP.GetTagDataString();
		else
		{
			theDlg->Log( "Error: missing path tag in update.xml");	
			return false;
		}
		
		
		if(XP.FindTag("hash",false))
			tmphash = XP.GetTagDataString();
		else
		{
			theDlg->Log( "Error: missing hash tag in update.xml");	
			return false;
		}
		
		CString filename = tmppath.Mid(tmppath.Find("mods\\" + theDlg->ModScript[CurSel]->ScriptDirTitle) + sizeof("mods\\") + theDlg->ModScript[CurSel]->ScriptDirTitle.GetLength()) ;

		//Check hashes
		theDlg->Log("Debug: check hash of local file and <hash> value");
		theDlg->Log("Debug: local file: " + GetHash(theDlg->ModScript[CurSel]->ScriptDir + "\\" + filename) + ", <hash>: " + tmphash);
		if(tmphash != GetHash(theDlg->ModScript[CurSel]->ScriptDir + "\\" + filename))
		{
			theDlg->Log("Debug: hashes are different, dl the file");
			// download the file
			CString filenamehttp;
		
			filenamehttp = filename.GetString();
			filenamehttp.Replace("\\", "/");
			strcpy(tmp,lpPathBuffer);
			strcat(tmp, filename.Mid(filename.ReverseFind('\\') + 1));
		

			if(!Download(theDlg->ModScript[CurSel]->Header.ModUpdateURL + "/" + filenamehttp, tmp))
			{
				theDlg->Log( "Error: Unable to download '" + filenamehttp + "'");
				//theDlg->Log(theDlg->ModScript[CurSel]->Header.ModUpdateURL + "/" + filenamehttp);
				CleanUp(updatexmlpath);
				CleanUp(tmp);
				return false;
			}

			
			

			//CRC check
			theDlg->Log("Debug: verify the new file");
			if(!VerifyFile(CurSel, tmp, tmphash, filename))
			{
				CleanUp(updatexmlpath);
				CleanUp(tmp);
				return false;
			}
			//Move file
			theDlg->Log("Debug: move the file");
			SHMoveFile(tmp, theDlg->ModScript[CurSel]->ScriptDir + "\\" + filename, false);
		}
		XP.GoUp();
	}
	theDlg->Log("Debug: clean up");
	CleanUp(updatexmlpath);
	theDlg->Log("Mod successfully updated");
	return true;
}

void CModUpdater::CleanUp(CString path)
{
	//Clean Up
	SHDeleteFile(path);
}


bool CModUpdater::Download(CString url, CString path)
{
	if(URLDownloadToFile(0, url, path, 0, 0) == S_OK)
	{
		theDlg->Log("Debug: convert linebreaks");

		// change unix line breaks to dos line breaks

		readahead *f = new readahead(path, 3);
		//printf("%s:\n", argv[i]);
	    if (!f->open())
		{		
			//fputs("Can't open file\n", stderr);	
			theDlg->Log("Error: Can't open file");
			return false;
		}
		FILE *t = tmpfile();
		while ((*f)[0] != EOF)
		{
		if ((*f)[0] == '\r' && (*f)[1] == '\n')
		{
			fputc('\n', t);
			f->advance(2);
		}
		else if ((*f)[0] == '\n')
		{
	        fputc('\n', t);
			f->advance(1);
		}
		else
		{
	        fputc((*f)[0], t);
			f->advance(1);
		}
		}
		delete f;
		rewind(t);
	    FILE *ff = fopen(path, "w");
		if (ff == NULL)
		{
			//fputs("Can't modify file\n", stderr);
			//continue;
			theDlg->Log("Error: Can't modify file");
			return false;
		}
		int c;
		while ((c = fgetc(t)) != EOF)
		fputc(c, ff);
		fclose(t);
		fclose(ff);

		/*
		CStdioFile myUpdateFile;
		CFileException fileUpdateException;
		
		if(!myUpdateFile.Open(path,CStdioFile::modeReadWrite,&fileUpdateException))
		{
			return false;
		}		

		CStringArray contents;
		CString buffer;
		int count = 0;
		while(myUpdateFile.ReadString(buffer))
		{
			theDlg->Log(buffer);
			contents.Add(buffer);
			count++;
		}
		myUpdateFile.Close();
		
		if(!myUpdateFile.Open(path,CFile::modeCreate | CStdioFile::modeWrite,&fileUpdateException))
		{
			return false;
		}	
		int i = 0;
		while(i < (count))
		{
			myUpdateFile.WriteString(contents[i]);
			if(i < (count-1))
				myUpdateFile.WriteString("\n");
			i++;
		}

		myUpdateFile.Close();	
		*/
		return true;
	}
	else
	{
		return false;
	}
}


bool CModUpdater::CreateStruct(int CurSel)
{
	char tmp[300];
	LPSTR modpath = new char[300];
	
	strcpy(modpath, theDlg->ModScript[CurSel]->ScriptDir);
	
	strcpy(tmp, modpath);
	strcat(tmp,"\\update.xml");

	CFileException fileException;
	
	if(!myFile.Open(tmp,CFile::modeCreate | CStdioFile::modeWrite,&fileException))
	{
		return false;
	}
	CWaitCursor wc;

	myFile.WriteString("<update>\n\n<version>\n" + DtoCS(theDlg->ModScript[CurSel]->Header.ModVersion) + "\n</version>\n\n\n");
	strcpy(tmp, modpath);
	strcat(tmp,"\\");
	ScanFolder(tmp);
	myFile.WriteString("</update>");

	myFile.Close();	
	
	return true;
}

void CModUpdater::ScanFolder(CString path)
{
	
	HANDLE fHandle; 
	WIN32_FIND_DATA wfd; 

	fHandle=FindFirstFile(path + "*",&wfd); 

	do 
	{ 
		if (!( (wfd.cFileName[0]=='.') && ( (wfd.cFileName[1]=='.' && wfd.cFileName[2]==0) || wfd.cFileName[1]==0 ) )) 
		{ 			
			{
				if (wfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) 
				{ 
					ScanFolder(path + wfd.cFileName + "\\");
				} 
				else 
				{ 
					CString name = wfd.cFileName;
					if (name.CompareNoCase("update.xml") != 0)
						myFile.WriteString("<file>\n<path>\n" + path + wfd.cFileName + "\n</path>\n<hash>\n" + GetHash(path + wfd.cFileName) + "\n</hash>\n</file>\n\n");
				}
			}
		} 
	} 
	while (FindNextFile(fHandle,&wfd)); 
	FindClose(fHandle);
}

CString CModUpdater::GetHash(CString path)
{
	DWORD dwCrc32, dwErrorCode = NO_ERROR;
	CCrc32Dynamic *pobCrc32Dynamic = NULL;

	pobCrc32Dynamic = new CCrc32Dynamic;

	pobCrc32Dynamic->Init();
	dwErrorCode = pobCrc32Dynamic->FileCrc32Assembly(path, dwCrc32);
	pobCrc32Dynamic->Free();

	delete pobCrc32Dynamic;

	CString strResult;
	if(dwErrorCode == NO_ERROR)
		strResult.Format(_T("%08x"), dwCrc32);
	else
		strResult = "00000000";

	return strResult;
}

bool CModUpdater::VerifyFile(int CurSel, CString path, CString hash, CString filename, bool stealth)
{
	if (GetHash(path) != hash)
	{
		theDlg->Log( "Error: CRC check of '" + filename + "' failed");
		theDlg->Log( "Debug: dl'ed file: " + GetHash(path) + ", hash: " + hash);
		if(!stealth)
		{
			int iRet = Wnd.MessageBox("CRC check failed","Freelancer Mod Manager",MB_ABORTRETRYIGNORE | MB_ICONEXCLAMATION);
			if(iRet == IDRETRY)
			{
				theDlg->Log( "Retrying: downloading '" + filename + "'");
				if(!Download(theDlg->ModScript[CurSel]->Header.ModUpdateURL + "/" + filename, path))
				{
					theDlg->Log( "Error: unable to download '" + filename + "'");
					return false;
				}
				VerifyFile(CurSel, path, hash, filename, stealth);
			}
			else if (iRet == IDABORT)
			{
				theDlg->Log( "Aborted.");
				return false;
			}
			else if (iRet == IDIGNORE)
			{
				theDlg->Log( "Ignoring...");
				return true;
			}
			else
				return false;
		}
		return false;
	}
	return true;
}
