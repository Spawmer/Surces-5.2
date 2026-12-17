// MapManager.h: interface for the CMapManager class.
//
//////////////////////////////////////////////////////////////////////

#pragma once
#include "User.h"

struct MAP_MANAGER_INFO
{
	int Index;
	int NonPK;
	int PKItemDrop;
	int ViewRange;
	int DeathGate;
	int LoginGate;
	int ExperienceRate;
	int MasterExperienceRate;
	int ItemDropRate;
	int ExcItemDropRate;
	int SetItemDropRate;
	int SocketItemDrop;
	int HelperEnable;
	int PartyEnable;
	int TradeEnable;
	int ResetEnable;
	int GensBattle;
	int CustomStore;
	int CustomAttack;
	int CustomPick;
	int ZenType;
	int ZenRate;
	int PartyControlEnable;
	int MoneyDropRate;
	int MoneyDropAmount;
	int DisableCustomAttack;
	char Name[32];
};

class CMapManager
{
public:
	CMapManager();
	virtual ~CMapManager();
	void Load(char* path);
	int GetMapNonPK(int index,LPOBJ lpObj,LPOBJ lpTarget);
	int GetMapNonPK(int index);
	int GetMapNonOutlaw(int index);
	int GetMapPKItemDrop(int index);
	int GetMapViewRange(int index);
	int GetMapDeathGate(int index);
	int GetMapLoginGate(int index);
	int GetMapExperienceRate(int index);
	int GetMapMasterExperienceRate(int index);
	int GetMapItemDropRate(int index);
	int GetMapExcItemDropRate(int index);
	int GetMapSetItemDropRate(int index);
	int GetMapSocketItemDrop(int index);
	int GetMapHelperEnable(int index);
	int GetMapPartyEnable(int index);
	int GetMapTradeEnable(int index);
	int GetMapResetEnable(int index);
	int GetMapGensBattle(int index);
	int GetMapCustomStore(int index);
	int GetMapCustomPick(int index);
	int GetMapZenType(int index);
	int GetMapZenRate(int index);
	int GetMapPartyControlEnable(int index);
	int GetMapMoneyDropRate(int index);
	int GetMapMoneyDropAmount(int index);
	int GetMapDisableCustomAttack(int index);
	char* GetMapName(int index);
	int CMapManager::IsValidMap(int index);
public:
	std::map<int,MAP_MANAGER_INFO> m_MapManagerInfo;
};

extern CMapManager gMapManager;
