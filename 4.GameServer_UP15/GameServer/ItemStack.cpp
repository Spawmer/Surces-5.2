// ItemStack.cpp: implementation of the CItemStack class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ItemStack.h"
#include "ItemManager.h"
#include "MemScript.h"
#include "Util.h"

CItemStack gItemStack;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CItemStack::CItemStack() // OK
{
	this->m_ItemStackInfo.clear();
}

CItemStack::~CItemStack() // OK
{

}

void CItemStack::Load(char* path) // OK
{
	CMemScript* lpMemScript = new CMemScript;

	if(lpMemScript == 0)
	{
		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR,path);
		return;
	}

	if(lpMemScript->SetBuffer(path) == 0)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	this->m_ItemStackInfo.clear();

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

			ITEM_STACK_INFO info;

			info.Index = lpMemScript->GetNumber();

			info.Level = lpMemScript->GetAsNumber();

			info.MaxStack = lpMemScript->GetAsNumber();

			info.CreateItemIndex = lpMemScript->GetAsNumber();

			this->m_ItemStackInfo.insert(std::pair<std::pair<int,int>,ITEM_STACK_INFO>(std::make_pair(info.Index,info.Level),info));
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

int CItemStack::GetItemMaxStack(int index,int level) // OK
{
	// Boxes of Kundun use durability as a normal item attribute.
	// They must follow a one-box/one-event-bag flow.
	if(index == GET_ITEM(14,11) && level >= 8 && level <= 12)
	{
		return 0;
	}

	std::map<std::pair<int,int>,ITEM_STACK_INFO>::iterator it = this->m_ItemStackInfo.find(std::make_pair(index,level));

	if(it == this->m_ItemStackInfo.end())
	{
		it = this->m_ItemStackInfo.find(std::make_pair(index,-1));
	}

	if(it != this->m_ItemStackInfo.end())
	{
		return it->second.MaxStack;
	}

	return 0;
}

int CItemStack::GetCreateItemIndex(int index,int level) // OK
{
	std::map<std::pair<int,int>,ITEM_STACK_INFO>::iterator it = this->m_ItemStackInfo.find(std::make_pair(index,level));

	if(it == this->m_ItemStackInfo.end())
	{
		it = this->m_ItemStackInfo.find(std::make_pair(index,-1));
	}

	if(it != this->m_ItemStackInfo.end())
	{
		return it->second.CreateItemIndex;
	}

	return -1;
}
