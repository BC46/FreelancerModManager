
#include "stdafx.h"
#include "bini.h"

union			// data being read from file, interpreted as...
{
  char c[8];	// ... a char (or chars) ...
  int i;		// ... an integer ...
  float f;	// ... a single percision floating point number ...
  double d;	// ... a double percision floating point number ...
} data;

int file_size;
char * table;

int Bini(CString FileName, CString OutputFileName)
{
	FILE * f = fopen (FileName.GetBuffer(), "rb");
	FileName.ReleaseBuffer();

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
		//MessageBox(NULL,"Error: this doesn't appear to be a FreeLancer compressed INI\n","Error",MB_OK);
		fclose(f);
		return 3;
	}

	// unknown, believed to be version info
	fread (&data, 4, 1, f);
	if ( data.i != 1 )
	{
		MessageBox(NULL,"Error: this doesn't appear to be a FreeLancer compressed INI (2)\n","BINI error",MB_OK);
		fclose(f);
		return 4;
	}

	char tmp[300];
	strcpy(tmp,OutputFileName.GetBuffer());
	OutputFileName.ReleaseBuffer();
	FILE * out = fopen (tmp, "wt");
	//OutputFileName.ReleaseBuffer();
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

			// old code:
			//fprintf (out, "%s = ", table + entry_string_offset);
			// new code: revision 1
			if (entry_length == 0)	
				fprintf (out, "%s\n", table + entry_string_offset);
			else
				fprintf (out, "%s = ", table + entry_string_offset);

			// process all values on this entry
			for (int value = 0; value < entry_length; value ++)
			{
				unsigned char value_type;

				fread (&value_type, 1, 1, f);
				fread (&data, 4, 1, f);

				switch (value_type)
				{
				case 1:  // int
					fprintf (out, "%d", data.i);
					break;

				case 2:  // float
					fprintf (out, "%f", data.f);
					break;

				case 3:  // string
					fprintf (out, "%s", table + data.i);
					break;

				default:
					char tmp[300];
					sprintf (tmp,"Unrecognized type %d at %d\n", value_type, ftell(f) - 5);
					MessageBox(NULL,tmp,"BINI error",MB_OK);
					getchar();
					fclose(f);
					fclose(out);
					free (table);
					return -1;
				}

				if (value == entry_length - 1)
					fprintf (out, "\n");
				else
					fprintf (out, ", ");
			}
		}
		fprintf (out, "\n");
	}

	fclose (f);
	if(out)
		fclose(out);
	free (table);
	return 0;
}