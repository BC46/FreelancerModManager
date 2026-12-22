// Freelancer Mod Manager
// Copyright (C) 2011 Kevin 'Crazy' Köllner, Jason Hood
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
#include "ExtractWrapper.h"

CModUpdater::CModUpdater(void)
{
}

CModUpdater::~CModUpdater(void)
{
}

double CModUpdater::UpdateMod(int CurSel, bool stealth)
{
	ModScript = theDlg->ModScript[CurSel];
	theDlg->Log("Starting '" + ModScript->Header.Name + "' mod update.");

	if (!CreateDirectory(ModScript->ScriptDir + "\\Update", NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
    {
		theDlg->Log("Error: Unable to create 'Update' directory!");
        return -1;
    }

	easyhandle = curl_easy_init();
	if (easyhandle == NULL)
	{
		theDlg->Log("Error: Unable to initialize libcurl!");
		return -1;
	}

	ProgressDlg = new CProgressDlg();
	AfxBeginThread(UpdateThread, this);
	ProgressDlg->DoModal();
	delete ProgressDlg;

	curl_easy_cleanup(easyhandle);

	return version;
}

UINT /*static*/ CModUpdater::UpdateThread(LPVOID pParam)
{
	CModUpdater* ModUpdater = (CModUpdater*)pParam;

	ModUpdater->UpdateMod();
	ModUpdater->ProgressDlg->finished = true;

	return 0;
}

bool CModUpdater::UpdateMod()
{
	version = -1; // assume failure

	CString versionspath;
	CString tmp;
	CString filename;
	CString updatePath;

	// Wait for the dialog to be created.
	while (ProgressDlg->m_hWnd == NULL)
		Sleep(10);
	ProgressDlg->SetWindowText("Updating mod '" + ModScript->Header.Name + "'...");
	ProgressDlg->InfoCtrl.SetWindowText("Checking version...");
	ProgressDlg->ProgressCtrl.SetStep(1);
	
	updatePath = ModScript->ScriptDir + "\\Update\\";
	versionspath = updatePath + "versions.txt";

	CString modupdateurl, versionsurl;
	CUIntArray triedurls;
	triedurls.SetSize(ModScript->Header.ModUpdateURL.GetSize());
	srand((UINT)time(0));
	for (int tries = 0;;)
	{
		int i;
		do
		{
			i = rand() % triedurls.GetCount();
		} while (triedurls[i]);
		triedurls[i] = 1;
		
		modupdateurl = ModScript->Header.ModUpdateURL[i];
		if (modupdateurl[modupdateurl.GetLength()-1] != '/')
			modupdateurl += '/';
		versionsurl = modupdateurl + "versions.txt";
		if (Download(versionsurl, versionspath))
			break;
		theDlg->Log("Error: Unable to download '" + versionsurl + "'.");
		if (++tries == triedurls.GetCount() || ProgressDlg->cancelled)
			return false;
	}

	CStringArray versions;
	CString error;
	if (!CModScript::ReadFile(versionspath, versions, &error))
		return theDlg->Log("Error: " + error);
	if (versions.IsEmpty())
		return theDlg->Log("Error: versions.txt is empty!");

	double prev_version, local_version = ModScript->Header.ModVersion;
	int idx = 0;
	for (int pos = 0;; idx++)
	{
		CString token = versions[0].Tokenize(" ", pos);
		if (token.IsEmpty())
			break;
		prev_version = ToDouble(token);
		if (prev_version == local_version)
			break;
	}
	if (idx == versions.GetUpperBound())
	{
		version = 0;
		theDlg->Log("Aborted: no mod update needed.");
		return true;
	}
	if (idx == versions.GetCount())
		return theDlg->Logf("Error: %s!", (local_version < prev_version) ? "mod too old to be updated" : "mod version not found in versions.txt");

	curl_easy_setopt(easyhandle, CURLOPT_NOPROGRESS, 0);
	curl_easy_setopt(easyhandle, CURLOPT_PROGRESSFUNCTION, Progress);
	curl_easy_setopt(easyhandle, CURLOPT_PROGRESSDATA, this);

	int start = idx, end = versions.GetCount() - idx - 1;
	while (++idx < versions.GetCount())
	{
		if (ProgressDlg->cancelled)
			return false;

		filename = versions[idx];
		tmp = updatePath + filename;
		if (!PathFileExists(tmp))
		{
			CString info = "Downloading '" + filename + '\'';
			if (end > 1)
				info += " (" + ItoCS(idx-start) + '/' + ItoCS(end) + ')';
			info += "...";
			ProgressDlg->InfoCtrl.SetWindowText(info);
			ProgressDlg->ProgressCtrl.SetPos(0);
			ProgressDlg->ProgressCtrl.SetRange(0,1000);
				
			CString filenamehttp = filename;
			filenamehttp.Replace('\\', '/');
			filenamehttp.Insert(0, modupdateurl);
			CString tmpdl = tmp + ".dl";
			if (!Download(filenamehttp, tmpdl, true))
			{
				if (ProgressDlg->cancelled)
					version = -2;
				return theDlg->Log((ProgressDlg->cancelled) ? "Aborted: download cancelled at user's request (can be resumed)." 
															: "Error: Unable to download '" + filenamehttp + "'.");
			}
			MoveFile(tmpdl, tmp);
		}

		ExtractWrapper *wrapper = NULL;
		if (LZMAExtractWrapper::SupportsFormat(tmp))
			wrapper = new LZMAExtractWrapper();
		else if (RarExtractWrapper::SupportsFormat(tmp))
			wrapper = new RarExtractWrapper();
		else if (ZipExtractWrapper::SupportsFormat(tmp))
			wrapper = new ZipExtractWrapper();
		if (wrapper == NULL || !wrapper->Open(tmp))
			return theDlg->Log("Error: unsupported archive '" + tmp + "'.");

		ProgressDlg->ProgressCtrl.SetPos(0);
		ProgressDlg->ProgressCtrl.SetRange(0,wrapper->GetFileCount());

		CString ExtractDir = updatePath + filename;
		ExtractDir.Truncate(ExtractDir.ReverseFind('.'));
		bool extract_test = false;
		if (!CreateDirectory(ExtractDir, NULL))
		{
			if (GetLastError() != ERROR_ALREADY_EXISTS)
			{
				delete wrapper;
				return theDlg->Log("Error: unable to create '" + filename + "'!");
			}
			extract_test = true;
		}

		int i;
		for (i=0;i<wrapper->GetFileCount();i++)
		{
			if (ProgressDlg->cancelled)
			{
				delete wrapper;
				version = -2;
				return theDlg->Log("Aborted: extraction cancelled at user's request (can be resumed).");
			}

			try
			{
				ProgressDlg->InfoCtrl.SetWindowText(wrapper->GetFileName(i));

				if (!extract_test || !PathFileExists(ExtractDir + '\\' + wrapper->GetFileName(i)))
					if (!wrapper->ExtractFile(i, ExtractDir))
						break;
	
				ProgressDlg->ProgressCtrl.StepIt();
				CString prog;
				prog.Format("%d%% (%d/%d)", (i+1) * 100 / wrapper->GetFileCount(), i+1, wrapper->GetFileCount());
				ProgressDlg->ProgressText.SetWindowText(prog); 
			}
			catch(CException *pEx)
			{
				pEx->ReportError();
				pEx->Delete();
				break;
			}
		}
		if (i != wrapper->GetFileCount())
		{
			delete wrapper;
			return theDlg->Log("Error: extracting '" + tmp + "' failed!");
		}

		ProgressDlg->InfoCtrl.SetWindowText("Applying '" + filename + "'...");
		ProgressDlg->ProgressCtrl.SetPos(0);
		ProgressDlg->ProgressCtrl.SetRange(0, wrapper->GetFileCount());

		CStringArray delList;
		CString delName = ExtractDir + "\\Update\\delete.lst";
		if (PathFileExists(delName) && CModScript::ReadFile(delName, delList))
		{
			for (int i = 0; i < delList.GetCount(); i++)
				DeleteFile(ModScript->ScriptDir + '\\' + delList[i]);
		}
		DeleteFile(delName);

		for (i = 0; i < wrapper->GetFileCount(); i++)
		{
			CString file = ModScript->ScriptDir + '\\' + wrapper->GetFileName(i);
			DeleteFile(file);
			MoveFile(ExtractDir + '\\' + wrapper->GetFileName(i), file);
			
			ProgressDlg->ProgressCtrl.StepIt();
			CString prog;
			prog.Format("%d%% (%d/%d)", (i+1) * 100 / wrapper->GetFileCount(), i+1, wrapper->GetFileCount());
			ProgressDlg->ProgressText.SetWindowText(prog); 
		}
		SHDeleteFile(ExtractDir, true);

		wrapper->Close();
		delete wrapper;
	}

	// Set the latest version (displayed before the mod is reloaded).
	version = ToDouble(versions[0].Mid(versions[0].ReverseFind(' ')+1));

	theDlg->Log("Mod successfully updated.");
	return true;
}

bool CModUpdater::Download(CString url, CString path, bool resume)
{
	FILE* file = fopen(path, (resume) ? "ab" : "wb");
	if (file == NULL)
		return false;

	StartPos = 0;
	if (resume)
	{
		fseek(file, 0, SEEK_END);
		StartPos = ftell(file);
	}

	curl_easy_setopt(easyhandle, CURLOPT_URL, url);
	curl_easy_setopt(easyhandle, CURLOPT_WRITEDATA, file);
	curl_easy_setopt(easyhandle, CURLOPT_RESUME_FROM, StartPos);
	
	int rc = curl_easy_perform(easyhandle);
	
	fclose(file);
	return (rc == 0);
}

int /*static*/ CModUpdater::Progress(void* clientp, double dltotal, double dlnow, double dlspeed, double current_speed)
{
	CModUpdater* ModUpdater = (CModUpdater*)clientp;
	if (ModUpdater->ProgressDlg->cancelled)
		return 1;

	dlnow += ModUpdater->StartPos;
	dltotal += ModUpdater->StartPos;
	ModUpdater->ProgressDlg->ProgressCtrl.SetPos((int)(dlnow/dltotal * 1000));

	CString speed[2];
	double val[2];
	val[0] = current_speed;
	val[1] = dlspeed;
	for (int i = 0; i < 2; i++)
	{
		if (val[i] < 1000)
			speed[i].Format("%d B/s", (int)val[i]);
		else if (val[i] < 100000)
			speed[i].Format("%.1f kB/s", val[i] / 1000);
		else if (val[i] < 1000000)
			speed[i].Format("%.0f kB/s", val[i] / 1000);
		else
			speed[i].Format("%.1f MB/s", val[i] / 1000000);
	}
	CString prog;
	prog.Format("%.0f%% (%ld/%ld), %s (%s overall)", dlnow/dltotal * 100, (long)dlnow, (long)dltotal, speed[0], speed[1]);

	ModUpdater->ProgressDlg->ProgressText.SetWindowText(prog); 
	return 0;
}

double CModUpdater::CreateStruct(int CurSel, int& deletedCnt, int& addedCnt, int& modifiedCnt)
{
	TCHAR cwd[MAX_PATH];
	GetCurrentDirectory(MAX_PATH, cwd);
	ModScript = theDlg->ModScript[CurSel];
	SetCurrentDirectory(ModScript->ScriptDir);

	if (!CreateDirectory("Update", NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
    {
		SetCurrentDirectory(cwd);
		return theDlg->Log("Error: Unable to create 'Update' directory!");
    }

	CString tmp = "Update\\versions.txt";

	CStringArray versions;
	CModScript::ReadFile(tmp, versions);
	if (versions.IsEmpty())
		versions.Add("");

	CString curVer = DtoCS(ModScript->Header.ModVersion);
	CString prevVer;
	bool firstRun = versions[0].IsEmpty();
	if (!firstRun)
	{
		prevVer = versions[0].Mid(versions[0].ReverseFind(' ')+1);
		if (prevVer == curVer)
		{
			SetCurrentDirectory(cwd);
			return theDlg->Log("Error: Version number (" + curVer + ") has not changed!");
		}
		if (ToDouble(prevVer) > ModScript->Header.ModVersion)
		{
			SetCurrentDirectory(cwd);
			return theDlg->Log("Error: Current version (" + curVer + ") is smaller than previous version (" + prevVer + ")!");
		}
		versions[0] += ' ';
	}
	versions[0] += curVer;

	CWaitCursor wc;

	FileList.RemoveAll();
	ScanFolder("");
	SortStringArray(FileList);
	CModScript::WriteFile("Update\\File-" + curVer + ".lst", FileList);

	deletedCnt = addedCnt = modifiedCnt = 0;
	double rc = ToDouble(prevVer);
	if (!firstRun)
	{
		CTime after;
		CFileStatus fs;
		CStringArray prevList, delList;
		if (!CModScript::ReadFile("Update\\File-" + prevVer + ".lst", prevList))
		{
			theDlg->Log("Warning: 'File-" + prevVer + ".lst' doesn't exist, only updating files modified after versions.txt.");
			CFile::GetStatus(tmp, fs);
		}
		else
		{
			CFile::GetStatus("Update\\File-" + prevVer + ".lst", fs);
		}
		after = fs.m_mtime;

		if (prevList.IsEmpty())
		{
			// Remove the files that haven't been modified, leaving the files that have changed.
			for (int i = FileList.GetCount(); --i >= 0;)
			{
				CFile::GetStatus(FileList[i], fs);
				if (fs.m_mtime < after)
					FileList.RemoveAt(i);
				else
					modifiedCnt++;
			}
		}
		else
		{
			// Run through both lists and see what needs to be done.
			int i = prevList.GetCount()-1, j = FileList.GetCount()-1;
			while (i >= 0 && j >= 0)
			{
				int cmp = prevList[i].CompareNoCase(FileList[j]);
				if (cmp == 0)
				{
					// File is in both lists, check the modified time.
					CFile::GetStatus(FileList[j], fs);
					if (fs.m_mtime < after)
						FileList.RemoveAt(j);
					else
						modifiedCnt++;
					prevList.RemoveAt(i);
					i--;
					j--;
				}
				else if (cmp > 0)
				{
					// File is in prevList, but not FileList, delete it.
					i--;
					deletedCnt++;
				}
				else // (cmp < 0)
				{
					// File is in FileList, but not prevList, add it.
					j--;
					addedCnt++;
				}
			}
		}		
		CZipArchive zip;
		CString zipname = ModScript->ScriptDirTitle + "-" + curVer + ".zip";
		versions.Add(zipname);
		try
		{
			zip.Open("Update\\" + zipname, CZipArchive::zipCreate);
			for (int i = 0; i < FileList.GetCount(); i++)
				zip.AddNewFile(FileList[i]);
			if (!prevList.IsEmpty())
			{
				CModScript::WriteFile("Update\\delete.lst", prevList);
				zip.AddNewFile("Update\\delete.lst");
				DeleteFile("Update\\delete.lst");
			}
			zip.Close();
		}
		catch (CException* pEx)
		{
			pEx->ReportError();
			pEx->Delete();
			zip.Close(CZipArchive::afWriteDir);
			rc = 0;
		}
	}
	CModScript::WriteFile(tmp, versions);

	SetCurrentDirectory(cwd);
	return rc;
}

void CModUpdater::ScanFolder(CString path)
{
	HANDLE fHandle;
	WIN32_FIND_DATA wfd;

	fHandle=FindFirstFile(path + "*",&wfd);
	do
	{
		if (!( (wfd.cFileName[0]=='.') && ( (wfd.cFileName[1]=='.' && wfd.cFileName[2]==0) || wfd.cFileName[1]==0 ) )
			&& !(wfd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) )
		{ 			
			if (wfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				if (!path.IsEmpty() || _stricmp(wfd.cFileName, "Update") != 0)
					ScanFolder(path + wfd.cFileName + "\\");
			} 
			else
			{
				FileList.Add(path + wfd.cFileName);
			}
		}
	} while (FindNextFile(fHandle,&wfd)); 
	FindClose(fHandle);
}
