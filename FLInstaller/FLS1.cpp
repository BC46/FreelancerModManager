// FLS1.cpp: source code for FLS1, a saved game decrypter by Matthew 'IGx89' Lieder
// that uses Sherlog's decryption formula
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
#include "FLS1.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// Returns 3 if the file doesn't start with FLS1
int FLS1(CString FileName, CString OutputFileName)
{
	FILE * f = NULL;
	int file_size;

	f = fopen (FileName.GetBuffer(), "rb");
	FileName.ReleaseBuffer();
	if (!f)
		return 1;

	// get file size
	fseek(f, 0, SEEK_END);
	file_size = ftell(f);
	char *buffer = new char[file_size-3];
	fseek(f, 0, SEEK_SET);

	char header[5];
	if(fread(header, 4, 1, f) <= 0)
	{
		fclose(f);
		delete[] buffer;
		return 3;
	}

	header[4] = 0;
	if(strcmp(header,"FLS1") != 0)
	{
		fclose(f);
		delete[] buffer;
		return 3;
	}

	if(fread(buffer, file_size-4, 1, f) <= 0)
	{
		fclose(f);
		delete[] buffer;
		return 5;
	}
	fclose(f);

	unsigned char Key = 0;
	for(int i=0;i<file_size-4;i++)
	{
		switch(i%4)
		{
		case 0:
			Key = 'G';
			break;
		case 1:
			Key = 'e';
			break;
		case 2:
			Key = 'n';
			break;
		case 3:
			Key = 'e';
			break;
		}
		Key = (Key+i) % 256;
		buffer[i] = buffer[i] ^ (0x80 | Key);
	}

	FILE * out = fopen (OutputFileName.GetBuffer(), "wb");
	OutputFileName.ReleaseBuffer();
	if (!out)
	{
		delete[] buffer;
		return 6;
	}

	if(fwrite(buffer, file_size-4, 1, out) <= 0)
	{
		fclose(out);
		delete[] buffer;
		return 7;
	}

	fclose(out);
	delete[] buffer;

	return 0; //success
}