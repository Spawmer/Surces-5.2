// CustomItem.h: interface for the CCustomItem class.
//
//////////////////////////////////////////////////////////////////////

#pragma once



struct CUSTOM_ITEM_INFO
{
	int Index;
	int ItemIndex;
	float ColorR;
	float ColorG;
	float ColorB;
	int Folder;
	int GroundColor;
	char ModelName[32];
};

class CCustomItem
{
public:
	CCustomItem();
	virtual ~CCustomItem();
	void Load(CUSTOM_ITEM_INFO* info);
	CUSTOM_ITEM_INFO* GetInfoByItem(int ItemIndex);
	BOOL GetCustomItemColor(int ItemIndex,float* ItemColor);
	BOOL GetGroundItemColor(int ItemIndex,float* ItemColor);
	int IsCustomItem(int ItemIndex);

public:
	std::map<int, CUSTOM_ITEM_INFO> m_CustomItemInfo;
};

extern CCustomItem gCustomItem;
