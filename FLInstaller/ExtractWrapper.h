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

#include "..\ZipArchive\ZipArchive.h"

#include "7z_c\7z.h"
#include "7z_c\7zAlloc.h"
#include "7z_c\7zCrc.h"
#include "7z_c\7zFile.h"

#include "..\unrar\dll.hpp"

class ExtractWrapper
{
public:
	ExtractWrapper() {}
	virtual ~ExtractWrapper() {}

	virtual bool Open(CString archiveName) = 0;
	virtual void Close() = 0;

	virtual int GetFileCount() = 0;
	virtual CString GetFileName(int index) = 0;
	virtual bool ExtractFile(int index, char **memBuf) = 0;
	virtual bool ExtractFile(int index, CString path) = 0;

	static bool SupportsFormat(CString ext)
	{
		return false;
	}
};


// ZIP
class ZipExtractWrapper : public ExtractWrapper
{
public:
	bool Open(CString archiveName);
	void Close();

	int GetFileCount();
	CString GetFileName(int index);
	bool ExtractFile(int index, char **memBuf);
	bool ExtractFile(int index, CString path);

	static bool SupportsFormat(CString ext)
	{
		return ext.Right(4).CompareNoCase(".zip") == 0 || ext.Right(10).CompareNoCase(".zip.flmod") == 0;
	}

private:
	CZipArchive zipFile;
};


// LZMA (7-Zip)
class LZMAExtractWrapper : public ExtractWrapper
{
public:
	bool Open(CString archiveName);
	void Close();

	int GetFileCount();
	CString GetFileName(int index);
	bool ExtractFile(int index, char **memBuf);
	bool ExtractFile(int index, CString path);

	static bool SupportsFormat(CString ext)
	{
		return ext.Right(3).CompareNoCase(".7z") == 0 || ext.Right(9).CompareNoCase(".7z.flmod") == 0;
	}

private:
	CFileInStream archiveStream;
	CLookToRead lookStream;
	CSzArEx db;
	ISzAlloc allocImp;
	ISzAlloc allocTempImp;
	Byte *outBuffer;
	UInt32 blockIndex;
	size_t outBufferSize;
};


// RAR
class RarExtractWrapper : public ExtractWrapper
{
public:
	bool Open(CString archiveName);
	void Close();

	int GetFileCount();
	CString GetFileName(int index);
	bool ExtractFile(int index, char **memBuf);
	bool ExtractFile(int index, CString path);

	static bool SupportsFormat(CString ext)
	{
		return ext.Right(4).CompareNoCase(".rar") == 0 || ext.Right(10).CompareNoCase(".rar.flmod") == 0;
	}

private:
	CString archive;
	HANDLE hRar;
	int cur_pos;
	int state;
	CStringArray fileList;
	char* buf;
	int buf_len;

	static int CALLBACK Callback(UINT msg, LPARAM UserData, LPARAM P1, LPARAM P2);
};
