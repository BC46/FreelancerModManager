bool CModScript::Load(CString SD)
{
	CString ScriptLoc;
	numData = 0;
	Activated = false;
	Header.Author = "";
	Header.Description = "";
	Header.Name = "";
	Header.Version = 0;

	ScriptDir = SD;

	if(ScriptDir.GetLength() <= 0)
	{
		theDlg->MessageBox("Invalid script path");
		return false;
	}
	ScriptLoc = ScriptDir + "\\script.xml";

	if(PathFileExists(ScriptLoc.GetBuffer()))
	{
		ScriptLoc.ReleaseBuffer();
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
				if(Header.Version != (double)1.0)
				{
					char tmp[100];
					sprintf(tmp,"script version is '%f' (supposed to be 1.0)",Header.Version);
					LOGERROR(tmp);
				}
			}
			else
				LOGERROR("tag 'scriptversion' not found in header");
			if(XP.FindTag("name",false))
				Header.Name = XP.GetTagDataString();
			else
				LOGERROR("tag 'name' not found in header");

			if(XP.FindTag("author",false))
				Header.Author = XP.GetTagDataString();
			else
				LOGERROR("tag 'author' not found in header");

			if(XP.FindTag("description",false))
			{
				CStringArray *SA = NULL;
				Header.Description = "";
				SA = XP.GetTagDataArray();
				for(int i=0;i<SA->GetCount();i++)
					Header.Description += SA->GetAt(i) + "\r\n";
				Header.Description = Header.Description.Left(Header.Description.GetLength()-2);
				delete SA;
			}
			else
				LOGERROR("tag 'description' not found in header");
			XP.GoUp();
		}
		while(XP.FindTag("data"))
		{
			for(int i=0;i<50;i++)
				Data[numData].numDest = Data[numData].numSource = 0;

			if(XP.FindTag("file",false))
			{
				Data[numData].FileToModify = theDlg->Directory + "\\" + XP.GetTagDataString();
			}
			else
				LOGERROR("file tag missing from a data tag");
			if(XP.FindTag("method",false))
			{
				CString tmp = XP.GetTagDataString();
				if(tmp == "append" || tmp == "fileappend")
					Data[numData].MethodType = 0;
				else if(tmp == "sectionreplace")
					Data[numData].MethodType = 1;
				else if(tmp == "copyfile")
					Data[numData].MethodType = 2;
				else if(tmp == "sectionappend")
					Data[numData].MethodType = 3;
				else if(tmp == "renamefile")
					Data[numData].MethodType = 4;
				else
					LOGERROR("unknown tag '" + tmp + "'");
			}
			else
				LOGERROR("method tag missing from a data tag");

			CStringArray *SA = NULL;
			if(Data[numData].MethodType == 0)
			{
				if(XP.FindTag("source",false))
				{
					SA = XP.GetTagDataArray();
					Data[numData].Source[0].Copy(*SA);
					delete SA;
					Data[numData].numSource++;
				}
				else
					LOGERROR("source tag missing under an 'append' data tag");
			}
			else if(Data[numData].MethodType == 1)
			{
				if(XP.FindTag("section",false))
				{
					SA = XP.GetTagDataArray();
					Data[numData].Section.Copy(*SA);
					delete SA;
				}
				else
					LOGERROR("section tag missing under a 'sectionreplace' data tag");
				while(XP.FindTag("dest",false))
				{
					SA = XP.GetTagDataArray();
					Data[numData].Dest[Data[numData].numDest].Copy(*SA);
					delete SA;
					Data[numData].numDest++;
				}
				while(XP.FindTag("source",false))
				{
					SA = XP.GetTagDataArray();
					Data[numData].Source[Data[numData].numSource].Copy(*SA);
					delete SA;
					Data[numData].numSource++;
				}
				if(Data[numData].numDest <= 0)
					LOGERROR("no dest tag under a 'sectionreplace' data tag");
				if(Data[numData].numSource <= 0)
					LOGERROR("no source tag under a 'sectionreplace' data tag");

			}
			else if(Data[numData].MethodType == 2)
			{
				if(XP.FindTag("sourcefile",false))
				{
					Data[numData].FileToCopy = ScriptDir + "\\" + XP.GetTagDataString();
				}
				else
					LOGERROR("no sourcefile tag under a 'copyfile' data tag");
			}
			else if(Data[numData].MethodType == 3)
			{
				if(XP.FindTag("section",false))
				{
					SA = XP.GetTagDataArray();
					Data[numData].Section.Copy(*SA);
					delete SA;
				}
				else
					LOGERROR("section tag missing under a 'sectionreplace' data tag");

				while(XP.FindTag("source",false))
				{
					SA = XP.GetTagDataArray();
					Data[numData].Source[Data[numData].numSource].Copy(*SA);
					delete SA;
					Data[numData].numSource++;
				}
				if(Data[numData].numSource <= 0)
					LOGERROR("no source tag under a 'sectionreplace' data tag");
			}
			else if(Data[numData].MethodType == 4)
			{
				if(XP.FindTag("newfilename",false))
				{
					Data[numData].FileToCopy = ScriptDir + "\\" + XP.GetTagDataString();
				}
				else
					LOGERROR("no newfilename tag under a 'renamefile' data tag");
			}

			numData++;
			XP.GoUp();
		}
	}

	if(true)
	{
		char Dir[300];
		GetCurrentDirectory(300,Dir);
		SetCurrentDirectory(ScriptDir.GetBuffer());
		ScriptDir.ReleaseBuffer();
		FindModFiles();
		SetCurrentDirectory(Dir);

		if(Header.Name.GetLength() <= 0)
		{
			int pos = ScriptDir.ReverseFind('\\');
			if(pos)
			{
				Header.Name = ScriptDir.Mid(pos+1);
			}
		}
	}

	if(numData <= 0)
	{
		MessageBox(theDlg->m_hWnd,"This mod is empty; activating would do nothing!","Problem",MB_OK);
		LOGERROR("this mod is empty; activating would do nothing!");
	}

	CIGRegistry myReg;
	myReg.DownLevel("Freelancer Mod Manager",true);
	CString tmp = ScriptDir.Right(ScriptDir.GetLength()-theApp.AppDir.GetLength()-1);
	BOOL tmpBool;
	if(!myReg.ReadBool(tmp,&tmpBool))
	{
		Activated = false;
		myReg.WriteBool(tmp,false);
	}
	else
		Activated = (bool)tmpBool;

	ReadmeLoc = ScriptDir + "\\readme.txt";
	if(!PathFileExists(ReadmeLoc))
		ReadmeLoc = "";

	return true;
}