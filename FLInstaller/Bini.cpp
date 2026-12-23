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
#include "bini.h"

union			// data being read from file, interpreted as...
{
  char c[4];	// ... a char (or chars) ...
  int i;		// ... an integer ...
  float f;		// ... a single precision floating point number ...
} data;

int file_size;
char * table;

int Bini(CString FileName, CString OutputFileName)
{
	FILE * f = fopen (FileName, "rb");

	if (!f)
	{
		MessageBox(NULL,"Error opening file: " + FileName,"Error",MB_OK);
		return 2;
	}

	// get file size
	fseek(f, 0, SEEK_END);
	file_size = ftell(f);
	fseek(f, 0, SEEK_SET);

	// BINI
	fread (&data, 4, 1, f);

	if ( memcmp(data.c, "BINI", 4) )
	{
		//MessageBox(NULL,"Error: this doesn't appear to be a Freelancer compressed INI\n","Error",MB_OK);
		fclose(f);
		return 3;
	}

	// unknown, believed to be version info
	fread (&data, 4, 1, f);
	if ( data.i != 1 )
	{
		MessageBox(NULL,"Error: unsupported version of Freelancer compressed INI.\n","BINI error",MB_OK);
		fclose(f);
		return 4;
	}

	FILE * out = fopen (OutputFileName, "wt");
	if (!out)
	{
		fclose(f);
		return 5;
	}

	// read string table
	fread (&data, 4, 1, f);
	int table_begin = data.i;
	fseek (f, table_begin, SEEK_SET);
	table = (char *) malloc (file_size - table_begin);
	fread (table, file_size - table_begin, 1, f);

	// process compressed data
	fseek (f, 12, SEEK_SET);

	// entire compressed data
	while ( ftell (f) < table_begin )
	{
		unsigned short section_string_offset;
		unsigned short section_length;

		// read section
		fread (& section_string_offset, 2, 1, f);
		fread (& section_length, 2, 1, f);

		fprintf (out, "[%s]\n", table + section_string_offset);

		// process all entries in this section
		for (int entry = 0; entry < section_length; entry ++)
		{
			unsigned short entry_string_offset;
			unsigned char entry_length;

			fread (&entry_string_offset, 2, 1, f);
			fread (&entry_length, 1, 1, f);

			fprintf (out, "%s", table + entry_string_offset);

			// process all values on this entry
			for (int value = 0; value < entry_length; value ++)
			{
				unsigned char value_type;

				fread (&value_type, 1, 1, f);
				fread (&data, 4, 1, f);

				if (value == 0)
					fprintf (out, " = ");
				else
					fprintf (out, ", ");

				switch (value_type)
				{
				case 0:  // bool
					fprintf (out, data.i ? "true" : "false");
					break;

				case 1:  // int
					fprintf (out, "%d", data.i);
					break;

				case 2:  // float
					fprintf (out, "%.7g", data.f);
					break;

				case 3:  // string
					fprintf (out, "%s", table + data.i);
					break;

				default:
					char tmp[48];
					sprintf (tmp,"Unrecognized type %d at %d.", value_type, ftell(f) - 5);
					MessageBox(NULL,tmp,"BINI error",MB_OK);
					fclose(f);
					fclose(out);
					free (table);
					return -1;
				}
			}
			fprintf (out, "\n");
		}
		fprintf (out, "\n");
	}

	fclose (f);
	fclose(out);
	free (table);
	return 0;
}
