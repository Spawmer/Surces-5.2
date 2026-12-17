#pragma once

#include "Protocol.h"
#include "User.h"

#define VISUAL_INVENTORY_RANGE(x) (((x) < VISUAL_INVENTORY_START) ? 0 : ((x) >= VISUAL_INVENTORY_END) ? 0 : 1)

struct VISUAL_ITEM_STRENGTH_INFO
{
	int Index;
	int ItemIndex;
	int Defense;
	int DefensePvP;
	int BlockSuccess;
	int BlockSuccessPvP;
	int AddLife;
	int AddMana;
	int MinDmgLeft;
	int MaxDmgLeft;
	int MinDmgRight;
	int MaxDmgRight;
	int MagicMinDmg;
	int MagicMaxDmg;
	int AttackSpeed;
	int MagicSpeed;
};

struct PMSG_VISUAL_INVENTORY_CONFIG_SEND
{
	PSBMSG_HEAD header; // C1:F3:F8
	BYTE Enabled;
	BYTE ShowOriginalDescription;
};

class CVisualInventory
{
public:
	CVisualInventory();
	virtual ~CVisualInventory();

	void Init();
	void Load(char* path);
	void ApplyAttributes(LPOBJ lpObj);
	void MakePreviewItems(LPOBJ lpObj, CItem* items[VISUAL_INVENTORY_SLOT_COUNT]);
	bool MoveItem(LPOBJ lpObj, BYTE sourceSlot, BYTE targetSlot);
	bool RemoveDuplicatedVisualItems(LPOBJ lpObj);
	bool IsEnabled() const;
	bool IsVisualSlot(int slot) const;
	void GCConfigSend(int aIndex);

private:
	bool IsItemAllowedInSlot(LPOBJ lpObj, CItem* lpItem, int visualSlot) const;
	VISUAL_ITEM_STRENGTH_INFO* GetStrengthInfo(int itemIndex);

public:
	int m_Enabled;
	int m_AddStrength;
	int m_ShowOriginalDescription;
	std::map<int, VISUAL_ITEM_STRENGTH_INFO> m_StrengthInfo;
};

extern CVisualInventory gVisualInventory;
