#include "stdafx.h"
#include "ItemTooltip.h"
#include "MultiLanguage.h"
#include "ZzzInventory.h"
#include "UIControls.h"

nCInfo GInfo;

extern char TextList[60][512];
extern int TextListColor[60];
extern int TextBold[60];

nCInfo::nCInfo()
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

	this->m_CurrentItem = 0;
}

nCInfo::~nCInfo()
{
}

void nCInfo::LoadExpansion(TOOLTIP_EXPANSION_INFO* info,int language)
{
	if(language < 0 || language >= MAX_TOOLTIP_LANGUAGES)
	{
		return;
	}

	memcpy(this->m_ToolTipExpansion[language],info,sizeof(this->m_ToolTipExpansion[language]));
}

void nCInfo::LoadColors(TOOLTIP_COLOR_INFO* info)
{
	memcpy(this->m_ToolTipColors,info,sizeof(this->m_ToolTipColors));
}

void nCInfo::LoadBorders(TOOLTIP_BORDER_INFO* info)
{
	memcpy(this->m_ToolTipBorders,info,sizeof(this->m_ToolTipBorders));
}

int nCInfo::GetLanguage()
{
	CMultiLanguage* language = CMultiLanguage::GetSingletonPtr();

	if(language == 0 || language->GetLanguage() >= MAX_TOOLTIP_LANGUAGES)
	{
		return 0;
	}

	return language->GetLanguage();
}

BOOL nCInfo::MatchItem(ITEM* item,int startItem,int endItem,int minLevel,int maxLevel,int skill,int luck,int minOption3,int maxOption3,int minExcellent,int maxExcellent,int ancient)
{
	if(item == 0)
	{
		return 0;
	}

	if(startItem != -1 && item->Type < startItem)
	{
		return 0;
	}

	if(endItem != -1 && item->Type > endItem)
	{
		return 0;
	}

	int level = (item->Level >> 3) & 15;
	int itemSkill = (item->Level >> 7) & 1;
	int itemLuck = (item->Level >> 2) & 1;
	int option3 = (item->Level & 3) + (((item->Option1 >> 6) & 1) << 2);
	int excellent = item->Option1 & 63;
	int itemAncient = item->ExtOption % 4;

	if(minLevel != -1 && level < minLevel) return 0;
	if(maxLevel != -1 && level > maxLevel) return 0;
	if(skill != -1 && itemSkill != skill) return 0;
	if(luck != -1 && itemLuck != luck) return 0;
	if(minOption3 != -1 && option3 < minOption3) return 0;
	if(maxOption3 != -1 && option3 > maxOption3) return 0;
	if(minExcellent != -1 && excellent < minExcellent) return 0;
	if(maxExcellent != -1 && excellent > maxExcellent) return 0;

	if(ancient != -1)
	{
		if(ancient == 3)
		{
			if(itemAncient != 1 && itemAncient != 2)
			{
				return 0;
			}
		}
		else if(itemAncient != ancient)
		{
			return 0;
		}
	}

	return 1;
}

int nCInfo::Append(int position,ITEM* item,int textNum)
{
	int language = this->GetLanguage();

	for(int n=0;n < MAX_TOOLTIP_EXPANSION && textNum < 60;n++)
	{
		TOOLTIP_EXPANSION_INFO* info = &this->m_ToolTipExpansion[language][n];

		if(info->Index < 0)
		{
			continue;
		}

		if(info->Position != position)
		{
			continue;
		}

		if(this->MatchItem(item,info->StartItem,info->EndItem,info->MinLevel,info->MaxLevel,info->Skill,info->Luck,info->MinOption3,info->MaxOption3,info->MinExcellent,info->MaxExcellent,info->Ancient) == 0)
		{
			continue;
		}

		for(int line=0;line < info->BreakLine && textNum < 60;line++)
		{
			strcpy_s(TextList[textNum],sizeof(TextList[textNum]),"\n");
			TextListColor[textNum] = 0;
			TextBold[textNum++] = 0;
		}

		if(textNum < 60)
		{
			strncpy_s(TextList[textNum],sizeof(TextList[textNum]),info->Text,_TRUNCATE);
			TextListColor[textNum] = info->Color;
			TextBold[textNum] = info->Bold;
			textNum++;
		}
	}

	return textNum;
}

BOOL nCInfo::ApplyColor(int index)
{
	if(index < 0 || index >= MAX_TOOLTIP_COLORS || this->m_ToolTipColors[index].Index != index)
	{
		return 0;
	}

	TOOLTIP_COLOR_INFO* info = &this->m_ToolTipColors[index];

	glColor3f(info->TextR,info->TextG,info->TextB);
	g_pRenderText->SetTextColor((BYTE)(info->TextR*255.0f),(BYTE)(info->TextG*255.0f),(BYTE)(info->TextB*255.0f),255);
	g_pRenderText->SetBgColor((BYTE)(info->BackgroundR*255.0f),(BYTE)(info->BackgroundG*255.0f),(BYTE)(info->BackgroundB*255.0f),(BYTE)(info->BackgroundA*255.0f));

	return 1;
}

void nCInfo::SetCurrentItem(ITEM* item)
{
	this->m_CurrentItem = item;
}

BOOL nCInfo::GetCurrentBorderColor(float* color)
{
	for(int n=0;n < MAX_TOOLTIP_BORDERS;n++)
	{
		TOOLTIP_BORDER_INFO* info = &this->m_ToolTipBorders[n];

		if(info->Index < 0)
		{
			continue;
		}

		if(this->MatchItem(this->m_CurrentItem,info->StartItem,info->EndItem,info->MinLevel,info->MaxLevel,info->Skill,info->Luck,info->MinOption3,info->MaxOption3,info->MinExcellent,info->MaxExcellent,info->Ancient))
		{
			color[0] = info->Red;
			color[1] = info->Green;
			color[2] = info->Blue;
			color[3] = info->Alpha;
			return 1;
		}
	}

	return 0;
}

void nCInfo::RenderSecondary(int sx,int sy,ITEM* item,bool itemTextListBox,bool render3DItem)
{
	char savedText[60][512];
	int savedColor[60];
	int savedBold[60];

	memcpy(savedText,TextList,sizeof(savedText));
	memcpy(savedColor,TextListColor,sizeof(savedColor));
	memcpy(savedBold,TextBold,sizeof(savedBold));

	memset(TextList,0,sizeof(savedText));
	memset(TextListColor,0,sizeof(savedColor));
	memset(TextBold,0,sizeof(savedBold));

	int textNum = this->Append(4,item,0);

	if(textNum > 0)
	{
		int secondaryX = sx + 170;

		if(itemTextListBox)
		{
			RenderTipTextList(secondaryX,sy,textNum,0,RT3_SORT_CENTER,STRP_BOTTOMCENTER,1,render3DItem);
		}
		else
		{
			RenderTipTextList(secondaryX,sy,textNum,0,RT3_SORT_CENTER,STRP_NONE,1,render3DItem);
		}
	}

	memcpy(TextList,savedText,sizeof(savedText));
	memcpy(TextListColor,savedColor,sizeof(savedColor));
	memcpy(TextBold,savedBold,sizeof(savedBold));
}
