
#pragma once

#include "..\ZipArchive\ZipArchive.h"

#define _LZMA_SYSTEM_SIZE_T
#include "7z_c\7zCrc.h"
#include "7z_c\7zIn.h"
#include "7z_c\7zExtract.h"

class ExtractWrapper
{
public:
	ExtractWrapper(void) {};
	~ExtractWrapper(void) {};

	virtual bool Open(CString archiveName) = 0;
	virtual void Close() = 0;

	virtual int GetFileCount() = 0;
	virtual CString GetFileName(int index) = 0;
	virtual bool ExtractFile(int index, char **memBuf) = 0;
	virtual bool ExtractFile(int index, CString path) = 0;

	static bool SupportsFormat(CString ext) {return false;}
};

// ZIP
class ZipExtractWrapper : public ExtractWrapper
{
public:
	ZipExtractWrapper(void) {};
	~ZipExtractWrapper(void) {};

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
typedef struct _CFileInStream
{
  ISzInStream InStream;
  FILE *File;
} CFileInStream;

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
	CArchiveDatabaseEx db;
	ISzAlloc allocImp;
	ISzAlloc allocTempImp;
	Byte *outBuffer;
};