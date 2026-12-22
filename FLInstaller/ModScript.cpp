// ModScript.cpp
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

#include "StdAfx.h"
#include "resource.h"
#include "FLModManager.h"
#include "FLModManagerDlg.h"
#include "modscript.h"
#include "XMLParser.h"
#include "Bini.h"
#include "FLS1.h"
#include "Shlwapi.h"
#include "IGRegistry.h"
#include "resdll.h"
#define ANOTHER_TIMER_FILE
#include "MultiTimer.h"
#include ".\modscript.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CString Error = "Error: ";
CString Warning = "Warning: ";

#define LOGERROR(x) return theDlg->Log(Error + x)
#define LOGERROR2(x) { \
	if(UsingAlternateLoc) \
	{ \
		if(FileToModify.GetLength() >= (int)_tcslen(tszTempFolder) && strncmp(tszTempFolder, FileToModify.GetBuffer(), _tcslen(tszTempFolder)) == 0) \
		{ \
			SHDeleteFile(FileToModify); \
		} \
	} \
	return theDlg->Log(Error + x);}
#define MINOR(x) { \
	if(Data[i].IgnoreErrors) \
		continue; \
	else \
		x; \
	}

#define LOGWARNING(x) {theDlg->Log(Warning + x + (Test ? " (test run)" : "")); RetVal = false; continue;}

CStringList CModScript::IgnoreFiles;

CModScript::CModScript(void)
{
	MSData T1;
	MSData T2;
	//T1 = T2;
}

CModScript::~CModScript(void)
{
}

bool CModScript::Load(CString SD, CString SDTitle)
{
	CArray<MSDataOption> DefaultDA;
	CString ScriptLoc;
	Data.RemoveAll();
	Data.SetSize(0,50);
	Activated = false;
	bModifiesRestart = false;
	Header.Author = "";
	Header.Description = "";
	Header.Name = "";
	Header.URL = "";
	Header.Version = 0;
	Header.SaveSafe = false;
	Header.Exclusive = false;
	Header.ModVersion = 0;
	Header.ModUpdateURL = "";

	ScriptDir = SD;
	ScriptDirTitle = SDTitle;

	if(ScriptDir.GetLength() <= 0)
	{
		LOGERROR("Invalid script path");
		return false;
	}
	ScriptLoc = ScriptDir + "\\script.xml";

	if(PathFileExists(ScriptLoc.GetBuffer()))
	{
		theDlg->Log("Parsing mod script...");

		CXMLParser XP;
		if(!XP.Load(ScriptLoc))
			return false;

		theDlg->Log("Reading mod script...");

		if(!XP.FindTag("script"))
			LOGERROR("unable to find 'script' tag in script");

		if(XP.FindTag("header"))
		{
			if(XP.FindTag("scriptversion",false))
			{
				Header.Version = ToDouble(XP.GetTagDataString());
				if(Header.Version > (double)FLMM_VERSION)
				{
					char tmp[100];
					sprintf(tmp,"script only works with FLMM v%f or newer (this is v%f)",Header.Version,FLMM_VERSION);
					LOGERROR(tmp);
				}
			}
			else
				LOGERROR("tag 'scriptversion' not found in header");
			if(XP.FindTag("name",false))
				Header.Name = XP.GetTagDataString();
			else
				LOGERROR("tag 'name' not found in header");

			if(XP.FindTag("savesafe",false))
			{
				CString tmp = XP.GetTagDataString();
				if(tmp == "true")
					Header.SaveSafe = true;
				else
					Header.SaveSafe = false;
			}
			else
				Header.SaveSafe = false;

			if(XP.FindTag("exclusive",false))
			{
				CString tmp = XP.GetTagDataString();
				if(tmp == "true")
					Header.Exclusive = true;
				else
					Header.Exclusive = false;
			}
			else
				Header.Exclusive = false;

			if(XP.FindTag("author",false))
				Header.Author = XP.GetTagDataString();
			else
				LOGERROR("tag 'author' not found in header");

			if(XP.FindTag("modurl",false))
				Header.URL = XP.GetTagDataString();

			if(XP.FindTag("modversion",false))
				Header.ModVersion = ToDouble(XP.GetTagDataString());

			if(XP.FindTag("modupdateurl",false))
				Header.ModUpdateURL = XP.GetTagDataString();

			if(XP.FindTag("description",false))
			{
				CStringArray *SA = NULL;
				Header.Description = "";
				SA = XP.GetTagDataArray();
				for(int i=0;i<SA->GetCount();i++)
					Header.Description += SA->GetAt(i) + "\r\n";
				if(Header.Description.GetLength() > 1)
					Header.Description = Header.Description.Left(Header.Description.GetLength()-2);
				delete SA;
			}
			else
				LOGERROR("tag 'description' not found in header");

			if(XP.FindTag("options"))
			{
				CString Options;
				if(XP.FindTag("default",false))
					Options = XP.GetTagDataString();

				MSOption Option;
				MSOptionItem Item;
				while(XP.FindTag("option"))
				{
					if(XP.FindTag("id",false))
						Option.Id = ToInt(XP.GetTagDataString());
					else
					{
						if(ModOption.GetCount() <= 0)
							Option.Id = 1;
						else
							Option.Id = ModOption[ModOption.GetCount()-1].Id+1;
					}
					if(XP.FindTag("name",false))
						Option.Name = XP.GetTagDataString();
					else
						LOGERROR("an <option> tag is missing the name field; skipping");
					if(XP.FindTag("savesafe",false) && XP.GetTagDataString().CompareNoCase("true") == 0)
						Option.SaveSafe = true;
					else
						Option.SaveSafe = false;

					while(XP.FindTag("item"))
					{
						if(XP.FindTag("id",false))
							Item.Id = ToInt(XP.GetTagDataString());
						else
						{
							if(Option.Item.GetCount() <= 0)
								Item.Id = 1;
							else
								Item.Id = Option.Item[Option.Item.GetCount()-1].Id+1;
						}
						if(XP.FindTag("name",false))
							Item.Name = XP.GetTagDataString();
						else
							LOGERROR("an <item> tag is missing the name field; skipping");

						if(XP.FindTag("files",false))
						{
							CStringArray *SA = XP.GetTagDataArray();
							if(SA)
							{
								MSData TmpData;
								for(int j=0;j<SA->GetCount();j++)
								{
									if(SA->GetAt(j).GetLength() <= 0)
										continue;

									TmpData.MethodType = 2;
									TmpData.FileToCopy = ScriptDir + "\\" + SA->GetAt(j);
									if(!AddFileToModify(TmpData, SA->GetAt(j)))
										return false;
									TmpData.ScanFile = false;
									Data.InsertAt(0,TmpData);
								}
							}
						}

						Option.Item.Add(Item);
						XP.GoUp();
					}
					if(Option.Item.GetCount() <= 0)
						LOGERROR("all <option> tags have to have at least one <item tag in them");

					ModOption.Add(Option);
					Option.Item.RemoveAll();
					XP.GoUp();
				}

				if(Options.GetLength() > 0)
				{
					MSDataOption DataOption;

					int curPos = 0;
					CString token = Options.Tokenize(":,",curPos);
					while(token != "")
					{
						DataOption.OptionId = ToInt(token);

						token = Options.Tokenize(":,",curPos);
						if(token != "")
						{
							DataOption.ItemId = ToInt(token);
							DefaultDA.Add(DataOption);
						}
						else
						{
							int index = -1;
							for(int j=0;j<ModOption.GetCount();j++)
							{
								if(ModOption[j].Id == DataOption.OptionId)
								{
									index = j;
									break;
								}
							}
							if(index < 0)
								LOGERROR("error in default attribute within an <options> tag");

							for(j=0;j<ModOption[index].Item.GetCount();j++)
							{
								DataOption.ItemId = ModOption[index].Item[j].Id;
								DefaultDA.Add(DataOption);
							}
							break;
						}
						
						token = Options.Tokenize(":,",curPos);
					}
				}

				XP.GoUp();
			}

			XP.GoUp();
		}
		while(XP.FindTag("stringdata",false))
		{
			MSResourceData tmpData;
			tmpData.isString = true;

			tmpData.resourceData = XP.GetTagDataString();
			XP.GoDown();

			if(XP.FindTag("name",false))
				tmpData.name = XP.GetTagDataString();
			else
				LOGERROR("name attribute missing from stringdata tag");

			if(XP.FindTag("data",false))
				tmpData.resourceData = XP.GetTagDataString();
			
			if(tmpData.resourceData.GetLength() <= 0)
				LOGERROR("no data in stringdata tag '" + tmpData.name + "'");

			ResourceData.Add(tmpData);
			XP.GoUp();
		}
		while(XP.FindTag("xmldata",false))
		{
			MSResourceData tmpData;
			tmpData.isString = false;

			tmpData.resourceData = XP.GetTagDataString();
			XP.GoDown();

			if(XP.FindTag("name",false))
				tmpData.name = XP.GetTagDataString();
			else
				LOGERROR("name attribute missing from xmldata tag");

			if(XP.FindTag("data",false))
				tmpData.resourceData = XP.GetTagDataString();
			
			if(tmpData.resourceData.GetLength() <= 0)
				LOGERROR("no data in xmldata tag '" + tmpData.name + "'");

			ResourceData.Add(tmpData);
			XP.GoUp();
		}
		while(XP.FindTag("data"))
		{
			MSData TmpData;

			if(XP.FindTag("file",false))
			{
				if(!AddFileToModify(TmpData, ConvertSlashes(XP.GetTagDataString())))
					return false;
			}
			else
				LOGERROR("file attribute missing from a data tag");
			if(XP.FindTag("method",false))
			{
				CString tmp = XP.GetTagDataString();
				if(tmp == "append" || tmp == "fileappend" || tmp == "sectionappend")
					TmpData.MethodType = 0;
				else if(tmp == "sectionreplace")
					TmpData.MethodType = 1;
				else if(tmp == "copyfile")
					TmpData.MethodType = 2;
				//else if(tmp == "sectionappend")
				//	TmpData.MethodType = 3;
				else if(tmp == "renamefile")
					TmpData.MethodType = 4;
				else if(tmp == "deletesection" || tmp == "sectiondelete")
					TmpData.MethodType = 5;
				else if(tmp == "replace" || tmp == "filereplace")
					TmpData.MethodType = 6;
				else if(tmp == "sectionmodify")
					TmpData.MethodType = 7;
				else if(tmp == "hexedit")
					TmpData.MethodType = 8;
				else
					LOGERROR("unknown attribute '" + tmp + "'");
			}
			else
				LOGERROR("method attribute missing from a data tag");

			if(TmpData.MethodType != 2 && TmpData.subType == MSData::SubType::Cache)
				LOGERROR("only the copyfile method is allowed on files that reside in the cache directory");

			if(XP.FindTag("options",false))
			{
				MSDataOption DataOption;
				CString Options = XP.GetTagDataString();
	
				int curPos = 0;
				CString token = Options.Tokenize(":,",curPos);
				while(token != "")
				{
					DataOption.OptionId = ToInt(token);

					token = Options.Tokenize(":,",curPos);
					if(token != "")
					{
						DataOption.ItemId = ToInt(token);
						TmpData.OptionArray.Add(DataOption);
					}
					else
					{
						int index = -1;
						for(int j=0;j<ModOption.GetCount();j++)
						{
							if(ModOption[j].Id == DataOption.OptionId)
							{
								index = j;
								break;
							}
						}
						if(index < 0)
							LOGERROR("error in option attribute within a <data> tag");

						for(int j=0;j<ModOption[index].Item.GetCount();j++)
						{
							DataOption.ItemId = ModOption[index].Item[j].Id;
							TmpData.OptionArray.Add(DataOption);
						}
						break;
					}

					token = Options.Tokenize(":,",curPos);
				}
			}
			else if(DefaultDA.GetCount() > 0)
				TmpData.OptionArray.Append(DefaultDA);

			if(XP.FindTag("ignoreErrors",false) && XP.GetTagDataString().CompareNoCase("true") == 0)
				TmpData.IgnoreErrors = true;
			else
				TmpData.IgnoreErrors = false;

			if(XP.FindTag("newFile",false) && XP.GetTagDataString().CompareNoCase("true") == 0)
				TmpData.newFile = true;
			else
				TmpData.newFile = false;

			CStringArray *SA = NULL;
			MyCStringArray *MSA = NULL;
			if(TmpData.MethodType == 0)
			{
				if(XP.FindTag("numTimes",false))
				{
					TmpData.numTimes = ToInt(XP.GetTagDataString());
				}
				else
					TmpData.numTimes = 1;

				while(XP.FindTag("section",true))
				{
					int l = 1;
					if(XP.FindTag("numInstances",false))
					{
						l = ToInt(XP.GetTagDataString());
						if(l<1)
							LOGERROR("numInstances must be greater than 0");
					}
					XP.GoUp();
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					//StripComments(*MSA);
					for(int i=0;i<l;i++)
					{
						TmpData.Section.Add(*MSA);
					}
					delete MSA;
				}

				if(XP.FindTag("source",false))
				{
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					TmpData.Source.Add(*MSA);
					delete MSA;
				}
				else
					LOGERROR("source tag missing under an 'append' data tag");
			}
			else if(TmpData.MethodType == 1)
			{
				while(XP.FindTag("section",true))
				{
					int l = 1;
					if(XP.FindTag("numInstances",false))
					{
						l = ToInt(XP.GetTagDataString());
						if(l<1)
							LOGERROR("numInstances must be greater than 0");
					}
					XP.GoUp();
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					//StripComments(*MSA);
					for(int i=0;i<l;i++)
					{
						TmpData.Section.Add(*MSA);
					}
					delete MSA;
				}
				while(XP.FindTag("dest",false))
				{
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					TmpData.Dest.Add(*MSA);
					delete MSA;
				}
				while(XP.FindTag("source",false))
				{
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					TmpData.Source.Add(*MSA);
					delete MSA;
				}
				if(TmpData.Section.GetCount() <= 0)
					LOGERROR("no section tags under a 'sectionreplace' data tag");
				if(TmpData.Dest.GetCount() <= 0)
					LOGERROR("no dest tags under a 'sectionreplace' data tag");
				if(TmpData.Source.GetCount() <= 0)
					LOGERROR("no source tags under a 'sectionreplace' data tag");
			}
			else if(TmpData.MethodType == 2)
			{
				if(XP.FindTag("sourcefile",false))
				{
					TmpData.FileToCopy = ScriptDir + "\\" + ConvertSlashes(XP.GetTagDataString());
				}
				else
					LOGERROR("no sourcefile tag under a 'copyfile' data tag");

				if(XP.FindTag("scanfile",false) && XP.GetTagDataString().CompareNoCase("true") == 0)
					TmpData.ScanFile = true;
				else	
					TmpData.ScanFile = false;
			}
/*			else if(TmpData.MethodType == 3)
			{
				if(XP.FindTag("numTimes",false))
				{
					TmpData.numTimes = ToInt(XP.GetTagDataString());
				}
				else
					TmpData.numTimes = 1;

				while(XP.FindTag("section",true))
				{
					int l = 1;
					if(XP.FindTag("numInstances",false))
					{
						l = ToInt(XP.GetTagDataString());
						if(l<1)
							LOGERROR("numInstances must be greater than 0");
					}
					XP.GoUp();
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					for(int i=0;i<l;i++)
					{
						TmpData.Section.Add(*MSA);
					}
					delete MSA;
				}
				while(XP.FindTag("source",false))
				{
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					TmpData.Source.Add(*MSA);
					delete MSA;
				}
				if(TmpData.Section.GetCount() <= 0)
					LOGERROR("no section tags under a 'sectionappend' data tag");
				if(TmpData.Source.GetCount() <= 0)
					LOGERROR("no source tag under a 'sectionappend' data tag");
			}*/
			else if(TmpData.MethodType == 4)
			{
				if(XP.FindTag("newfilename",false))
				{
					TmpData.FileToCopy = theDlg->Directory + "\\" + ConvertSlashes(XP.GetTagDataString());
				}
				else
					LOGERROR("no newfilename attribute under a 'renamefile' data tag");
			}
			else if(TmpData.MethodType == 5)
			{
				while(XP.FindTag("section",true))
				{
					int l = 1;
					if(XP.FindTag("numInstances",false))
					{
						l = ToInt(XP.GetTagDataString());
						if(l<1)
							LOGERROR("numInstances must be greater than 0");
					}
					XP.GoUp();
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					//StripComments(*MSA);
					for(int i=0;i<l;i++)
					{
						TmpData.Section.Add(*MSA);
					}
					delete MSA;
				}
			}
			else if(TmpData.MethodType == 6)
			{
				if(XP.FindTag("numTimes",false))
				{
					TmpData.numTimes = ToInt(XP.GetTagDataString());
				}
				else
					TmpData.numTimes = 1;

				while(XP.FindTag("section",true))
				{
					int l = 1;
					if(XP.FindTag("numInstances",false))
					{
						l = ToInt(XP.GetTagDataString());
						if(l<1)
							LOGERROR("numInstances must be greater than 0");
					}
					XP.GoUp();
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					//StripComments(*MSA);
					for(int i=0;i<l;i++)
					{
						TmpData.Section.Add(*MSA);
					}
					delete MSA;
				}
				while(XP.FindTag("dest",false))
				{
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					TmpData.Dest.Add(*MSA);
					delete MSA;
				}
				while(XP.FindTag("source",false))
				{
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					TmpData.Source.Add(*MSA);
					delete MSA;
				}
				if(TmpData.Dest.GetCount() <= 0)
					LOGERROR("no dest tags under a 'filereplace' data tag");
				if(TmpData.Source.GetCount() <= 0)
					LOGERROR("no source tags under a 'filereplace' data tag");
			}
			else if(TmpData.MethodType == 7) // sectionmodify
			{
				while(XP.FindTag("section",true))
				{
					int l = 1;
					if(XP.FindTag("numInstances",false))
					{
						l = ToInt(XP.GetTagDataString());
						if(l<1)
							LOGERROR("numInstances must be greater than 0");
					}
					XP.GoUp();
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					//StripComments(*MSA);
					for(int i=0;i<l;i++)
					{
						TmpData.Section.Add(*MSA);
					}
					delete MSA;
				}
				while(XP.FindTag("source",false))
				{
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					TmpData.Source.Add(*MSA);
					delete MSA;
				}

				if(TmpData.Section.GetCount() <= 0)
					LOGERROR("no section tags under a 'sectionmodify' data tag");
				for(int j=0;j<TmpData.Section.GetCount();j++)
				{
					if(TmpData.Section[j].GetCount() <= 0)
						LOGERROR("empty section tag under a 'sectionmodify' data tag");
					else if(TmpData.Section[j][0].Left(1) != "[")
						LOGERROR("first line of a section tag under a 'sectionmodify' data tag doesn't start with '['");
				}

				if(TmpData.Source.GetCount() > TmpData.Section.GetCount())
					LOGERROR("more source tags than section tags under a 'sectionmodify' data tag");

				if(TmpData.Source.GetCount() <= 0)
					LOGERROR("no source tags under a 'sectionmodify' data tag");
				for(int j=0;j<TmpData.Source.GetCount();j++)
				{
					if(TmpData.Source[j].GetCount() <= 0)
						LOGERROR("empty source tag under a 'sectionmodify' data tag");
				}
			}
			else if(TmpData.MethodType == 8) // hexedit
			{
				while(XP.FindTag("offset",true))
				{
					int l = 1;
					if(XP.FindTag("numInstances",false))
					{
						l = ToInt(XP.GetTagDataString());
						if(l<1)
							LOGERROR("numInstances must be greater than 0");
					}
					XP.GoUp();
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					//StripComments(*MSA);
					for(int i=0;i<l;i++)
					{
						TmpData.Section.Add(*MSA);
					}
					delete MSA;
				}
				while(XP.FindTag("source",false))
				{
					MSA = (MyCStringArray*)XP.GetTagDataArray();
					TmpData.Source.Add(*MSA);
					delete MSA;
				}

				if(TmpData.Section.GetCount() <= 0)
					LOGERROR("no offset tags under a 'hexedit' data tag");
				for(int j=0;j<TmpData.Section.GetCount();j++)
				{
					if(TmpData.Section[j].GetCount() <= 0)
						LOGERROR("empty offset tag under a 'hexedit' data tag");
				}

				if(TmpData.Source.GetCount() > TmpData.Section.GetCount())
					LOGERROR("more source tags than offset tags under a 'hexedit' data tag");

				if(TmpData.Source.GetCount() <= 0)
					LOGERROR("no source tags under a 'hexedit' data tag");
				for(int j=0;j<TmpData.Source.GetCount();j++)
				{
					if(TmpData.Source[j].GetCount() <= 0)
						LOGERROR("empty source tag under a 'hexedit' data tag");
				}
			}//end hededit

			if(TmpData.FileToModify.CompareNoCase(theDlg->Directory + "\\EXE\\Freelancer.ini") == 0)
				Data.InsertAt(0,TmpData);
			else if(TmpData.MethodType != 2 && TmpData.MethodType != 4)
			{
				bool found = false;
				for(int j=0;j<Data.GetCount();j++)
				{
					if(Data[j].FileToModify.CompareNoCase(TmpData.FileToModify) == 0)
					{
						for(int k=j+1;k<Data.GetCount();k++)
						{
							if(Data[k].FileToModify.CompareNoCase(TmpData.FileToModify) != 0)
							{
								k = k-1;
								break;
							}
						}
						found = true;
						if(k+1<Data.GetCount())
							Data.InsertAt(k+1,TmpData);
						else
							Data.Add(TmpData);
						break;
					}
				}
				if(found == false)
					Data.Add(TmpData);
			}
			else
				Data.Add(TmpData);

			XP.GoUp();
		}
	}

	if(true)
	{
		BaseCount = (int)Data.GetCount();
		bFoundBak = false;
		if(!FindModFiles())
			LOGERROR("problem while searching mod directory for files");
		else if(bFoundBak)
			theDlg->Log("Warning: mods should not contain files that end in .flmmbak (to fix, remove all the *.flmmbak files from this mod's directory)");
		BaseCount = 0;

		if(Header.Name.GetLength() <= 0)
		{
			int pos = ScriptDir.ReverseFind('\\');
			if(pos)
			{
				Header.Name = ScriptDir.Mid(pos+1);
			}
		}
	}

	if(Data.GetCount() <= 0)
	{
		if(PathFileExists(ScriptLoc.GetBuffer()))
		{
			LOGERROR("this mod is empty; activating it would do nothing!");
		}
		else
		{
			LOGERROR("this mod is empty and doesn't have a script.xml file; activating it would do nothing!");
		}
	}

	bool Legal = false;
	CString tmp;
	for(int i=0;i<Data.GetCount();i++)
	{
		if(Data[i].FileToModify.GetLength() <= 0)
			continue;
		
		if(Data[i].subType == MSData::SubType::Restart)
		{
			Legal = true;
			break;
		}

		tmp = Data[i].FileToModify.Mid(theDlg->Directory.GetLength());
		if(tmp.Left(6).CompareNoCase("\\data\\") == 0 || tmp.Left(6).CompareNoCase("\\dlls\\") == 0 || tmp.Left(5).CompareNoCase("\\exe\\") == 0)
		{
			Legal = true;
			break;
		}
	}
	if(!Legal)
	{
		LOGERROR("This mod (" + Header.Name + ") doesn't contain any files under the DATA, DLLS, or BIN folders, "
			+ "so it wouldn't modify anything!\r\nCheck the folder structure for this mod.");
	}


	CheckForSkips(true);


	ResDLLFileName = "";
	CIGRegistry myReg(HKEY_LOCAL_MACHINE,"Software",false);
	myReg.DownLevel("Freelancer Mod Manager",true);
	tmp = ScriptDir.Right(ScriptDir.GetLength()-theApp.AppDir.GetLength()-1);
	CString data;
	if(!myReg.ReadString(tmp,data))
	{
		Activated = false;
	}
	else
	{
		Activated = true;
		int resLoc = data.Find("-");
		if(resLoc >= 0)
		{
			ResDLLFileName = data.Mid(resLoc+1);
			data = data.Left(resLoc);
		}

		int optionId, itemId, curPos = 0;
		CString token = data.Tokenize(":,",curPos);
		while (token != "")
		{
			optionId = ToInt(token);
			token = data.Tokenize(":,",curPos);
			if(token == "")
				break;
			itemId = ToInt(token);
			for(i=0;i<ModOption.GetCount();i++)
			{
				if(optionId == ModOption[i].Id)
					ModOption[i].selectedItem = itemId;
			}
			token = data.Tokenize(":,",curPos);
		}
	}

	CheckForSkips(false);


	ReadmeLoc = ScriptDir + "\\readme.txt";
	if(!PathFileExists(ReadmeLoc))
	{
		ReadmeLoc = ScriptDir + "\\readme.html";
		if(!PathFileExists(ReadmeLoc))
			ReadmeLoc = "";
	}

	
	
	return true;
}

bool CModScript::Activate(bool Test)
{
	CWaitCursor wc;
	CStdioFile myFile;
	CFileException fileException;
	CStringArray FileBuffer;
	CString buffer;
	StringResourceDll ResDLL;
	CStringArray OrigLoc, NewLoc;
	bool Sequential = false, Skip = false;

	TCHAR tszTempFolder[MAX_PATH+1];
	if(Test)
		GetTempPath(MAX_PATH, tszTempFolder);

	TIME_SCOPE("CModScript::Activate");

	CheckForSkips();

	for(int i=0;i<Data.GetCount();i++)
	{
		MSData *tmpData = &(Data[i]);

		if(i > 0)
		{
			theDlg->ProgressCtrl.StepIt();

			int counter = (int)Data.GetCount()/50 + 1;
			if(i % counter == 0)
			{
				OutputDebugString("Redrawing progress control...\n");
				theDlg->ProgressCtrl.RedrawWindow();
			}
		}

		if(Data[i].Skip)
		{
			CString tmp;
			tmp = "Skipping " + Data[i].FileToModify + "\n";
			OutputDebugString(tmp);
			continue;
		}

		char buf[400];
		if(FileBuffer.GetCount() <= 0)
		{
			strcpy(buf,Data[i].FileToModify.GetBuffer());
			strcat(buf,".flmmbak");
			if(Data[i].subType != MSData::SubType::Cache && PathFileExists(Data[i].FileToModify.GetBuffer()) && !PathFileExists(buf))
			{
				bool found = false;
				for(int j=0;j<i;j++)
				{
					if((Data[j].MethodType == 2 || Data[j].MethodType == 4) && Data[j].FileToModify.CompareNoCase(Data[i].FileToModify) == 0)
					{
						found = true;
						break;
					}
				}

				// rename the file if it wasn't previously copied/renamed and (if the method is 2) we're not doing a testing run
				if(!found && !(Data[i].MethodType == 2 && Test))
					SHRenameFile(Data[i].FileToModify,buf);
			}
		}

		if(Data[i].MethodType == 2)
		{
			if(Test)
			{
				if(Data[i].subType != MSData::SubType::Cache)
				{
					NewLoc.Add(Data[i].FileToCopy);
					OrigLoc.Add(Data[i].FileToModify);
				}
				continue;
			}
			else if(theDlg->bEnableModCaching && Data[i].subType == MSData::SubType::Cache && PathFileExists(Data[i].FileToModify) && FilesEqual(Data[i].FileToCopy, Data[i].FileToModify))
				continue;

			if(!SHCopyFile(Data[i].FileToCopy, Data[i].FileToModify, !(theDlg->bEnableModCaching && Data[i].subType == MSData::SubType::Cache)))
			{
				MINOR(LOGERROR("SHCopyFile failed ('" + Data[i].FileToCopy + "' to '" + Data[i].FileToModify + "')"));
			}

			if(theDlg->MakeFilesReadOnly)
				MakeReadOnly(Data[i].FileToModify, true);
		}

		if(Data[i].MethodType == 4)
		{
			if(Test)
				continue;

			if(!SHCopyFile(buf,Data[i].FileToCopy.GetBuffer()))
			{
				MINOR(LOGERROR("SHCopyFile failed ('" + buf + "' to '" + Data[i].FileToCopy + "')"));
			}
		}
		else
		{
			if(Data[i].MethodType == 2 && Data[i].ScanFile == false)
				continue;

			CString FileToModify = Data[i].FileToModify;
			bool UsingAlternateLoc = false;
			bool UsingTempFile = false;
			int newLocIndex = 0;
			if(Test)
			{
				for(newLocIndex=0;newLocIndex<OrigLoc.GetCount();newLocIndex++)
				{
					if(OrigLoc[newLocIndex].CompareNoCase(FileToModify) == 0)
					{
						FileToModify = NewLoc[newLocIndex];
						UsingAlternateLoc = true;
						break;
					}
				}
			}
			if(FileBuffer.GetCount() <= 0 && UsingAlternateLoc /* which implies !Test */)
			{
				if(!PathFileExists(FileToModify.GetBuffer()))
				{
					MINOR(LOGERROR("file '" + FileToModify + "' doesn't exist"));
				}
				else
				{
					if(FileToModify.GetLength() < (int)_tcslen(tszTempFolder) || strncmp(tszTempFolder, FileToModify.GetBuffer(), _tcslen(tszTempFolder)) != 0)
					{
						TCHAR tszTempFile[MAX_PATH+1];
						if(GetTempFileName(tszTempFolder, "FLM", 0, tszTempFile) == 0)
						{
							MINOR(LOGERROR("unable to generate a temporary filename"));
						}

						int retVal;
						if(Data[i].subType == MSData::SubType::Restart)
							retVal = FLS1(FileToModify, tszTempFile);
						else
							retVal = Bini(FileToModify, tszTempFile);
						if(retVal != 0)
						{
							if(retVal == 3)
							{
								// No need to do anything
							}
							else
								MINOR(LOGERROR2("Problem uncompressing file: " + FileToModify));
						}
						else
							FileToModify = NewLoc[newLocIndex] = tszTempFile;
					}
				}
			}
			else if(FileBuffer.GetCount() <= 0)
			{
				if(!PathFileExists(Data[i].FileToModify.GetBuffer()))
				{
					if(!PathFileExists(buf))
					{
						if(!Data[i].newFile)
						{
							MINOR(LOGERROR("file '" + Data[i].FileToModify + "' doesn't exist"));
						}
					}
					else
					{
						int retVal;
						if(Data[i].subType == MSData::SubType::Restart)
							retVal = FLS1(buf,Data[i].FileToModify);
						else
							retVal = Bini(buf,Data[i].FileToModify);
						if(retVal != 0)
						{
							if(retVal == 3)
							{
								SHCopyFile(buf,Data[i].FileToModify);
							}
							else
							{
								MINOR(LOGERROR("Problem uncompressing file: " + Data[i].FileToModify+ ".flmmbak"));
							}
						}
					}
				}
			}

			if(FileBuffer.GetCount() <= 0 && !Data[i].newFile)
			{
				if(!myFile.Open(FileToModify,CFile::modeCreate | CFile::modeNoTruncate | CFile::modeRead | CFile::shareDenyNone,&fileException))
				{
					char buf[300];
					sprintf(buf, "Can't open file %s, error = %u\n", FileToModify, fileException.m_cause );
					fileException.ReportError();
					MINOR(LOGERROR2(buf));
				}

				FileBuffer.RemoveAll();
				while(myFile.ReadString(buffer))
				{
					buffer.Trim();
					FileBuffer.Add(buffer);
				}
				myFile.Close();
			}
			else
				OutputDebugString("Skipping Open...\n");

			if(Data[i].MethodType == 0)
			{
				MSData tmpData;
				tmpData = Data[i];

				if(Data[i].Section.GetCount() > 0)
				{
/*					bool exit = false;
					for(int l=0;l<Data[i].Section.GetCount();l++)
					{
					if(!FileSearch(Data[i].Section[l],FileBuffer,LineNumber))
					{
					exit = true;
					break;
					}
					LineNumber++;
					}
					if(exit)
					break;
*/
					int LineNumber = 0;
					int tmp = Data[i].numTimes;
					if(tmp <= 0)
						tmp = 1;

					for(int k=0;k<tmp;k++)
					{
						bool exit = false;
						for(int l=0;l<Data[i].Section.GetCount();l++)
						{
							if(!FileSearch(Data[i].Section[l],FileBuffer,LineNumber))
							{
								if(Data[i].numTimes <= 0)
								{
									exit = true;
									break;
								}
								else
								{
									CString ErrMsg;
									ErrMsg.Format("Unable to find section (%d rep):\r\n",k+1);
									for(int m=0;m<Data[i].Section[l].GetCount();m++)
										ErrMsg += Data[i].Section[l][m] + "\r\n";
									ErrMsg += "in '" + Data[i].FileToModify + "'";
									MINOR(LOGERROR2(ErrMsg));
								}
							}
							LineNumber++;
						}
						if(exit)
							break;

						if(FindSectionEnd(FileBuffer,LineNumber))
							FileBuffer.InsertAt(LineNumber,&(Data[i].Source.GetAt(0)));
						else
							FileBuffer.Append(Data[i].Source[0]);

						if(Data[i].numTimes <= 0)
							k--;
					}
				}
				if(Data[i].Section.GetCount() <= 0)
				{
					FileBuffer.Add("\n");
					FileBuffer.Append(Data[i].Source[0]);
				}
			}
			else if(Data[i].MethodType == 1)
			{
				int LineNumber = 0;
				for(int l=0;l<Data[i].Section.GetCount();l++)
				{
					if(!FileSearch(Data[i].Section[l],FileBuffer,LineNumber))
					{
						if(Data[i].Section[l].GetCount() <= 1)
						{
							MINOR(LOGERROR2("Unable to find section '" + Data[i].Section[l][0] + "' in '" + Data[i].FileToModify + "'"));
						}
						else
						{
							MINOR(LOGERROR2("Unable to find section '" + Data[i].Section[l][0] + "'(...) in '" + Data[i].FileToModify + "'"));
						}
					}
					LineNumber++;
				}
				if(LineNumber < 0)
					continue;
				int SectionLineNumber = LineNumber;

				for(int j=0;j<Data[i].Dest.GetCount();j++)
				{
					if(FileSearch(Data[i].Dest[j],FileBuffer,LineNumber,true))
					{
						FileBuffer.RemoveAt(LineNumber,Data[i].Dest[j].GetCount());
						FileBuffer.InsertAt(LineNumber,&Data[i].Source[j]);
						LineNumber = SectionLineNumber;
					}
					else
					{
						if(Data[i].Dest[j].GetCount() <= 1)
						{
							MINOR(LOGERROR2("Unable to find dest '" + Data[i].Dest[j][0] + "' in '" + Data[i].FileToModify + "'"));
						}
						else
						{
							MINOR(LOGERROR2("Unable to find dest '" + Data[i].Dest[j][0] + "\\n" + Data[i].Dest[j][1] + (Data[i].Dest[j].GetCount() > 2 ? "'(...)" : "'") + " in '" + Data[i].FileToModify + "'"));
						}
					}
				}
			}
/*			else if(Data[i].MethodType == 3)
			{
				int LineNumber = 0;

				int tmp = Data[i].numTimes;
				if(tmp <= 0)
					tmp = 1;
				for(int k=0;k<tmp;k++)
				{
					if(Data[i].numTimes <= 0)
						k--;

					bool exit = false;
					for(int l=0;l<Data[i].Section.GetCount();l++)
					{
					if(!FileSearch(Data[i].Section[l],FileBuffer,LineNumber))
					{
					exit = true;
					break;
					}
					LineNumber++;
					}
					if(exit)
					break;

					CStringArray myArray;
					myArray.Add("");
					if(FileSearch(myArray,FileBuffer,LineNumber))
					{
					FileBuffer.InsertAt(LineNumber,&Data[i].Source[0]);
					}
					else
					{
					FileBuffer.Append(Data[i].Source[0]);
					break;
					}
					}
					}*/
			else if(Data[i].MethodType == 5)
			{
				int LineNumber = 0,SectionLineNumber = 0;
				for(int l=0;l<Data[i].Section.GetCount();l++)
				{
					if(!FileSearch(Data[i].Section[l],FileBuffer,LineNumber))
					{
						MINOR(LOGERROR2("Unable to find a section in '" + Data[i].FileToModify + "'"));
					}

					SectionLineNumber = LineNumber;

					CStringArray myArray;
					myArray.Add("");
					if(!FileSearch(myArray,FileBuffer,LineNumber))
					{
						LineNumber = (int)FileBuffer.GetCount()-1;
					}
					if(LineNumber <= SectionLineNumber)
					{
						MINOR(LOGERROR2("Unable to find a space or EOF after section"));
					}
					FileBuffer.RemoveAt(SectionLineNumber,LineNumber-SectionLineNumber);

					LineNumber = SectionLineNumber+1;
				}
			}
			else if(Data[i].MethodType == 6)
			{
				int LineNumber = 0;

				while(true)
				{
					bool exit = false;
					for(int l=0;l<Data[i].Section.GetCount();l++)
					{
						if(!FileSearch(Data[i].Section[l],FileBuffer,LineNumber))
						{
							exit = true;
							break;
						}
						LineNumber++;
					}
					if(exit)
						break;

					for(int j=0;j<Data[i].Dest.GetCount();j++)
					{
						int tmp = Data[i].numTimes;
						if(tmp <= 0)
							tmp = 1;
						for(int k=0;k<tmp;k++)
						{
							if(Data[i].numTimes <= 0)
								k--;
							if(FileSearch(Data[i].Dest[j],FileBuffer,LineNumber))
							{
								FileBuffer.RemoveAt(LineNumber,Data[i].Dest[j].GetCount());
								FileBuffer.InsertAt(LineNumber,&Data[i].Source[j]);
								LineNumber++;
							}
							else
							{
								if(Data[i].numTimes <= 0)
									break;

								if(Data[i].Dest[j].GetCount() <= 1)
								{
									MINOR(LOGERROR2("Unable to find dest '" + Data[i].Dest[j][0] + "' (#" + ItoCS(Data[i].numTimes) + ") in '" + Data[i].FileToModify + "'"));
								}
								else
								{
									MINOR(LOGERROR2("Unable to find dest '" + Data[i].Dest[j][0] + "'(...) (#" + ItoCS(Data[i].numTimes) + ") in '" + Data[i].FileToModify + "'"));
								}
							}
						}
					}
					if(Data[i].Section.GetCount() <= 0)
						break;
				}
			}
			else if(Data[i].MethodType == 7) // sectionmodify
			{
				int LineNumber = 0;
				int SourceIndex = 0;
				for(int l=0;l<Data[i].Section.GetCount();l++)
				{
					CMapStringToString *map = MakeMapFromStringArray(Data[i].Section[l], 1);
					while(true)
					{
						if(!FileSearch(Data[i].Section[l][0], FileBuffer, LineNumber))
						{
							if(map)
								delete map;
							if(Data[i].Section[l].GetCount() <= 1)
							{
								LOGERROR2("Unable to find section '" + Data[i].Section[l][0] + "' in '" + Data[i].FileToModify + "'");
							}
							else
							{
								LOGERROR2("Unable to find section '" + Data[i].Section[l][0] + "'(...) in '" + Data[i].FileToModify + "'");
							}
						}

						LineNumber++;

						if(map)
						{
							CString tmp;
							CMapStringToString::CPair *pPair = map->PGetFirstAssoc();
							bool valid = true;
							while(pPair)
							{
								if(!GetValue(pPair->key, tmp, FileBuffer, LineNumber) || tmp.CompareNoCase(pPair->value) != 0)
								{
									valid = false;
									break;
								}	
								pPair = map->PGetNextAssoc(pPair);
							}

							if(valid)
								break;	
						}
						else
							break;
					}
					
					if(map)
						delete map;

					// Alternate between section/source, putting any excess sections before the last source
					if(SourceIndex + 1 < Data[i].Source.GetCount() || l + 1 == Data[i].Section.GetCount())
					{
						CMapStringToString *map = MakeMapFromStringArray(Data[i].Source[SourceIndex]);
						if(map)
						{
							CString tmp;
							CMapStringToString::CPair *pPair = map->PGetFirstAssoc();
							CStringList prevKeys;
							CString key;
							while(pPair)
							{
								key = pPair->key;
								key = key.Trim();
								if(prevKeys.Find(key))
									SetValue(key, pPair->value, FileBuffer, LineNumber, true);
								else
								{
									SetValue(key, pPair->value, FileBuffer, LineNumber, false);
									prevKeys.AddTail(key);
								}

								pPair = map->PGetNextAssoc(pPair);
							}
							delete map;
						}
						else
						{
							LOGERROR2("Invalid key/value pair in a source element ('" + Data[i].Source[SourceIndex][0] + "' (...)) under the section '" + Data[i].Section[l][0] + "' (which modifies '" + Data[i].FileToModify + "')");
						}

						SourceIndex++;
						LineNumber = 0;
					}
				}
			}//end sectionmodify
			else if(Data[i].MethodType == 8) // hexedit
			{
				/*
				int LineNumber = 0;
				int SourceIndex = 0;
				for(int l=0;l<Data[i].Section.GetCount();l++)
				{
					CMapStringToString *map = MakeMapFromStringArray(Data[i].Section[l], 1);
					while(true)
					{
						if(!FileSearch(Data[i].Section[l][0], FileBuffer, LineNumber))
						{
							if(map)
								delete map;
							if(Data[i].Section[l].GetCount() <= 1)
							{
								LOGERROR2("Unable to find section '" + Data[i].Section[l][0] + "' in '" + Data[i].FileToModify + "'");
							}
							else
							{
								LOGERROR2("Unable to find section '" + Data[i].Section[l][0] + "'(...) in '" + Data[i].FileToModify + "'");
							}
						}

						LineNumber++;

						if(map)
						{
							CString tmp;
							CMapStringToString::CPair *pPair = map->PGetFirstAssoc();
							bool valid = true;
							while(pPair)
							{
								if(!GetValue(pPair->key, tmp, FileBuffer, LineNumber) || tmp.CompareNoCase(pPair->value) != 0)
								{
									valid = false;
									break;
								}	
								pPair = map->PGetNextAssoc(pPair);
							}

							if(valid)
								break;	
						}
						else
							break;
					}
					
					if(map)
						delete map;

					// Alternate between section/source, putting any excess sections before the last source
					if(SourceIndex + 1 < Data[i].Source.GetCount() || l + 1 == Data[i].Section.GetCount())
					{
						CMapStringToString *map = MakeMapFromStringArray(Data[i].Source[SourceIndex]);
						if(map)
						{
							CString tmp;
							CMapStringToString::CPair *pPair = map->PGetFirstAssoc();
							CStringList prevKeys;
							CString key;
							while(pPair)
							{
								key = pPair->key;
								key = key.Trim();
								if(prevKeys.Find(key))
									SetValue(key, pPair->value, FileBuffer, LineNumber, true);
								else
								{
									SetValue(key, pPair->value, FileBuffer, LineNumber, false);
									prevKeys.AddTail(key);
								}

								pPair = map->PGetNextAssoc(pPair);
							}
							delete map;
						}
						else
						{
							LOGERROR2("Invalid key/value pair in a source element ('" + Data[i].Source[SourceIndex][0] + "' (...)) under the section '" + Data[i].Section[l][0] + "' (which modifies '" + Data[i].FileToModify + "')");
						}

						SourceIndex++;
						LineNumber = 0;
					}
					
				}*/
			}//end hexedit

			if(i+1 < Data.GetCount() && !Data[i+1].Skip && Data[i].FileToModify.CompareNoCase(Data[i+1].FileToModify) == 0 && Data[i+1].MethodType != 2 && Data[i+1].MethodType != 4)
				Sequential = true;
			else
				Sequential = false;

			if(UsingAlternateLoc && !Sequential)
			{
				// Clean up any temporary files used
				if(FileToModify.GetLength() >= (int)_tcslen(tszTempFolder) && strncmp(tszTempFolder, FileToModify.GetBuffer(), _tcslen(tszTempFolder)) == 0)
					SHDeleteFile(FileToModify);
			}
			else
			{
				CString errMsg;
				for(int j=0;j<FileBuffer.GetCount();j++)
				{
					if(!ParseResources(FileBuffer[j], ResDLL, errMsg))
					{
						LOGERROR2(errMsg);
					}
				}

				if(!Test)
				{
					if(Sequential)
					{
						OutputDebugString("Sequential file\n");
						continue;
					}

					CreateNewDirectories(Data[i].FileToModify);


					MakeReadOnly(Data[i].FileToModify,false);

					if(!myFile.Open(Data[i].FileToModify,CFile::modeCreate | CStdioFile::modeWrite,&fileException))
					{
						char buf[300];
						sprintf(buf, "Can't open file %s, error = %u\n", Data[i].FileToModify, fileException.m_cause );
						fileException.ReportError();
						MINOR(LOGERROR(buf));
					}
					for(int j=0;j<FileBuffer.GetCount();j++)
					{
						if(j==FileBuffer.GetCount()-1)
							myFile.WriteString(FileBuffer[j]);
						else
							myFile.WriteString(FileBuffer[j]+"\n");
					}
					myFile.Close();

					if(theDlg->MakeFilesReadOnly)
						MakeReadOnly(Data[i].FileToModify,true);
				}
			}
			if(!Sequential)
				FileBuffer.RemoveAll();
		}
	}
	if(!Test)
		if(ResDLL.MakeResourceDLL())
			ResDLLFileName = ResDLL.DestDllFileName;


	theDlg->ProgressCtrl.StepIt();
	theDlg->ProgressCtrl.RedrawWindow();

	if(!Test)
		SetActivationState(true);

	return true;
}

int CModScript::ToInt(CString String)
{
	return atoi(String.GetBuffer());
}

double CModScript::ToDouble(CString String)
{
	return atof(String.GetBuffer());
}

bool CModScript::FindSectionEnd(CStringArray& FileBuffer, int &LineNumber)
{
	if(LineNumber < 0)
		return false;

	for(int i=LineNumber;i<FileBuffer.GetCount();i++)
	{
		if(FileBuffer[i].GetLength() <= 0 || FileBuffer[i][0] == '[')
		{
			LineNumber = i;
			return true;
		}
	}

	return false;
}

bool CModScript::FileSearch(CString SearchString, CStringArray& FileBuffer, int& LineNumber, bool OneSection)
{
	if(LineNumber<0)
		return false;

	for(int i=LineNumber;i<FileBuffer.GetCount();i++)
	{
		if(OneSection && FileBuffer[i].Left(1) == "[")
			break;

		if(FileBuffer[i].CompareNoCase(SearchString) == 0)
		{
			LineNumber = i;
			return true;
		}	
	}

	LineNumber = -1;
	return false;
}

bool CModScript::FileSearch(CStringArray& SearchString, CStringArray& FileBuffer, int& LineNumber, bool OneSection)
{
	if(LineNumber<0)
		return false;

	for(int i=LineNumber;i<FileBuffer.GetCount();i++)
	{
		if(OneSection && FileBuffer[i].Left(1) == "[")
		{
			LineNumber = -1;
			break;
		}
		if(FileBuffer[i].CompareNoCase(SearchString[0]) == 0)
		{
			LineNumber = i;
			for(int j=1;j<SearchString.GetCount();j++)
			{
				if(i+j>=FileBuffer.GetCount() || FileBuffer[i+j].CompareNoCase(SearchString[j]) != 0)
				{
					LineNumber = -1;
					break;
				}
			}
			if(LineNumber >= 0)
				break;
		}
		else
			LineNumber = -1;
	}

	return LineNumber >= 0;
}

bool CModScript::Deactivate(bool Test)
{
	CWaitCursor wc;
	CStdioFile myFile;
	CFileException fileException;
	CStringArray FileBuffer;
	CString buffer;
	bool RetVal = true;

	for(int i=0;i<Data.GetCount();i++)
	{
		if(i > 0)
		{
			theDlg->ProgressCtrl.StepIt();
			theDlg->ProgressCtrl.RedrawWindow();
		}
		if(Data[i].Skip)
			continue;

		if(Data[i].MethodType == 2)
		{
			if(Test || (theDlg->bEnableModCaching && Data[i].subType == MSData::SubType::Cache))
				continue;

			if(IgnoreFiles.Find(Data[i].FileToModify.MakeLower()) != NULL)
				continue;
			else
				IgnoreFiles.AddTail(Data[i].FileToModify.MakeLower());

			char tmp[300];
			strcpy(tmp,Data[i].FileToModify.GetBuffer());
			strcat(tmp,".flmmbak");
			if(PathFileExists(tmp))
			{
				if(!SHCopyFile(tmp,Data[i].FileToModify))
				{
					LOGWARNING("SHCopyFile failed ('" + tmp + "' to '" + Data[i].FileToModify + "')");
				}
				SHDeleteFile(tmp);
			}
			else
			{
				if(!SHDeleteFile(Data[i].FileToModify))
				{
					LOGWARNING("SHDeleteFile failed: '" + Data[i].FileToModify + "'");
				}
			}
		}
		else if(Data[i].MethodType == 4)
		{
			if(Test)
				continue;

			char tmp[300];
			strcpy(tmp,Data[i].FileToModify.GetBuffer());
			strcat(tmp,".flmmbak");
			if(PathFileExists(tmp))
			{				
				if(!SHMoveFile(tmp,Data[i].FileToModify,true))
				{
					LOGWARNING("SHMoveFile failed ('" + tmp + "' to '" + Data[i].FileToModify + "')");
				}
				SHDeleteFile(Data[i].FileToCopy);
			}
			else
			{
				LOGWARNING("Unable to un-rename file; '" + tmp + "' doesn't exist");
			}
		}
		else
		{
			if(IgnoreFiles.Find(Data[i].FileToModify.MakeLower()) != NULL)
				continue;

			char tmp[300];
			strcpy(tmp,Data[i].FileToModify.GetBuffer());
			strcat(tmp,".flmmbak");
			if(PathFileExists(tmp))
			{
				if(Test)
					continue;

				SHDeleteFile(Data[i].FileToModify);
				if(!SHRenameFile(tmp,Data[i].FileToModify))
				{
					LOGWARNING("SHRenameFile failed ('" + tmp + "' to '" + Data[i].FileToModify + "')");
				}

				IgnoreFiles.AddTail(Data[i].FileToModify.MakeLower());
			}
			else
			{
				bool Previous = false;
				for(int j=0;j<i;j++)
					if(Data[j].FileToModify.CompareNoCase(Data[i].FileToModify) == 0)
						Previous = true;

				if(!Previous)
				{
					if(!Data[i].newFile)
					{
						LOGWARNING("unable to restore '" + Data[i].FileToModify + "' because no backup exists!");
					}
					else
						SHDeleteFile(Data[i].FileToModify);
				}
			}
		}
	}
	
	if(!Test && ResDLLFileName.GetLength() > 0)
	{
		StringResourceDll ResDLL;
		ResDLL.DestDllFileName = ResDLLFileName;
		if(!ResDLL.RemoveResourceDLL())
			RetVal = false;

		ResDLLFileName = "";
	}

	theDlg->ProgressCtrl.StepIt();
	theDlg->ProgressCtrl.RedrawWindow();

	if(!Test)
	{
		SetActivationState(false);
		CheckForSkips(true);
	}

	return RetVal;
}

void CModScript::SetActivationState(bool state)
{
	CString tmp = ScriptDir.Right(ScriptDir.GetLength()-theApp.AppDir.GetLength()-1);

	CIGRegistry myReg(HKEY_LOCAL_MACHINE,"Software",false);
	if(myReg.DownLevel("Freelancer Mod Manager"))
	{
		if(state)
		{
			CString data,tmp2;

			for(int i=0;i<ModOption.GetCount();i++)
			{
				tmp2.Format("%d:%d",ModOption[i].Id,ModOption[i].selectedItem);
				data += tmp2;
				if(i+1<ModOption.GetCount())
					data += ",";
			}
			if(ResDLLFileName != "")
				data += "-" + ResDLLFileName;
			if(!myReg.WriteString(tmp,data))
				theDlg->Log("Error: problem writing bool to registry");
		}
		else
		{
			myReg.DeleteValue(tmp);
		}
	}
	else
		theDlg->Log("Error: can't find 'HKLM\\Software\\Freelancer Mod Manager' in the registry!");

	Activated = state;

	//use new listserver if chosen
	if(theDlg->bUseNewListserver)
	{
		theDlg->ReplaceListserver();
	}


}

int CModScript::CheckForConflicks(CModScript* ModScript)
{
	int RetVal = 0;

	if(Header.Exclusive || ModScript->Header.Exclusive)
		return 2;

	for(int i=0;i<Data.GetCount();i++)
	{
		if(Data[i].Skip)
			continue;

		for(int j=0;j<ModScript->Data.GetCount();j++)
		{
			if(ModScript->Data[j].Skip)
				continue;

			CString tmp = Data[i].FileToModify;

			if(Data[i].FileToModify.CompareNoCase(theDlg->Directory + "\\EXE\\freelancer.ini") == 0
				&& ModScript->Data[j].FileToModify.CompareNoCase(theDlg->Directory + "\\EXE\\freelancer.ini") == 0)
			{
				if(Data[i].Section.GetCount() > 0 && Data[i].Section[0].GetCount() > 0
					&& Data[i].Section[0][0].CompareNoCase("[Resources]") == 0
					&& ModScript->Data[j].Section.GetCount() > 0 && ModScript->Data[j].Section[0].GetCount() > 0
					&& ModScript->Data[j].Section[0][0].CompareNoCase("[Resources]") == 0)
				{
					return 2;
				}
				else
					RetVal = 1;
			}
			if(ResDLLFileName.GetLength() > 0
				&& ModScript->Data[j].FileToModify.CompareNoCase(theDlg->Directory + "\\EXE\\freelancer.ini") == 0)
			{
				if(ModScript->Data[j].Section.GetCount() > 0 && ModScript->Data[j].Section[0].GetCount() > 0
					&& ModScript->Data[j].Section[0][0].CompareNoCase("[Resources]") == 0)
				{
					return 2;
				}
				else
					RetVal = 1;
			}
			if(Data[i].FileToModify.CompareNoCase(theDlg->Directory + "\\EXE\\freelancer.ini") == 0
				&& ModScript->ResDLLFileName.GetLength() > 0 )
			{
				RetVal = 1;
			}
			if(ResDLLFileName.GetLength() > 0 && ModScript->ResDLLFileName.GetLength() > 0)
			{
				RetVal = 1;
			}
			if(Data[i].FileToModify.CompareNoCase(ModScript->Data[j].FileToModify) == 0)
			{
				int t1 = ModScript->Data[j].MethodType;
				int t2 = Data[i].MethodType;

				if(ModScript->Data[j].MethodType == 2 || Data[i].MethodType == 4 || ModScript->Data[j].MethodType == 4)
					return 2;

				if(Data[i].MethodType == 0 || ModScript->Data[j].MethodType == 0
					|| Data[i].MethodType == 3 || ModScript->Data[j].MethodType == 3
					|| Data[i].MethodType == 6 || ModScript->Data[j].MethodType == 6)
				{
					RetVal = 1;
					continue;
				}

				// 1 (sectionreplace), 5 (sectiondelete), and 7 (sectionmodify) are remaining
		
				bool Equal = true;
				if(Data[i].Section.GetCount() != ModScript->Data[j].Section.GetCount())
					Equal = false;
				else
				{
					for(int k=0;k<Data[i].Section.GetCount();k++)
					{
						if(!CompareStringArrays(Data[i].Section[k],ModScript->Data[j].Section[k]))
						{
							Equal = false;
							break;
						}
					}
				}

				if(Equal)
				{
					if(Data[i].MethodType == 5 || ModScript->Data[j].MethodType == 5)
						return 2;

					if(ModScript->Data[j].MethodType != 7)
					{
						for(int k=0;k<Data[i].Dest.GetCount();k++)
						{
							for(int l=0;l<ModScript->Data[j].Dest.GetCount();l++)
							{
								if(CompareStringArrays(Data[i].Dest[k],ModScript->Data[j].Dest[l]))
									return 2;
							}
						}
					}
				}

				RetVal = 1;
			}
		}
	}

	return RetVal;
}

bool CModScript::FindModFiles(void)
{
	CFileFind finder;
	CString tmp;
	CString DllName[50];
	CString DllPath[50];
	int numDlls = 0;

	CString Dir;
	GetCurrentDirectory(300,Dir.GetBufferSetLength(300));
	Dir.ReleaseBufferSetLength(300);

	BOOL bWorking = finder.FindFile("*.*");
	bool SkipFile = false;
	CString FileName = "";
	while (bWorking)
	{
		SkipFile = false;
		bWorking = finder.FindNextFile();

		// skip . and .. files; otherwise, we'd recur infinitely!
		if (finder.IsDots())
			continue;

		// if it's a directory, recursively search it
		if (finder.IsDirectory())
		{
			tmp = finder.GetFilePath();
			SetCurrentDirectory(tmp.GetBuffer());
			if(!FindModFiles())
				return false;
			SetCurrentDirectory(Dir.GetBuffer());
			continue;
		}

		FileName = finder.GetFileName().MakeLower();

		if(FileName.Compare("readme.txt") == 0 || FileName.Compare("installinfo.txt") == 0)
			continue;

		if(FileName.Right(4).Compare(".xml") == 0
			|| FileName.Right(4).Compare(".htm") == 0 || FileName.Right(5).Compare(".html") == 0)
			continue;

		if(FileName.Right(8).Compare(".flmmbak") == 0)
		{
			if(Header.Version >= 1.4)	
				LOGERROR("mods should not contain files that end in .flmmbak. Problem file: '" + finder.GetFilePath() + "' (possibly more)");
			else
			{
				bFoundBak = true;
				continue;
			}
		}

		CString filePath = finder.GetFilePath();
		for(int i=0;i<BaseCount;i++)
		{
			if(Data[i].FileToCopy.CompareNoCase(filePath) == 0)
			{
				SkipFile = true;
				break;
			}
		}
		if(SkipFile)
			continue;

		MSData TmpData;

		if(Dir.Left(ScriptDir.GetLength() + 11).CompareNoCase(ScriptDir + "\\data\\cache") == 0)
		{
			if(Dir.Left(ScriptDir.GetLength() + 12 + ScriptDirTitle.GetLength()).CompareNoCase(ScriptDir + "\\data\\cache\\" + ScriptDirTitle) == 0)
				TmpData.subType = MSData::SubType::Cache;
			else
				LOGERROR("cache files must be stored in data\\cache\\" + ScriptDirTitle + "\\");
		}

		if(FileName.Right(4).Compare(".dll") == 0)
		{
			if(numDlls >= 50)
				LOGERROR(">50 DLL's");
			
			DllName[numDlls] = FileName;
			DllPath[numDlls] = filePath;
			numDlls++;
		}
		else
		{
			TmpData.MethodType = 2;
			TmpData.FileToCopy = filePath;
			if(FileName.Compare("restart.fl") == 0)
			{
				TmpData.FileToModify = theDlg->GetSavedGameDir() + "\\restart.fl";
				TmpData.subType = MSData::SubType::Restart;
				bModifiesRestart = true;
			}
			else
				TmpData.FileToModify = theDlg->Directory + TmpData.FileToCopy.Mid(ScriptDir.GetLength());
			TmpData.ScanFile = false;
			Data.InsertAt(0,TmpData);
		}
	}
	finder.Close();


	for(int i=0;i<numDlls;i++)
	{
		for(int j=i+1;j<numDlls;j++)
		{
			if(DllName[i].CompareNoCase(DllName[j]) > 0)
			{
				CString Tmp = DllName[j];
				DllName[j] = DllName[i];
				DllName[i] = Tmp;

				Tmp = DllPath[j];
				DllPath[j] = DllPath[i];
				DllPath[i] = Tmp;
			}
		}
	}

	for(i=0;i<numDlls;i++)
	{
		MSData TmpData;

		CString tmp = theDlg->Directory + DllPath[i].Mid(ScriptDir.GetLength());
		if(PathFileExists(tmp.GetBuffer()))
		{
			TmpData.MethodType = 2;
			TmpData.FileToCopy = DllPath[i];
			TmpData.FileToModify = theDlg->Directory + TmpData.FileToCopy.Mid(ScriptDir.GetLength());
			TmpData.ScanFile = false;
			Data.Add(TmpData);
		}
		else
		{
			TmpData.MethodType = 2;
			TmpData.FileToCopy = DllPath[i];
			TmpData.FileToModify = theDlg->Directory + "\\EXE\\" + DllName[i];
			TmpData.ScanFile = false;
			Data.Add(TmpData);

			TmpData.MethodType = 0;
			TmpData.FileToModify = theDlg->Directory + "\\EXE\\freelancer.ini";
			MyCStringArray MSA;
			MSA.Add("[Resources]");
			TmpData.Section.Add(MSA);
			CString tmp = "DLL = " + DllName[i] + " ;added by FLMM. DO NOT EDIT";
			MSA.RemoveAll();
			MSA.Add(tmp);
			TmpData.Source.Add(MSA);
			Data.InsertAt(0,TmpData);
		}
	}

	return true;
}
void CModScript::CheckForSkips(bool Reset)
{
	if(Reset)
	{
		for(int i=0;i<ModOption.GetCount();i++)
			ModOption[i].selectedItem = ModOption[i].Item[0].Id;
	}

	for(int i=0;i<Data.GetCount();i++)
	{
		bool found = false;
		for(int j=0;j<Data[i].OptionArray.GetCount();j++)
		{
			for(int k=0;k<ModOption.GetCount();k++)
			{
				if(Data[i].OptionArray[j].OptionId == ModOption[k].Id)
				{
					if(Data[i].OptionArray[j].ItemId == ModOption[k].selectedItem)
					{
						found = true;
						break;
					}
				}
			}
			if(found)
				break;
		}
		if(!found && Data[i].OptionArray.GetCount() > 0)
			Data[i].Skip = true;
		else
			Data[i].Skip = false;
	}
}

CString CModScript::StripComments(CString &line, bool makeNew)
{
	int index = line.Find(";");
	if(index >= 0)
	{
		if(makeNew)
			return line.Left(index);
		else
			line = line.Left(index);
	}
		
	return line;
}

void CModScript::StripComments(CStringArray &array)
{
	for(int i=0;i<array.GetCount();i++)
		StripComments(array[i]);
}

bool CModScript::ParseResources(CString &line, StringResourceDll &ResDLL, CString &errMsg)
{
	CString macro;
	CString type;
	CString resource;
	bool bString;

	errMsg = "";
	while(true)
	{
		int Loc1 = line.Find("RES(");
		if(Loc1 < 0 || line.GetLength() < 7)
			break;

		int Loc0 = ReverseFind(line, "RES(");

		Loc1 = ReverseFind(line, "GENERATESTRRES");
		if(Loc1 >= 0 && Loc1 + 11 == Loc0)
		{
			macro = "GENERATESTRRES";
			type = "string";
			resource = "stringdata";
			bString = true;
		}
		else
		{
			Loc1 = ReverseFind(line, "GENERATEXMLRES");
			if(Loc1 >= 0 && Loc1 + 11 == Loc0)
			{
				macro = "GENERATEXMLRES";
				type = "XML";
				resource = "xmldata";
				bString = false;
			}
			else
				break;
		}

		int Loc2 = line.ReverseFind(')');
		if(Loc2 <= 0 || Loc2 <= Loc1)
		{
			errMsg = macro + ": unable to find ')' in '" + line + "'";
			break;
		}

		int Loc3 = ReverseFind(line, ",", Loc1);
		if(Loc3 < 0)
		{
			Loc3 = line.Find('=');
			if(Loc3 < 0)
			{
				errMsg = macro + ": unable to find a , or = before '" + line + "'";
				break;
			}
		}

		CString Text = line.Mid(Loc1+15,Loc2-Loc1-15);
		if(Text.Left(1) == "\"" && Text.Right(1) == "\"")
			Text = Text.Mid(1,Text.GetLength()-2);
		else
		{
			bool found = false;
			for(int k=0;k<ResourceData.GetCount();k++)
			{
				if(ResourceData[k].name.CompareNoCase(Text) == 0 && (bString == ResourceData[k].isString))
				{
					found = true;
					break;
				}
			}
			if(!found)
			{
				errMsg = "unable to find a " + resource + " tag with name \"" + Text + "\"";
				break;
			}

			Text = ResourceData[k].resourceData;
		}

		int ID;
		if(bString)
			ID = ResDLL.AddStringResource(Text);
		else
			ID = ResDLL.AddXMLResource(Text);

		if(ID > 0)
			line.FormatMessage(line.Left(Loc3+1) + " %1!d!" + line.Mid(Loc2+1),ID);
		else
		{
			errMsg = "unable to convert " + type + " resource string to id";
			break;
		}
	}

	if(errMsg.GetLength() > 0)
		return false;
	else
		return true;
}

int CModScript::ReverseFind(CString str, CString searchStr, int iStart)
{
	if(iStart < 0)
		iStart = 0;
	else
		iStart = str.GetLength() - 1 - iStart;

	int loc = str.MakeReverse().Find(searchStr.MakeReverse(), iStart);
	if(loc < 0)
		return loc;
	else
		return (str.GetLength() - 1) - (loc + searchStr.GetLength() - 1);
}

CString CModScript::ConvertSlashes(CString data)
{
	data.Replace('/','\\');
	return data;
}

CMapStringToString* CModScript::MakeMapFromStringArray(CStringArray& array, int iStart)
{
	if(array.GetCount() - iStart <= 0)
		return NULL;

	CMapStringToString* map = new CMapStringToString(array.GetCount() - iStart);
	
	for(int i=iStart;i<array.GetCount();i++)
	{
		int loc1 = array[i].Find('=',1);
		if(loc1 <= 0 || array[i].GetLength() - loc1 < 2)
		{
			delete map;
			return NULL;
		}

		CString tmp1 = array[i].Left(loc1).Trim();
		CString tmp2 = array[i].Mid(loc1+1).Trim();
		if(tmp1.GetLength() > 0 && tmp2.GetLength() > 0)
		{
			// If the key already exists, add spaces to the end until it's unique
			CString key = tmp1, tmp;
			while(map->Lookup(key, tmp))
				key += " ";
			map->SetAt(key, tmp2);
		}
	}

	return map->GetCount() > 0 ? map : NULL;
}

bool CModScript::GetValue(const CString &key, CString &value, const CStringArray &buffer, const int iStart)
{
	value = "";
	for(int i=iStart;i<buffer.GetCount();i++)
	{
		if(buffer[i].Left(1) == "[")
			break;

		if(buffer[i].Left(key.GetLength()).CompareNoCase(key) == 0)
		{
			int loc1 = buffer[i].Find("=");
			if(loc1 > 0 && buffer[i].GetLength() - loc1 > 1)
			{
				value = buffer[i].Mid(loc1+1).Trim();
				break;
			}
		}
	}

	return value.GetLength() > 0;
}

void CModScript::SetValue(const CString &key, const CString &value, CStringArray &buffer, const int iStart, bool bAppending)
{
	int lastKey = iStart-1;
	bool bRemoving = false;
	for(int i=iStart;i<=buffer.GetCount();i++)
	{
		if(i == buffer.GetCount() || buffer[i].Left(1) == "[")
		{
			if(!bRemoving)
				buffer.InsertAt(lastKey + 1, key + " = " + value);
			break;
		}

		if(!bAppending && buffer[i].Left(key.GetLength()).CompareNoCase(key) == 0)
		{
			if(bRemoving)
			{
				buffer.RemoveAt(i);
				i--;
				continue;
			}
			else
			{
				buffer[i] = key + " = " + value;
				bRemoving = true;
			}
		}
		else if(buffer[i].GetLength() > 0)
			lastKey = i;
	}
}

bool CModScript::AddFileToModify(MSData &data, CString relativeFilePath)
{
	if(relativeFilePath.CompareNoCase("restart.fl") == 0)
	{
		data.FileToModify = theDlg->GetSavedGameDir() + "\\restart.fl";
		data.subType = MSData::SubType::Restart;
		bModifiesRestart = true;
	}
	else
	{
		if(relativeFilePath.Right(8).CompareNoCase(".flmmbak") == 0)
		{
			CString message = "mods are not allowed to contain files that end in .flmmbak. Problem file: '" + relativeFilePath + "'";
			if(Header.Version >= 1.4)
				LOGERROR(message);
			else
			{
				theDlg->Log("Warning: " + message);
				return true;
			}
		}

		data.FileToModify = theDlg->Directory + "\\" + relativeFilePath;
		if(relativeFilePath.Left(11).CompareNoCase("data\\cache\\") == 0)
		{
			if(relativeFilePath.Left(12 + ScriptDirTitle.GetLength()).CompareNoCase("data\\cache\\" + ScriptDirTitle + "\\") == 0)
				data.subType = MSData::SubType::Cache;
			else
				LOGERROR("cache files must be stored in data\\cache\\" + ScriptDirTitle + "\\");
		}
	}

	return true;
}