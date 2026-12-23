// FLS1.cpp: source code for FLS1, a saved game decrypter by Matthew 'IGx89' Lieder
// that uses Sherlog's decryption formula
//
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

#include "stdafx.h"
#include "FLS1.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// Returns 3 if the file doesn't start with FLS1
int FLS1(CString FileName, CString OutputFileName)
{
	FILE * f;
	int file_size;

	f = fopen (FileName, "rb");
	if (!f)
		return 1;

	char header[4];
	if (fread(header, 4, 1, f) <= 0)
	{
		fclose(f);
		return 3;
	}

	if (memcmp(header, "FLS1", 4) != 0)
	{
		fclose(f);
		return 3;
	}

	// get file size
	fseek(f, 0, SEEK_END);
	file_size = ftell(f) - 4;
	char *buffer = new char[file_size];
	fseek(f, 4, SEEK_SET);

	if (fread(buffer, file_size, 1, f) <= 0)
	{
		fclose(f);
		delete[] buffer;
		return 5;
	}
	fclose(f);

	for (int i=0;i<file_size;i++)
	{
		buffer[i] ^= 0x80 | ("Gene"[i&3] + i);
	}

	FILE * out = fopen (OutputFileName, "wb");
	if (!out)
	{
		delete[] buffer;
		return 6;
	}

	if (fwrite(buffer, file_size, 1, out) <= 0)
	{
		fclose(out);
		delete[] buffer;
		return 7;
	}

	fclose(out);
	delete[] buffer;

	return 0; //success
}
