#include "stdafx.h"
#include "ItemTooltip.h"
#include "MemScript.h"

nCInfo GInfo;

static int MakeItemIndex(int type,int index)
{
	if(type < 0 || index < 0)
	{
		return -1;
	}

	return (type*512)+index;
}

nCInfo::nCInfo()
{
	this->Init();
}

nCInfo::~nCInfo()
{
}

void nCInfo::Init()
{
	memset(this->m_ToolTipExpansion,0,sizeof(this->m_ToolTipExpansion));
	memset(this->m_ToolTipColors,0,sizeof(this->m_ToolTipColors));
	memset(this->m_ToolTipBorders,0,sizeof(this->m_ToolTipBorders));

	for(int language=0;language < MAX_TOOLTIP_LANGUAGES;language++)
	{
		for(int n=0;n < MAX_TOOLTIP_EXPANSION;n++)
		{
			this->m_ToolTipExpansion[language][n].Index = -1;
		}
	}

	for(int n=0;n < MAX_TOOLTIP_COLORS;n++)
	{
		this->m_ToolTipColors[n].Index = -1;
	}

	for(int n=0;n < MAX_TOOLTIP_BORDERS;n++)
	{
		this->m_ToolTipBorders[n].Index = -1;
	}
}

void nCInfo::LoadExpansion(char* path,int language)
{
	if(language < 0 || language >= MAX_TOOLTIP_LANGUAGES)
	{
		return;
	}

	CMemScript* lpMemScript = new CMemScript;

	if(lpMemScript == 0)
	{
		printf(MEM_SCRIPT_ALLOC_ERROR,path);
		return;
	}

	if(lpMemScript->SetBuffer(path) == 0)
	{
		printf(lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	int count = 0;

	try
	{
		while(count < MAX_TOOLTIP_EXPANSION)
		{
			if(lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			if(strcmp("end",lpMemScript->GetString()) == 0)
			{
				break;
			}

			int startType = lpMemScript->GetNumber();
			int startIndex = lpMemScript->GetAsNumber();
			int endType = lpMemScript->GetAsNumber();
			int endIndex = lpMemScript->GetAsNumber();

			TOOLTIP_EXPANSION_INFO info;
			memset(&info,0,sizeof(info));

			info.Index = count;
			info.StartItem = MakeItemIndex(startType,startIndex);
			info.EndItem = MakeItemIndex(endType,endIndex);
			info.Position = lpMemScript->GetAsNumber();
			info.MinLevel = lpMemScript->GetAsNumber();
			info.MaxLevel = lpMemScript->GetAsNumber();
			info.Skill = lpMemScript->GetAsNumber();
			info.Luck = lpMemScript->GetAsNumber();
			info.MinOption3 = lpMemScript->GetAsNumber();
			info.MaxOption3 = lpMemScript->GetAsNumber();
			info.MinExcellent = lpMemScript->GetAsNumber();
			info.MaxExcellent = lpMemScript->GetAsNumber();
			info.Ancient = lpMemScript->GetAsNumber();
			info.BreakLine = lpMemScript->GetAsNumber();
			info.Color = lpMemScript->GetAsNumber();
			info.Bold = lpMemScript->GetAsNumber();
			strcpy_s(info.Text,lpMemScript->GetAsString());

			if(info.Position >= 0 && info.Position <= 4)
			{
				this->m_ToolTipExpansion[language][count++] = info;
			}
		}
	}
	catch(...)
	{
		printf(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

void nCInfo::LoadColors(char* path)
{
	CMemScript* lpMemScript = new CMemScript;

	if(lpMemScript == 0)
	{
		printf(MEM_SCRIPT_ALLOC_ERROR,path);
		return;
	}

	if(lpMemScript->SetBuffer(path) == 0)
	{
		printf(lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	try
	{
		while(true)
		{
			if(lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			if(strcmp("end",lpMemScript->GetString()) == 0)
			{
				break;
			}

			TOOLTIP_COLOR_INFO info;
			memset(&info,0,sizeof(info));

			info.Index = lpMemScript->GetNumber();
			info.TextR = lpMemScript->GetAsFloatNumber();
			info.TextG = lpMemScript->GetAsFloatNumber();
			info.TextB = lpMemScript->GetAsFloatNumber();
			info.BackgroundR = lpMemScript->GetAsFloatNumber();
			info.BackgroundG = lpMemScript->GetAsFloatNumber();
			info.BackgroundB = lpMemScript->GetAsFloatNumber();
			info.BackgroundA = lpMemScript->GetAsFloatNumber();

			if(info.Index >= 0 && info.Index < MAX_TOOLTIP_COLORS)
			{
				this->m_ToolTipColors[info.Index] = info;
			}
		}
	}
	catch(...)
	{
		printf(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

void nCInfo::LoadBorders(char* path)
{
	CMemScript* lpMemScript = new CMemScript;

	if(lpMemScript == 0)
	{
		printf(MEM_SCRIPT_ALLOC_ERROR,path);
		return;
	}

	if(lpMemScript->SetBuffer(path) == 0)
	{
		printf(lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	int count = 0;

	try
	{
		while(count < MAX_TOOLTIP_BORDERS)
		{
			if(lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			if(strcmp("end",lpMemScript->GetString()) == 0)
			{
				break;
			}

			int startType = lpMemScript->GetNumber();
			int startIndex = lpMemScript->GetAsNumber();
			int endType = lpMemScript->GetAsNumber();
			int endIndex = lpMemScript->GetAsNumber();

			TOOLTIP_BORDER_INFO info;
			memset(&info,0,sizeof(info));

			info.Index = count;
			info.StartItem = MakeItemIndex(startType,startIndex);
			info.EndItem = MakeItemIndex(endType,endIndex);
			info.Red = lpMemScript->GetAsFloatNumber();
			info.Green = lpMemScript->GetAsFloatNumber();
			info.Blue = lpMemScript->GetAsFloatNumber();
			info.Alpha = lpMemScript->GetAsFloatNumber();
			info.MinLevel = lpMemScript->GetAsNumber();
			info.MaxLevel = lpMemScript->GetAsNumber();
			info.Skill = lpMemScript->GetAsNumber();
			info.Luck = lpMemScript->GetAsNumber();
			info.MinOption3 = lpMemScript->GetAsNumber();
			info.MaxOption3 = lpMemScript->GetAsNumber();
			info.MinExcellent = lpMemScript->GetAsNumber();
			info.MaxExcellent = lpMemScript->GetAsNumber();
			info.Ancient = lpMemScript->GetAsNumber();

			this->m_ToolTipBorders[count++] = info;
		}
	}
	catch(...)
	{
		printf(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}
