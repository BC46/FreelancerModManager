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

#include "StdAfx.h"
#include "extractwrapper.h"
#include "FLModManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

bool ZipExtractWrapper::Open(CString archiveName)
{
	try
	{
		zipFile.Open(archiveName, CZipArchive::zipOpenReadOnly);
		return true;
	}
	catch (CZipException *ex)
	{
		ex->Delete();
		return false;
	}
}

void ZipExtractWrapper::Close()
{
	try
	{
		zipFile.Close();
	}
	catch (CZipException *ex)
	{
		ex->Delete();
	}
}

int ZipExtractWrapper::GetFileCount()
{
	return zipFile.GetCount();
}

CString ZipExtractWrapper::GetFileName(int index)
{
	try
	{
		CZipFileHeader header;
		return zipFile.GetFileInfo(header, index) ? header.GetFileName() : "";
	}
	catch (CZipException *ex)
	{
		ex->Delete();
		return "";
	}
}

bool ZipExtractWrapper::ExtractFile(int index, char **memBuf)
{
	try
	{
		CZipMemFile mf;
		if(zipFile.ExtractFile(index, mf))
		{
			int len = (int)mf.GetLength();
			*memBuf = new char[len + 1];
			mf.Read(*memBuf, len);
			(*memBuf)[len] = '\0';
			mf.Close();
			return true;
		}
		return false;
	}
	catch (CZipException *ex)
	{
		ex->Delete();
		return false;
	}
}

bool ZipExtractWrapper::ExtractFile(int index, CString path)
{
	try
	{
		return zipFile.ExtractFile(index, path);
	}
	catch (CZipException *ex)
	{
		ex->Delete();
		return false;
	}
}


// LZMA (7-Zip)
bool LZMAExtractWrapper::Open(CString archiveName)
{
	outBuffer = 0;

	allocImp.Alloc = SzAlloc;
	allocImp.Free = SzFree;

	allocTempImp.Alloc = SzAllocTemp;
	allocTempImp.Free = SzFreeTemp;

	if (InFile_Open(&archiveStream.file, archiveName))
		return false;

	FileInStream_CreateVTable(&archiveStream);
	LookToRead_CreateVTable(&lookStream, False);

	lookStream.realStream = &archiveStream.s;
	LookToRead_Init(&lookStream);

	CrcGenerateTable();

	SzArEx_Init(&db);
	SRes res = SzArEx_Open(&db, &lookStream.s, &allocImp, &allocTempImp);
	if(res == SZ_OK)
		return true;

	if(res == SZ_ERROR_UNSUPPORTED)
		MessageBox(NULL, "The decompressor is missing code required to handle this archive.", "Freelancer Mod Manager", MB_ICONERROR);
	Close();
	return false;
}

void LZMAExtractWrapper::Close()
{
	SzArEx_Free(&db, &allocImp);
	File_Close(&archiveStream.file);
	IAlloc_Free(&allocImp, outBuffer);
}

int LZMAExtractWrapper::GetFileCount()
{
	return db.db.NumFiles;
}

CString LZMAExtractWrapper::GetFileName(int index)
{
	CSzFileItem *f = db.db.Files + index;
	UInt16 temp[MAX_PATH];
	if (SzArEx_GetFileNameUtf16(&db, index, NULL) > MAX_PATH)
		return "";
	SzArEx_GetFileNameUtf16(&db, index, temp);
	CString name((WCHAR*)temp);
	name.Replace('/', '\\');
	if (f->IsDir)
		name += '\\';
	return name;
}

bool LZMAExtractWrapper::ExtractFile(int index, char **memBuf)
{
	UInt32 blockIndex = 0xFFFFFFFF; // it can have any value before first call (if outBuffer = 0) 
	Byte* outBuffer = 0;
	size_t outBufferSize = 0;  // it can have any value before first call (if outBuffer = 0) 
    size_t offset;
    size_t outSizeProcessed;

	bool rc = (SzArEx_Extract(&db, &lookStream.s, index, 
				&blockIndex, &outBuffer, &outBufferSize, 
				&offset, &outSizeProcessed, 
				&allocImp, &allocTempImp) == SZ_OK);
	if (rc)
	{
		*memBuf = new char[outSizeProcessed + 1];
		memcpy(*memBuf, outBuffer + offset, outSizeProcessed);
		(*memBuf)[outSizeProcessed] = '\0';
	}
	IAlloc_Free(&allocImp, outBuffer);
	return rc;
}

bool LZMAExtractWrapper::ExtractFile(int index, CString path)
{
    size_t offset;
    size_t outSizeProcessed;
	FILE *outputHandle;
	size_t processedSize;

	if(db.db.Files[index].IsDir)
	{
		return true;
	}

	if(SzArEx_Extract(&db, &lookStream.s, index, 
            &blockIndex, &outBuffer, &outBufferSize, 
            &offset, &outSizeProcessed, 
            &allocImp, &allocTempImp) != SZ_OK)
	{
		return false;
	}

	if(outSizeProcessed == 0 && db.db.Files[index].HasStream)
		return false;

	path += "\\" + GetFileName(index);
	CreateNewDirectories(path, false);
	outputHandle = fopen(path, "wb");
	if (outputHandle == 0)
		return false;

	processedSize = fwrite(outBuffer + offset, 1, outSizeProcessed, outputHandle);

	return fclose(outputHandle) == 0 && processedSize == outSizeProcessed;
}


// RAR
bool RarExtractWrapper::Open(CString archiveName)
{
	RAROpenArchiveDataEx rar;
	RARHeaderDataEx hdr;

	ZeroMemory(&rar, sizeof(rar));
	ZeroMemory(&hdr, sizeof(hdr));

	archive = archiveName;
	rar.ArcName = archive.GetBuffer();
	rar.OpenMode = RAR_OM_LIST;

	hRar = RAROpenArchiveEx(&rar);
	if (hRar == NULL)
		return false;

	int rc;
	while ((rc = RARReadHeaderEx(hRar, &hdr)) == 0)
	{
		CString tmp(hdr.FileNameW);
		if (hdr.FileAttr & FILE_ATTRIBUTE_DIRECTORY)
			tmp += '\\';
		fileList.Add(tmp);
		if ((rc = RARProcessFileW(hRar, RAR_SKIP, NULL, NULL )) != 0)
			break;
	}
	RARCloseArchive(hRar);
	hRar = NULL;
	state = 0;
	return rc == ERAR_END_ARCHIVE;
}

void RarExtractWrapper::Close()
{
	if (hRar)
		RARCloseArchive(hRar);
	fileList.RemoveAll();
}

int RarExtractWrapper::GetFileCount()
{
	return fileList.GetCount();
}

CString RarExtractWrapper::GetFileName(int index)
{
	return fileList[index];
}

bool RarExtractWrapper::ExtractFile(int index, char **memBuf)
{
	RARHeaderDataEx hdr;
	ZeroMemory(&hdr, sizeof(hdr));

	if (state == 0)
	{
		RAROpenArchiveDataEx rar;
		ZeroMemory(&rar, sizeof(rar));

		rar.ArcName = archive.GetBuffer();
		rar.OpenMode = RAR_OM_EXTRACT;
		rar.Callback = Callback;
		rar.UserData = (LPARAM)this;

		hRar = RAROpenArchiveEx(&rar);
		if (hRar == NULL)
			return false;
		
		cur_pos = 0;
		state = 1;
	}

	while (RARReadHeaderEx(hRar, &hdr) == 0 && cur_pos++ < index)
	{
		if (RARProcessFileW(hRar, RAR_SKIP, NULL, NULL ) != 0)
			return false;
	}
	buf = new char[hdr.UnpSize + 1];
	buf_len = 0;
	if (RARProcessFileW(hRar, RAR_TEST, NULL, NULL ) == 0)
	{
		buf[hdr.UnpSize] = '\0';
		*memBuf = buf;
		return true;
	}
	delete [] buf;
	return false;
}

int RarExtractWrapper::Callback(UINT msg, LPARAM UserData, LPARAM P1, LPARAM P2)
{
	if (msg == UCM_PROCESSDATA)
	{
		RarExtractWrapper* rar = (RarExtractWrapper*)UserData;
		memcpy(rar->buf + rar->buf_len, (void*)P1, (size_t)P2);
		rar->buf_len += (int)P2;
		return 0;
	}

	if (msg == UCM_CHANGEVOLUME && P2 == RAR_VOL_NOTIFY)
		return 0;
	
	return -1;
}

// This currently assumes sequential (but not necessarily consecutive) access.
bool RarExtractWrapper::ExtractFile(int index, CString path)
{
	RARHeaderDataEx hdr;
	ZeroMemory(&hdr, sizeof(hdr));

	if (state != 2)
	{
		if (hRar)
			RARCloseArchive(hRar);

		RAROpenArchiveDataEx rar;
		ZeroMemory(&rar, sizeof(rar));

		rar.ArcName = archive.GetBuffer();
		rar.OpenMode = RAR_OM_EXTRACT;
		//rar.Callback = Callback;
		//rar.UserData = (LPARAM)this;

		hRar = RAROpenArchiveEx(&rar);
		if (hRar == NULL)
			return false;
		
		cur_pos = 0;
		state = 2;
	}

	while (RARReadHeaderEx(hRar, &hdr) == 0 && cur_pos++ < index)
	{
		if (RARProcessFileW(hRar, RAR_SKIP, NULL, NULL ) != 0)
			return false;
	}

	CStringW pathW(path);
	return (RARProcessFileW(hRar, RAR_EXTRACT, pathW.GetBuffer(), NULL ) == 0);
}
