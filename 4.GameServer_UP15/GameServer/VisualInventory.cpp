#include "stdafx.h"
#include "VisualInventory.h"
#include "ItemManager.h"
#include "Log.h"
#include "MemScript.h"
#include "ObjectManager.h"
#include "Util.h"

CVisualInventory gVisualInventory;

CVisualInventory::CVisualInventory()
{
	this->Init();
}

CVisualInventory::~CVisualInventory()
{
}

void CVisualInventory::Init()
{
	this->m_Enabled = 0;
	this->m_AddStrength = 0;
	this->m_ShowOriginalDescription = 0;
	this->m_StrengthInfo.clear();
}

void CVisualInventory::Load(char* path)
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

	this->Init();

	try
	{
		while(true)
		{
			if(lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			int section = lpMemScript->GetNumber();

			while(true)
			{
				if(strcmp("end",lpMemScript->GetAsString()) == 0)
				{
					break;
				}

				if(section == 0)
				{
					this->m_Enabled = lpMemScript->GetNumber();
					this->m_AddStrength = lpMemScript->GetAsNumber();
					this->m_ShowOriginalDescription = lpMemScript->GetAsNumber();
				}
				else if(section == 1)
				{
					VISUAL_ITEM_STRENGTH_INFO info;
					memset(&info,0,sizeof(info));

					info.Index = lpMemScript->GetNumber();

					int itemType = lpMemScript->GetAsNumber();
					int itemIndex = lpMemScript->GetAsNumber();

					info.ItemIndex = GET_ITEM(itemType,itemIndex);
					info.Defense = lpMemScript->GetAsNumber();
					info.DefensePvP = lpMemScript->GetAsNumber();
					info.BlockSuccess = lpMemScript->GetAsNumber();
					info.BlockSuccessPvP = lpMemScript->GetAsNumber();
					info.AddLife = lpMemScript->GetAsNumber();
					info.AddMana = lpMemScript->GetAsNumber();
					info.MinDmgLeft = lpMemScript->GetAsNumber();
					info.MaxDmgLeft = lpMemScript->GetAsNumber();
					info.MinDmgRight = lpMemScript->GetAsNumber();
					info.MaxDmgRight = lpMemScript->GetAsNumber();
					info.MagicMinDmg = lpMemScript->GetAsNumber();
					info.MagicMaxDmg = lpMemScript->GetAsNumber();
					info.AttackSpeed = lpMemScript->GetAsNumber();
					info.MagicSpeed = lpMemScript->GetAsNumber();

					this->m_StrengthInfo[info.ItemIndex] = info;
				}
			}
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;

	LogAdd(LOG_BLUE,"[VisualInventory] Loaded (%s) Enabled:%d AddStrength:%d ShowOriginalDescription:%d StrengthRules:%d",path,this->m_Enabled,this->m_AddStrength,this->m_ShowOriginalDescription,(int)this->m_StrengthInfo.size());
}

bool CVisualInventory::IsEnabled() const
{
	return (this->m_Enabled != 0);
}

bool CVisualInventory::IsVisualSlot(int slot) const
{
	return (VISUAL_INVENTORY_RANGE(slot) != 0);
}

VISUAL_ITEM_STRENGTH_INFO* CVisualInventory::GetStrengthInfo(int itemIndex)
{
	std::map<int,VISUAL_ITEM_STRENGTH_INFO>::iterator it = this->m_StrengthInfo.find(itemIndex);

	if(it == this->m_StrengthInfo.end())
	{
		return 0;
	}

	return &it->second;
}

void CVisualInventory::ApplyAttributes(LPOBJ lpObj)
{
	if(this->m_Enabled == 0 || this->m_AddStrength == 0)
	{
		return;
	}

	for(int slot = VISUAL_INVENTORY_START; slot < VISUAL_INVENTORY_END; slot++)
	{
		CItem* lpItem = &lpObj->Inventory[slot];

		if(lpItem->IsItem() == 0)
		{
			continue;
		}

		VISUAL_ITEM_STRENGTH_INFO* lpInfo = this->GetStrengthInfo(lpItem->m_Index);

		if(lpInfo == 0)
		{
			continue;
		}

		lpObj->Defense += lpInfo->Defense;
		lpObj->DefensePvP += lpInfo->DefensePvP;
		lpObj->DefenseSuccessRate += lpInfo->BlockSuccess;
		lpObj->DefenseSuccessRatePvP += lpInfo->BlockSuccessPvP;
		lpObj->AddLife += lpInfo->AddLife;
		lpObj->AddMana += lpInfo->AddMana;
		lpObj->PhysiDamageMinLeft += lpInfo->MinDmgLeft;
		lpObj->PhysiDamageMaxLeft += lpInfo->MaxDmgLeft;
		lpObj->PhysiDamageMinRight += lpInfo->MinDmgRight;
		lpObj->PhysiDamageMaxRight += lpInfo->MaxDmgRight;
		lpObj->PhysiDamageMin += (lpInfo->MinDmgLeft + lpInfo->MinDmgRight);
		lpObj->PhysiDamageMax += (lpInfo->MaxDmgLeft + lpInfo->MaxDmgRight);
		lpObj->MagicDamageMin += lpInfo->MagicMinDmg;
		lpObj->MagicDamageMax += lpInfo->MagicMaxDmg;
		lpObj->PhysiSpeed += lpInfo->AttackSpeed;
		lpObj->MagicSpeed += lpInfo->MagicSpeed;
	}
}

void CVisualInventory::MakePreviewItems(LPOBJ lpObj, CItem* items[VISUAL_INVENTORY_SLOT_COUNT])
{
	for(int n = 0; n < VISUAL_INVENTORY_SLOT_COUNT; n++)
	{
		items[n] = &lpObj->Inventory[n];

		if(this->m_Enabled != 0 && lpObj->Inventory[VISUAL_INVENTORY_START+n].IsItem() != 0)
		{
			items[n] = &lpObj->Inventory[VISUAL_INVENTORY_START+n];
		}
	}
}

bool CVisualInventory::IsItemAllowedInSlot(LPOBJ lpObj, CItem* lpItem, int visualSlot) const
{
	if(lpItem == 0 || lpItem->IsItem() == 0 || visualSlot < 0 || visualSlot >= VISUAL_INVENTORY_SLOT_COUNT)
	{
		return false;
	}

	// Slots exclusivos configurables en Item\item.txt:
	// 240 casco, 241 armor, 242 pants, 243 gloves, 244 boots,
	// 245 arma derecha, 246 arma izquierda, 247 wings y 248 helper/pet.
	static const BYTE VisualItemSlot[VISUAL_INVENTORY_SLOT_COUNT] =
	{
		245,
		246,
		240,
		241,
		242,
		243,
		244,
		247,
		248
	};

	if(lpItem->m_Slot >= VISUAL_INVENTORY_START && lpItem->m_Slot < VISUAL_INVENTORY_END)
	{
		if(lpItem->m_Slot != VisualItemSlot[visualSlot])
		{
			return false;
		}
	}
	else if(visualSlot == 0 || visualSlot == 1)
	{
		if(lpItem->m_Slot != 0 && lpItem->m_Slot != 1)
		{
			return false;
		}
	}
	else if(lpItem->m_Slot != visualSlot)
	{
		return false;
	}

	if(gItemManager.CheckItemRequireLevel(lpObj,lpItem) == 0 ||
		gItemManager.CheckItemRequireStrength(lpObj,lpItem) == 0 ||
		gItemManager.CheckItemRequireDexterity(lpObj,lpItem) == 0 ||
		gItemManager.CheckItemRequireVitality(lpObj,lpItem) == 0 ||
		gItemManager.CheckItemRequireEnergy(lpObj,lpItem) == 0 ||
		gItemManager.CheckItemRequireLeadership(lpObj,lpItem) == 0 ||
		gItemManager.CheckItemRequireClass(lpObj,lpItem->m_Index) == 0)
	{
		return false;
	}

	return true;
}

bool CVisualInventory::MoveItem(LPOBJ lpObj, BYTE sourceSlot, BYTE targetSlot)
{
	if(this->m_Enabled == 0)
	{
		return false;
	}

	bool sourceVisual = this->IsVisualSlot(sourceSlot);
	bool targetVisual = this->IsVisualSlot(targetSlot);

	if(sourceVisual == false && targetVisual == false)
	{
		return false;
	}

	if(INVENTORY_RANGE(sourceSlot) == 0 || INVENTORY_RANGE(targetSlot) == 0 || sourceSlot == targetSlot)
	{
		return false;
	}

	if(lpObj->Inventory[sourceSlot].IsItem() == 0 || lpObj->Inventory[targetSlot].IsItem() != 0)
	{
		return false;
	}

	if(sourceVisual == false && INVENTORY_FULL_RANGE(sourceSlot) == 0)
	{
		return false;
	}

	if(targetVisual == false && INVENTORY_FULL_RANGE(targetSlot) == 0)
	{
		return false;
	}

	if(targetVisual != false && this->IsItemAllowedInSlot(lpObj,&lpObj->Inventory[sourceSlot],targetSlot-VISUAL_INVENTORY_START) == false)
	{
		return false;
	}

	if(targetVisual == false && gItemManager.CheckItemMoveToInventory(lpObj,&lpObj->Inventory[sourceSlot],targetSlot) == 0)
	{
		return false;
	}

	CItem item = lpObj->Inventory[sourceSlot];

	gItemManager.InventoryDelItem(lpObj->Index,sourceSlot);

	if(gItemManager.InventoryAddItem(lpObj->Index,item,targetSlot) == 0xFF)
	{
		gItemManager.InventoryAddItem(lpObj->Index,item,sourceSlot);
		return false;
	}

	gObjectManager.CharacterMakePreviewCharSet(lpObj->Index);
	gItemManager.GCItemEquipmentSend(lpObj->Index);

	return true;
}

bool CVisualInventory::RemoveDuplicatedVisualItems(LPOBJ lpObj)
{
	if(lpObj == 0 || this->m_Enabled == 0)
	{
		return false;
	}

	bool changed = false;

	for(int visualSlot = VISUAL_INVENTORY_START; visualSlot < VISUAL_INVENTORY_END; visualSlot++)
	{
		CItem* lpVisualItem = &lpObj->Inventory[visualSlot];

		if(lpVisualItem->IsItem() == 0 || lpVisualItem->m_Serial == 0)
		{
			continue;
		}

		for(int slot = 0; slot < INVENTORY_FULL_SIZE; slot++)
		{
			if(slot >= VISUAL_INVENTORY_START && slot < VISUAL_INVENTORY_END)
			{
				continue;
			}

			CItem* lpItem = &lpObj->Inventory[slot];

			if(lpItem->IsItem() == 0)
			{
				continue;
			}

			if(lpItem->m_Index == lpVisualItem->m_Index && lpItem->m_Serial == lpVisualItem->m_Serial)
			{
				LogAdd(LOG_RED,"[VisualInventory] Removed duplicated item [%s][%s] Slot:%d VisualSlot:%d Item:%d Serial:%u",
					lpObj->Account,lpObj->Name,slot,visualSlot,lpItem->m_Index,lpItem->m_Serial);

				gItemManager.InventoryDelItem(lpObj->Index,slot);
				changed = true;
			}
		}
	}

	return changed;
}

void CVisualInventory::GCConfigSend(int aIndex)
{
	PMSG_VISUAL_INVENTORY_CONFIG_SEND pMsg;

	pMsg.header.set(0xF3,0xF8,sizeof(pMsg));
	pMsg.Enabled = (BYTE)((this->m_Enabled != 0) ? 1 : 0);
	pMsg.ShowOriginalDescription = (BYTE)((this->m_ShowOriginalDescription != 0) ? 1 : 0);

	DataSend(aIndex,(BYTE*)&pMsg,pMsg.header.size);
}
