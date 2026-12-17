// CustomItem.cpp: implementation of the CCustomItem class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CustomItem.h"
#include "MemScript.h"

CCustomItem gCustomItem;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCustomItem::CCustomItem() // OK
{
	this->Init();
}

CCustomItem::~CCustomItem() // OK
{

}

void CCustomItem::Init() // OK
{
	for(int n=0;n < MAX_CUSTOM_ITEM;n++)
	{
		this->m_CustomItemInfo[n].Index = -1;
		this->m_CustomItemInfo[n].ItemIndex = -1;
	}
}

void CCustomItem::Load(char* path) // OK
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

	this->Init();
	int CustomItemIndexCount = 0;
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

			CUSTOM_ITEM_INFO info;

			memset(&info,0,sizeof(info));

			info.Index = CustomItemIndexCount++;

			int ItemType = lpMemScript->GetNumber();

			int ItemIndex = lpMemScript->GetAsNumber();

			info.ItemIndex = (ItemType*512)+ItemIndex;

			info.ColorR = lpMemScript->GetAsFloatNumber();

			info.ColorG = lpMemScript->GetAsFloatNumber();

			info.ColorB = lpMemScript->GetAsFloatNumber();

			info.Folder = lpMemScript->GetAsNumber();

			info.GroundColor = lpMemScript->GetAsNumber();

			strcpy_s(info.ModelName,lpMemScript->GetAsString());

			if(ItemType >= 0 && ItemType <= 15 && ItemIndex >= 0 && ItemIndex <= 511)
			{
				this->SetInfo(info);
			}
		}
	}
	catch(...)
	{
		printf(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

void CCustomItem::SetInfo(CUSTOM_ITEM_INFO info) // OK
{
	if(info.Index < 0 || info.Index >= MAX_CUSTOM_ITEM)
	{
		return;
	}

	if(info.Folder < 0 || info.Folder > 3)
	{
		return;
	}

	this->m_CustomItemInfo[info.Index] = info;
}
