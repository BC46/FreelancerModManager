#include "StdAfx.h"
#include "extractwrapper.h"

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
			*memBuf = new char[mf.GetLength() + 1];
			mf.Read(*memBuf, mf.GetLength());
			(*memBuf)[mf.GetLength()] = 0;
			mf.Close();
			return true;
		}
		else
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
SZ_RESULT SzFileReadImp(void *object, void *buffer, size_t size, size_t *processedSize)
{
	CFileInStream *s = (CFileInStream *)object;
	size_t processedSizeLoc = fread(buffer, 1, size, s->File);
	if (processedSize != 0)
		*processedSize = processedSizeLoc;
	return SZ_OK;
}

SZ_RESULT SzFileSeekImp(void *object, CFileSize pos)
{
	CFileInStream *s = (CFileInStream *)object;
	int res = fseek(s->File, (long)pos, SEEK_SET);
	if (res == 0)
		return SZ_OK;
	return SZE_FAIL;
}

bool LZMAExtractWrapper::Open(CString archiveName)
{
	outBuffer = 0;

	archiveStream.File = fopen(archiveName.GetBuffer(), "rb");
	if (archiveStream.File == 0)
		return false;

	archiveStream.InStream.Read = SzFileReadImp;
	archiveStream.InStream.Seek = SzFileSeekImp;

	allocImp.Alloc = SzAlloc;
	allocImp.Free = SzFree;

	allocTempImp.Alloc = SzAllocTemp;
	allocTempImp.Free = SzFreeTemp;

	InitCrcTable();
	SzArDbExInit(&db);
	int res = SzArchiveOpen(&archiveStream.InStream, &db, &allocImp, &allocTempImp);
	if(res == SZ_OK)
		return true;
	else
	{
		if(res == SZE_NOTIMPL)
			MessageBox(NULL, "The decompressor is missing code required to handle this archive.\nIf you used the Ultra compression level, please use Maximum instead.", "Freelancer Mod Manager", MB_ICONERROR);
		Close();
		return false;
	}
}

void LZMAExtractWrapper::Close()
{
	SzArDbExFree(&db, allocImp.Free);
	fclose(archiveStream.File);
	allocImp.Free(outBuffer);
}

int LZMAExtractWrapper::GetFileCount()
{
	return db.Database.NumFiles;
}

CString LZMAExtractWrapper::GetFileName(int index)
{
	CFileItem *f = db.Database.Files + index;
	return f->Name;
}

bool LZMAExtractWrapper::ExtractFile(int index, char **memBuf)
{
	UInt32 blockIndex = 0xFFFFFFFF; // it can have any value before first call (if outBuffer = 0) 
	outBuffer = 0;
	size_t outBufferSize = 0;  // it can have any value before first call (if outBuffer = 0) 
    size_t offset;
    size_t outSizeProcessed;

	if(SzExtract(&archiveStream.InStream, &db, index, 
            &blockIndex, &outBuffer, &outBufferSize, 
            &offset, &outSizeProcessed, 
            &allocImp, &allocTempImp) == SZ_OK)
	{
		*memBuf = new char[outSizeProcessed + 1];
		memcpy(*memBuf, outBuffer + offset, outSizeProcessed);
		(*memBuf)[outSizeProcessed] = 0;
		return true;
	}
	else
		return false;
}

bool LZMAExtractWrapper::ExtractFile(int index, CString path)
{
	static UInt32 blockIndex = 0xFFFFFFFF; // it can have any value before first call (if outBuffer = 0) 
	static size_t outBufferSize = 0;  // it can have any value before first call (if outBuffer = 0) 
    size_t offset;
    size_t outSizeProcessed;
	FILE *outputHandle;
	size_t processedSize;

	if(db.Database.Files[index].IsDirectory)
	{
		CreateDirectory(CString(path + "\\" + GetFileName(index)).GetBuffer(), NULL);
		return true;
	}

	if(SzExtract(&archiveStream.InStream, &db, index, 
            &blockIndex, &outBuffer, &outBufferSize, 
            &offset, &outSizeProcessed, 
            &allocImp, &allocTempImp) != SZ_OK)
	{
		return false;
	}

	if(outSizeProcessed == 0 && db.Database.Files[index].HasStream)
		return false;

	path += "\\" + GetFileName(index);
	outputHandle = fopen(path.GetBuffer(), "wb+");
	if (outputHandle == 0)
		return false;

	processedSize = fwrite(outBuffer + offset, 1, outSizeProcessed, outputHandle);

	return fclose(outputHandle) == 0 && processedSize == outSizeProcessed;
}