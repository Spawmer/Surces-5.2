// CustomItem.cpp: implementation of the CCustomItem class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CustomItem.h"
#include "CustomWing.h"
#include "CustomGloves.h"
#include "CustomBow.h"
#include "CustomRingPen.h"


CCustomItem gCustomItem;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCustomItem::CCustomItem() // OK
{
	this->m_CustomItemInfo.clear();
	//this->Init();
}

CCustomItem::~CCustomItem() // OK
{

}

void CCustomItem::Load(CUSTOM_ITEM_INFO* info) // OK
{
	this->m_CustomItemInfo.clear();

	for(int n=0;n < MAX_CUSTOM_ITEM;n++)
	{
		if(info[n].Index < 0 || info[n].Index >= MAX_CUSTOM_ITEM)
		{
			continue;
		}
		this->m_CustomItemInfo[info[n].ItemIndex] = info[n];
	}
}

int CCustomItem::IsCustomItem(int ItemIndex)
{
	std::map<int,CUSTOM_ITEM_INFO>::iterator it = this->m_CustomItemInfo.find(ItemIndex);

	if(it != this->m_CustomItemInfo.end())
	{
		return 1;
	}

	return 0;
}

CUSTOM_ITEM_INFO* CCustomItem::GetInfoByItem(int ItemIndex) // OK
{
	std::map<int,CUSTOM_ITEM_INFO>::iterator it = this->m_CustomItemInfo.find(ItemIndex);

	if(it != this->m_CustomItemInfo.end())
	{
		return &it->second;
	}
	return 0;
}

BOOL CCustomItem::GetCustomItemColor(int ItemIndex,float* ItemColor) // OK
{
	std::map<int,CUSTOM_ITEM_INFO>::iterator it1 = this->m_CustomItemInfo.find(ItemIndex);
	
	std::map<int,CUSTOM_BOW_INFO>::iterator it2 = gCustomBow.m_CustomBowInfo.find(ItemIndex);

	std::map<int, CUSTOM_RING_INFO>::iterator it3 = gCustomRingPen.m_CustomRingPenInfo.find(ItemIndex);

	if(it1 != this->m_CustomItemInfo.end())
	{
		ItemColor[0] = it1->second.ColorR;
		ItemColor[1] = it1->second.ColorG;
		ItemColor[2] = it1->second.ColorB;
		return 1;
	}
	else if(it2 != gCustomBow.m_CustomBowInfo.end())
	{
		ItemColor[0] = (float)(it2->second.ColorR/255.0f);
		ItemColor[1] = (float)(it2->second.ColorG/255.0f);
		ItemColor[2] = (float)(it2->second.ColorB/255.0f);
		return 1;
	}
	else if (it3 != gCustomRingPen.m_CustomRingPenInfo.end())
	{
		ItemColor[0] = (float)(it3->second.ColorR / 255.0f);
		ItemColor[1] = (float)(it3->second.ColorG / 255.0f);
		ItemColor[2] = (float)(it3->second.ColorB / 255.0f);
		return 1;
	}
	else
	{
		for(std::map<int, CUSTOM_RF_GLOVES>::iterator it = gCustomBattleGloves.m_CustomGlovesInfo.begin(); it != gCustomBattleGloves.m_CustomGlovesInfo.end(); it++)
		{
			if(it->second.ItemIndex == ItemIndex)
			{
				ItemColor[0] = (float)(it->second.ColorR/255.0f);
				ItemColor[1] = (float)(it->second.ColorG/255.0f);
				ItemColor[2] = (float)(it->second.ColorB/255.0f);
				return 1;
			}
			else if(it->second.TextureLeftIndex == ItemIndex)
			{
				ItemColor[0] = (float)(it->second.ColorR/255.0f);
				ItemColor[1] = (float)(it->second.ColorG/255.0f);
				ItemColor[2] = (float)(it->second.ColorB/255.0f);
				return 1;
			}
			else if(it->second.TextureRightIndex == ItemIndex)
			{
				ItemColor[0] = (float)(it->second.ColorR/255.0f);
				ItemColor[1] = (float)(it->second.ColorG/255.0f);
				ItemColor[2] = (float)(it->second.ColorB/255.0f);
				return 1;
			}
		}
	}
	return 0;
}

BOOL CCustomItem::GetGroundItemColor(int ItemIndex,float* ItemColor) // OK
{
	std::map<int,CUSTOM_ITEM_INFO>::iterator it = this->m_CustomItemInfo.find(ItemIndex);

	if(it == this->m_CustomItemInfo.end() || it->second.GroundColor < 0)
	{
		return 0;
	}

	switch(it->second.GroundColor)
	{
		case 0:  ItemColor[0]=1.00f; ItemColor[1]=1.00f; ItemColor[2]=1.00f; break;
		case 1:  ItemColor[0]=1.00f; ItemColor[1]=0.80f; ItemColor[2]=0.10f; break;
		case 2:  ItemColor[0]=0.90f; ItemColor[1]=0.42f; ItemColor[2]=0.04f; break;
		case 3:  ItemColor[0]=0.40f; ItemColor[1]=0.40f; ItemColor[2]=0.40f; break;
		case 4:  ItemColor[0]=1.00f; ItemColor[1]=0.20f; ItemColor[2]=0.10f; break;
		case 5:  ItemColor[0]=0.10f; ItemColor[1]=1.00f; ItemColor[2]=0.50f; break;
		case 6:  ItemColor[0]=0.50f; ItemColor[1]=0.70f; ItemColor[2]=1.00f; break;
		case 7:  ItemColor[0]=1.00f; ItemColor[1]=0.10f; ItemColor[2]=1.00f; break;
		case 8:  ItemColor[0]=0.70f; ItemColor[1]=0.40f; ItemColor[2]=1.00f; break;
		case 9:  ItemColor[0]=0.80f; ItemColor[1]=0.50f; ItemColor[2]=0.80f; break;
		case 10: ItemColor[0]=1.00f; ItemColor[1]=0.30f; ItemColor[2]=1.00f; break;
		case 12: ItemColor[0]=0.30f; ItemColor[1]=0.60f; ItemColor[2]=1.00f; break;
		default: return 0;
	}

	return 1;
}
