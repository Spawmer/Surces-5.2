#pragma once

#define MAX_TOOLTIP_EXPANSION 1000
#define MAX_TOOLTIP_COLORS 1000
#define MAX_TOOLTIP_BORDERS 1000
#define MAX_TOOLTIP_LANGUAGES 3

struct TOOLTIP_EXPANSION_INFO
{
	int Index;
	int StartItem;
	int EndItem;
	int Position;
	int MinLevel;
	int MaxLevel;
	int Skill;
	int Luck;
	int MinOption3;
	int MaxOption3;
	int MinExcellent;
	int MaxExcellent;
	int Ancient;
	int BreakLine;
	int Color;
	int Bold;
	char Text[256];
};

struct TOOLTIP_COLOR_INFO
{
	int Index;
	float TextR;
	float TextG;
	float TextB;
	float BackgroundR;
	float BackgroundG;
	float BackgroundB;
	float BackgroundA;
};

struct TOOLTIP_BORDER_INFO
{
	int Index;
	int StartItem;
	int EndItem;
	float Red;
	float Green;
	float Blue;
	float Alpha;
	int MinLevel;
	int MaxLevel;
	int Skill;
	int Luck;
	int MinOption3;
	int MaxOption3;
	int MinExcellent;
	int MaxExcellent;
	int Ancient;
};

class nCInfo
{
public:
	nCInfo();
	virtual ~nCInfo();
	void LoadExpansion(TOOLTIP_EXPANSION_INFO* info,int language);
	void LoadColors(TOOLTIP_COLOR_INFO* info);
	void LoadBorders(TOOLTIP_BORDER_INFO* info);
	int Append(int position,ITEM* item,int textNum);
	BOOL ApplyColor(int index);
	void SetCurrentItem(ITEM* item);
	BOOL GetCurrentBorderColor(float* color);
	void RenderSecondary(int sx,int sy,ITEM* item,bool itemTextListBox,bool render3DItem);
private:
	BOOL MatchItem(ITEM* item,int startItem,int endItem,int minLevel,int maxLevel,int skill,int luck,int minOption3,int maxOption3,int minExcellent,int maxExcellent,int ancient);
	int GetLanguage();
public:
	TOOLTIP_EXPANSION_INFO m_ToolTipExpansion[MAX_TOOLTIP_LANGUAGES][MAX_TOOLTIP_EXPANSION];
	TOOLTIP_COLOR_INFO m_ToolTipColors[MAX_TOOLTIP_COLORS];
	TOOLTIP_BORDER_INFO m_ToolTipBorders[MAX_TOOLTIP_BORDERS];
	ITEM* m_CurrentItem;
};

extern nCInfo GInfo;
