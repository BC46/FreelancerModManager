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
#include "xmlparser.h"
#include "FLModManager.h"
#include "FLModManagerDlg.h"

extern CString Error;

#define LOGERROR(x) \
	do {\
		error=true;\
		return theDlg->Logf(Error + "%s:%d: %s", CurFile, i+1, x);\
	} while (0)

CXMLParser::CXMLParser(void)
{
	error = false;
	FoundTag = NULL;
}

CXMLParser::~CXMLParser(void)
{
	for (int i=0;i<Tag.GetCount();i++)
	{
		DeleteSubTags((XMLTag*)Tag[i]);
		delete (XMLTag*)Tag[i];
	}
}

void CXMLParser::DeleteSubTags(XMLTag *CurTag)
{
	for (int i=0;i<CurTag->SubTag.GetCount();i++)
	{
		DeleteSubTags((XMLTag*)CurTag->SubTag[i]);
		delete (XMLTag*)CurTag->SubTag[i];
	}
}

bool CXMLParser::Load(CString FileName)
{
	CStringArray Contents;
	CString buffer;
	error = false;

	CurLine = 0;
	Depth = 0;
	OnSupportFiles = false;
	Tag.RemoveAll();

	if (FileName.IsEmpty())
	{
		return theDlg->Log("Invalid filename.");
	}

	if (!CModScript::ReadFile(FileName,Contents,&buffer))
	{
		return theDlg->Log(buffer);
	}
	CurFile = FileName;

	if (!TrimComments(Contents))
		return false;
	
	while (ReadTag(Contents))
		;// do nothing
	if (error)
		return false;

	CStringArray XmlNames;
	CFileFind finder;
	BOOL bWorking = finder.FindFile("*.xml");
	while (bWorking)
	{
		bWorking = finder.FindNextFile();
		
		if (finder.IsDirectory() || finder.IsHidden() ||
			finder.GetFileName().CompareNoCase(FileName) == 0 ||
			finder.GetFileName().CompareNoCase("update.xml") == 0)
			continue;

		XmlNames.Add(finder.GetFileName());
	}
	finder.Close();
	SortStringArray(XmlNames);

	OnSupportFiles = true;
	for (int i = 0; i < XmlNames.GetCount(); i++)
	{
		if (!CModScript::ReadFile(XmlNames[i],Contents,&buffer))
		{
			return theDlg->Log(buffer);
		}
		
		CurFile = XmlNames[i];

		if (!TrimComments(Contents))
			return false;

		Depth = 0;
		CurLine = 0;
		while (ReadTag(Contents))
			;//do nothing
	}

	return true;
}

bool CXMLParser::ReadTag(CStringArray& Contents)
{
	XMLTag *CurTag = NULL;
	int EndLoc, EndLoc2;
	bool ReadingData = false;
	bool skipTags = false;
	bool insideCDATA = false;
	CString closeTag;

	for (int i=CurLine;i<Contents.GetCount();i++)
	{
		if (Contents[i] == "<null/>")
			continue;

		if (skipTags)
		{
			if (Contents[i] == closeTag)
			{
				CurLine = i+1;
				return true;
			}
		}
		if (insideCDATA)
		{
			if (Contents[i] == "]]>")
			{
				insideCDATA = false;
				continue;
			}
		}
		else if (Contents[i] == "<![CDATA[")
		{
			insideCDATA = true;
			continue;
		}

		if (!insideCDATA && !skipTags && Contents[i].Left(2) == "</")
		{
			EndLoc = Contents[i].Find('>');
			if (EndLoc > 0)
			{
				CString tagName = Contents[i].Mid(2,EndLoc-2).MakeLower();
				if (!CurTag || CurTag->TagName != tagName)
				{
					LOGERROR("</" + tagName + "> found, but no <" + tagName + "> found before it!");
				}
				CurLine = i+1;
				return true;
			}
		}
		else if (!insideCDATA && !skipTags && Contents[i][0] == '<')
		{
			if (ReadingData)
			{
				Depth++;
				CurLine = i;
				if (!ReadTag(Contents))
					return false;
				i = CurLine-1;
				Depth--;
				continue;
			}

			CurTag = CreateTag();
			CurTag->FileName = CurFile;
			CurTag->LineNumber = i+1;
			EndLoc = Contents[i].FindOneOf("\t />");
			if (EndLoc <= 1)
				LOGERROR("unable to find tag name");
			CurTag->TagName = Contents[i].Mid(1,EndLoc-1).MakeLower();
			closeTag = "</" + CurTag->TagName + ">";

			if (CurTag->TagName == "stringdata" || CurTag->TagName == "xmldata")
			{
				skipTags = true;
			}

			while (true)
			{
				EndLoc2 = Contents[i].Find("=\"",EndLoc);
				if (EndLoc2 < 0)
					break;
				
				XMLTag* attr = new XMLTag;
				CurTag->SubTag.Add(attr);
				attr->curTagNum = 0;
				attr->Found = false;
				attr->TagName = Contents[i].Mid(EndLoc+1,EndLoc2-(EndLoc+1));
				if (attr->TagName.TrimLeft().IsEmpty())
					LOGERROR("unable to find subtag name");
				attr->TagName.MakeLower();
				if (attr->TagName == "numtimes")
					attr->TagName = "numTimes";
				else if (attr->TagName == "ignoreerrors")
					attr->TagName = "ignoreErrors";
				else if (attr->TagName == "newfile")
					attr->TagName = "newFile";

				EndLoc2 += 2;
				EndLoc = Contents[i].Find('"',EndLoc2);
				if (EndLoc < 0)
					LOGERROR("unable to find quotation mark.");

				attr->TagData.Add(Contents[i].Mid(EndLoc2,EndLoc-EndLoc2));

				int SpcLoc = Contents[i].Find(' ',EndLoc+1);
				int TabLoc = Contents[i].Find('\t',EndLoc+1);
				if (TabLoc >= 0 && TabLoc < SpcLoc)
					SpcLoc = TabLoc;
				if (SpcLoc < 0)
					break;
				EndLoc = SpcLoc;
			}

			if (Contents[i].Find("/>") > 0)
			{
				CurLine = i+1;
				return true;
			}
			if (Contents[i].Right(closeTag.GetLength()).MakeLower() == closeTag)
			{
				EndLoc = Contents[i].Find('>', EndLoc) + 1;
				if (EndLoc == Contents[i].GetLength())
					LOGERROR("tag is not closed.");
				CurTag->TagData.Add(Contents[i].Mid(EndLoc, Contents[i].GetLength()-EndLoc - closeTag.GetLength()).Trim());
				CurLine = i+1;
				return true;
			}
			ReadingData = true;
		}
		else if (ReadingData)
		{
			CString data = Contents[i];
			if (skipTags && data[data.GetLength()-1] != '>' && Contents[i+1][0] != '<')
				data += ' ';
			CurTag->TagData.Add(data);
		}
	}

	return false;
}

bool CXMLParser::FindTag(CString TagName, bool GoDown)
{
	XMLTag *CurTag;

	if (Tag.IsEmpty())
	{
		FoundTag = NULL;
		return false;
	}

	if (Depth == 0)
	{
		for (int i=0;i<Tag.GetCount();i++)
		{
			FoundTag = (XMLTag*)Tag[i];
			if (!FoundTag->Found && FoundTag->TagName == TagName)
			{
				curTagNum = i;
				FoundTag->Found = true;
				if (GoDown)
					Depth++;
				return true;
			}
		}
	}
	else
	{
		CurTag = (XMLTag*)Tag[curTagNum];
		for (int i=1;i<Depth;i++)
		{
			CurTag = (XMLTag*)CurTag->SubTag[CurTag->curTagNum];
		}
		for (int i=0;i<CurTag->SubTag.GetCount();i++)
		{
			FoundTag = (XMLTag*)CurTag->SubTag[i];
			if (!FoundTag->Found && FoundTag->TagName == TagName)
			{
				CurTag->curTagNum = i;
				FoundTag->Found = true;
				if (GoDown)
					Depth++;
				return true;
			}
		}
	}
	FoundTag = NULL;
	return false;
}

CString CXMLParser::GetTagDataString(void)
{
	CStringArray *DataArray = GetTagDataArray();
	CString Data;

	for (int i=0;i<DataArray->GetCount();i++)
		Data += DataArray->GetAt(i);

	delete DataArray;
	return Data;
}

CStringArray* CXMLParser::GetTagDataArray(void)
{
	XMLTag *CurTag;
	CStringArray *DataArray = new CStringArray();

	CurTag = (XMLTag*)Tag[curTagNum];
	for (int i=1;i<(Depth+1);i++)
	{
		CurTag = (XMLTag*)CurTag->SubTag[CurTag->curTagNum];
	}
	DataArray->Copy(CurTag->TagData);

	return DataArray;
}

CString CXMLParser::GetFileName() const
{
	return (FoundTag == NULL) ? "" : FoundTag->FileName;
}

UINT CXMLParser::GetLineNumber() const
{
	return (FoundTag == NULL) ? 0 : FoundTag->LineNumber;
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
	XMLTag *CurTag;

	if (OnSupportFiles && Depth == 0)
	{
		return (XMLTag*)Tag[0];
	}

	if (Depth == 0)
	{
		CurTag = new XMLTag;
		Tag.Add(CurTag);
	}
	else
	{
		CurTag = (XMLTag*)Tag[Tag.GetUpperBound()];
		for (int i=1;i<(Depth+1);i++)
		{
			if (i==Depth)
			{
				CurTag->SubTag.Add(new XMLTag);
			}
			CurTag = (XMLTag*)CurTag->SubTag[CurTag->SubTag.GetUpperBound()];
		}
	}

	CurTag->curTagNum = 0;
	CurTag->Found = false;

	return CurTag;
}

bool CXMLParser::TrimComments(CStringArray& Contents)
{
	int i = 0;
	int CommentLoc = -1;
	int StartLoc = -1;
	int EndCommentLoc = -1;
	int CurLoc = 0;
	bool insideCDATA = false;
	while (i < Contents.GetCount())
	{
		if (StartLoc >= 0)
		{
			EndCommentLoc = Contents[i].Find("-->", CurLoc);
			if (EndCommentLoc >= 0)
			{
				if (StartLoc == i)
				{
					Contents[StartLoc].Delete(CommentLoc, EndCommentLoc+3-CommentLoc);
				}
				else
				{
					Contents[StartLoc].Truncate(CommentLoc);
					for (int j = StartLoc; ++j < i;)
						Contents.SetAt(j,"<null/>");
					Contents[i].Delete(0, EndCommentLoc+3);
					if (Contents[i].Trim().IsEmpty())
						Contents.SetAt(i,"<null/>");
				}
				if (Contents[StartLoc].Trim().IsEmpty())
					Contents.SetAt(StartLoc,"<null/>");
				StartLoc = -1;
				continue;
			}
		}
		else if (insideCDATA)
		{
			if (Contents[i] == "]]>")
				insideCDATA = false;
		}
		else if (Contents[i] == "<![CDATA[")
		{
			insideCDATA = true;
		}
		else
		{
			CommentLoc = Contents[i].Find("<!--",CurLoc);
			if (CommentLoc >= 0)
			{
				StartLoc = i;
				CurLoc = CommentLoc+4;
				continue;
			}
		}
		CurLoc = 0;
		i++;
	}
	if (StartLoc >= 0)
	{
		LOGERROR("'<!--' without '-->'!");
	}

	return true;
}
