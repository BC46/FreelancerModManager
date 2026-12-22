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
#include "xmlparser.h"
#include "FLModManager.h"
#include "FLModManagerDlg.h"

CString Error2 = "Parsing error on line ";

#define LOGERROR(x) Error2.FormatMessage("Parsing error on line %1!d!: ",i+1); error=true; return theDlg->Log(Error2 + x + " (in '" + CurFile.Mid(theApp.AppDir.GetLength()+1) + "')");

CXMLParser::CXMLParser(void)
{
	error = false;
}

CXMLParser::~CXMLParser(void)
{
	for(int i=0;i<numTags;i++)
	{
		DeleteSubTags(Tag[i]);
		delete Tag[i];
	}
}

void CXMLParser::DeleteSubTags(XMLTag *CurTag)
{
	for(int i=0;i<CurTag->numSubTags;i++)
	{
		DeleteSubTags(CurTag->SubTag[i]);
		delete CurTag->SubTag[i];
	}
}

bool CXMLParser::Load(CString FileName)
{
	CStdioFile myFile;
	CFileException fileException;
	CStringArray Contents;
	CString buffer;
	error = false;

	CurLine = 0;
	Depth = 0;
	numTags = 0;
	OnSupportFiles = false;
	for(int i=0;i<20;i++)
		Tag[i] = NULL;

	if(FileName.GetLength() <= 0)
	{
		theDlg->Log("Invalid filename");
		return false;
	}

	if ( !myFile.Open( FileName,CFile::modeRead | CFile::shareDenyNone, &fileException ) )
	{
		char buf[300];
		sprintf(buf, "Can't open file %s, error = %u\n", FileName, fileException.m_cause );
		theDlg->Log(buf,true);
		return false;
	}
	CurFile = FileName;

	while(myFile.ReadString(buffer))
	{
		buffer.Trim();
		Contents.Add(buffer);
	}
	myFile.Close();

	if(!TrimComments(Contents))
		return false;
	
	while(ReadTag(Contents) == true);
	if(error)
		return false;
	Contents.RemoveAll();


	OnSupportFiles = true;
	Depth = 0;
	curTagNum = 0;
	CurLine = 0;
	CFileFind finder;
	BOOL bWorking = finder.FindFile("*.*");
	while (bWorking)
	{
		bWorking = finder.FindNextFile();

		// skip . and .. files; otherwise, we'd
		// recur infinitely!
		if (finder.IsDots())
			continue;

		// if it's a directory, skip it too
		if (finder.IsDirectory())
			continue;

		if(finder.GetFileName().Right(4).CompareNoCase(".xml") == 0 && finder.GetFilePath().CompareNoCase(FileName) != 0)
		{
			if (!myFile.Open( finder.GetFilePath(),CFile::modeRead | CFile::shareDenyNone, &fileException ) )
			{
				char buf[300];
				sprintf(buf, "Can't open file %s, error = %u\n", finder.GetFilePath(), fileException.m_cause );
				theDlg->Log(buf,true);
				return false;
			}
			
			//skip update.xml
			if(finder.GetFileName().CompareNoCase("update.xml") == 0)
				continue;

			CurFile = finder.GetFilePath();

			while(myFile.ReadString(buffer))
			{
				buffer.Trim();
				Contents.Add(buffer);
			}
			myFile.Close();

			if(!TrimComments(Contents))
				return false;

			while(ReadTag(Contents) == true);
			Contents.RemoveAll();

			Depth = 0;
			curTagNum = 0;
			CurLine = 0;
		}
	}
	finder.Close();

	return true;
}

bool CXMLParser::ReadTag(CStringArray& Contents)
{
	XMLTag *CurTag = NULL;
	int EndLoc = -1;
	bool ReadingData = false;
	bool skipTags = false;
	bool insideCDATA = false;

	for(int i=CurLine;i<Contents.GetCount();i++)
	{
		if(Contents[i].Compare("<null/>") == 0)
			continue;

		if(CurTag && (CurTag->TagName.CompareNoCase("stringdata") == 0 || CurTag->TagName.CompareNoCase("xmldata") == 0))
		{
			if(Contents[i].CompareNoCase("</" + CurTag->TagName + ">") == 0)
				skipTags = false;
			else
				skipTags = true;
		}
		if(Contents[i].CompareNoCase("<![CDATA[") == 0)
			insideCDATA = true;
		else if(insideCDATA && Contents[i].CompareNoCase("]]>") == 0)
			insideCDATA = false;

		if(!insideCDATA && !skipTags && Contents[i].Left(2) == "</")
		{
			EndLoc = Contents[i].Find(">");
			if(EndLoc > 0)
			{
				if(!CurTag)
				{
					LOGERROR("</" + Contents[i].Mid(2,EndLoc-2) + "> found, but no <" + Contents[i].Mid(2,EndLoc-2) + "> found before it!");
				}
				else if(CurTag->TagName.CompareNoCase(Contents[i].Mid(2,EndLoc-2)) == 0)
				{
					ReadingData = false;
					CurTag = NULL;
					CurLine = i+1;
					return true;
				}
				else
				{
					CString tagName = Contents[i].Mid(2,EndLoc-2);
					LOGERROR("found a </" + tagName + "> with no preceding <" + tagName + ">, while inside the " + CurTag->TagName + " element");
				}
			}
		}
		else if(!insideCDATA && !skipTags && Contents[i].Left(1) == "<")
		{
			if(ReadingData)
			{
				Depth++;
				CurLine = i;
				if(ReadTag(Contents))
				{
					i = CurLine-1;
					Depth--;
					continue;
				}
				else
					return false;
			}

			CurTag = CreateTag();
			int EndLoc2 = 0;
			EndLoc = 0;
			bool First = true;

			while(true)
			{
				EndLoc = Contents[i].Find(" ",EndLoc);
				if(EndLoc > 0)
				{
					if(First)
					{
						CurTag->TagName = Contents[i].Mid(1,EndLoc-1);
						if(CurTag->TagName.GetLength() <= 0)
						{
							LOGERROR("unable to find tag name");
						}
						First = false;
					}
					EndLoc2 = Contents[i].Find("=\"",EndLoc);
					if(EndLoc2 > 0)
					{
						CurTag->SubTag[CurTag->numSubTags] = new XMLTag;
						CurTag->SubTag[CurTag->numSubTags]->numSubTags = 0;
						CurTag->SubTag[CurTag->numSubTags]->curTagNum = 0;
						CurTag->SubTag[CurTag->numSubTags]->Found = false;
						CurTag->SubTag[CurTag->numSubTags]->TagName = Contents[i].Mid(EndLoc+1,EndLoc2-(EndLoc+1));
						if(CurTag->SubTag[CurTag->numSubTags]->TagName.GetLength() <= 0)
						{
							LOGERROR("unable to find subtag name");
						}
					}
					else
						break;

					EndLoc2 += 2;
					EndLoc = Contents[i].Find("\"",EndLoc2);
					if(EndLoc > 0)
					{
						CurTag->SubTag[CurTag->numSubTags]->TagData.Add(Contents[i].Mid(EndLoc2,EndLoc-EndLoc2));
					}
					else
					{
						LOGERROR("unable to find quotation mark");
					}
					CurTag->numSubTags++;
				}
				else
					break;
			}
			if(CurTag->numSubTags == 0)
			{
				EndLoc = Contents[i].Find(">");
				if(EndLoc > 0)
				{
					CurTag->TagName = Contents[i].Mid(1,EndLoc-1).Trim();
					if(CurTag->TagName.GetLength() <= 0)
					{
						LOGERROR("unable to find tag name");
					}
				}
				else
				{
					LOGERROR("unable to find '>'");
				}
			}

			if(Contents[i].Find("/>") > 0)
			{
				CurTag = NULL;
				CurLine = i+1;
				return true;
			}
			else
				ReadingData = true;
		}
		else if(ReadingData)
		{
			Contents[i].Trim();
			CurTag->TagData.Add(Contents[i]);
		}
	}

	return false;
}

bool CXMLParser::FindTag(CString TagName, bool GoDown)
{
	XMLTag *CurTag = NULL;
	XMLTag *LastTag = NULL;

	for(int i=0;i<(Depth);i++)
	{
		if(i==0)
		{
			CurTag = Tag[curTagNum];
		}
		else
		{
			LastTag = CurTag;
			CurTag = LastTag->SubTag[LastTag->curTagNum];
		}
	}
	if(GoDown)
		Depth++;
	if(CurTag == NULL)
	{
		for(i=0;i<numTags;i++)
		{
			if(!Tag[i]->Found && Tag[i]->TagName.CompareNoCase(TagName) == 0)
			{
				curTagNum = i;
				Tag[i]->Found = true;
				return true;
			}
		}
	}
	else
	{
		for(i=0;i<CurTag->numSubTags;i++)
		{
			if(!CurTag->SubTag[i]->Found && CurTag->SubTag[i]->TagName.CompareNoCase(TagName) == 0)
			{
				CurTag->curTagNum = i;
				CurTag->SubTag[i]->Found = true;
				return true;
			}
		}
	}
	if(GoDown)
		Depth--;
	return false;
}

CString CXMLParser::GetTagDataString(void)
{
	XMLTag *CurTag = NULL;
	XMLTag *LastTag = NULL;
	CStringArray *DataArray = new CStringArray();
	CString Data;

	for(int i=0;i<(Depth+1);i++)
	{
		if(i==0)
		{
			CurTag = Tag[curTagNum];
		}
		else
		{
			LastTag = CurTag;
			CurTag = LastTag->SubTag[LastTag->curTagNum];
		}
	}
	DataArray->Copy(CurTag->TagData);

	for(i=0;i<DataArray->GetCount();i++)
		Data += DataArray->GetAt(i);

	delete DataArray;
	return Data;
}

CStringArray* CXMLParser::GetTagDataArray(void)
{
	XMLTag *CurTag = NULL;
	XMLTag *LastTag = NULL;
	CStringArray *DataArray = new CStringArray();

	for(int i=0;i<(Depth+1);i++)
	{
		if(i==0)
		{
			CurTag = Tag[curTagNum];
		}
		else
		{
			LastTag = CurTag;
			CurTag = LastTag->SubTag[LastTag->curTagNum];
		}
	}
	DataArray->Copy(CurTag->TagData);

	return DataArray;
}

bool CXMLParser::GoUp(void)
{
	Depth--;
	return true;
}

bool CXMLParser::GoDown(void)
{
	Depth++;
	return true;
}

XMLTag* CXMLParser::CreateTag(void)
{
	XMLTag *CurTag = NULL;
	XMLTag *LastTag = NULL;

	if(OnSupportFiles && Depth == 0)
	{
		return Tag[0];
	}

	for(int i=0;i<(Depth+1);i++)
	{
		if(i==0)
		{
			if(i==Depth && Tag[numTags] == NULL)
			{
				Tag[numTags] = new XMLTag;
				numTags++;
			}
			CurTag = Tag[numTags-1];
		}
		else
		{
			LastTag = CurTag;
			if(i==Depth)
			{
				if(LastTag->SubTag[CurTag->numSubTags] == NULL)
				{
					LastTag->SubTag[LastTag->numSubTags] = new XMLTag;
					CurTag = LastTag->SubTag[LastTag->numSubTags];
					LastTag->numSubTags++;
				}
			}
			CurTag = LastTag->SubTag[LastTag->numSubTags-1];
		}
	}

	if(Depth == 0)
	{
	}

	CurTag->numSubTags = 0;
	CurTag->curTagNum = 0;
	CurTag->Found = false;
	for(i=0;i<MAX_NUM_SUBTAGS;i++)
		CurTag->SubTag[i] = NULL;

	return CurTag;
}

bool CXMLParser::TrimComments(CStringArray& Contents)
{
	int i=0;
	int CommentLoc = -1;
	int StartLoc = -1;
	int EndCommentLoc = -1;
	int CurLoc = 0;
	bool insideCDATA = false;
	while(i<Contents.GetCount())
	{
		if(Contents[i].CompareNoCase("<![CDATA[") == 0)
			insideCDATA = true;
		else if(insideCDATA && Contents[i].CompareNoCase("]]>") == 0)
			insideCDATA = false;

		if(!insideCDATA && StartLoc >= 0)
		{
			EndCommentLoc = Contents[i].Find("-->", CurLoc);
			if(EndCommentLoc >= 0)
			{
				Contents[StartLoc] = Contents[StartLoc].Left(CommentLoc) + Contents[i].Mid(EndCommentLoc+3);
				if(i-StartLoc > 1)
				{
					for(int j=StartLoc+1;j<i+1;j++)
						Contents.SetAt(j,"<null/>");
					//Contents.RemoveAt(StartLoc+1,i-StartLoc);
				}
				else if(StartLoc != i)
					Contents.SetAt(i,"<null/>");
				Contents[StartLoc].Trim();
				if(Contents[StartLoc].GetLength() <= 0)
					Contents.SetAt(StartLoc,"<null/>");
				StartLoc = -1;
				continue;
			}
		}
		else if(!insideCDATA)
		{
			CommentLoc = Contents[i].Find("<!--",CurLoc);
			if(CommentLoc >= 0)
			{
				StartLoc = i;
				CurLoc = CommentLoc+4;
				continue;
			}
		}
		CurLoc = 0;
		i++;
	}
	if(StartLoc >= 0)
	{
		LOGERROR("'<!--' without '-->'!");
	}

	return true;
}
