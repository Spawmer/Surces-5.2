// ResetTable.cpp: reset table and MSPro ResetSystem compatibility.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ResetTable.h"
#include "CashShop.h"
#include "DefaultClassInfo.h"
#include "DSProtocol.h"
#include "ItemBagManager.h"
#include "ItemManager.h"
#include "ItemStack.h"
#include "MasterSkillTree.h"
#include "MemScript.h"
#include "ObjectManager.h"
#include "Protocol.h"
#include "Quest.h"
#include "ServerInfo.h"
#include "SkillManager.h"
#include "Util.h"

#include <algorithm>
#include <ctime>

CResetTable gResetTable;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CResetTable::CResetTable() // OK
{
	this->m_ResetTableInfo.clear();
	this->InitResetSystem();
}

CResetTable::~CResetTable() // OK
{
}

void CResetTable::InitResetSystem() // OK
{
	this->m_RequirementInfo.clear();
	this->m_SettingInfo.clear();
	this->m_ItemRequirementInfo.clear();
	this->m_RewardInfo.clear();
	this->m_GiftInfo.clear();
	this->m_PercentInfo.clear();
	this->m_ExtraInfo.clear();

	for(int type=0;type < 2;type++)
	{
		this->m_LimitConfigured[type] = false;

		for(int level=0;level < MAX_ACCOUNT_LEVEL;level++)
		{
			this->m_Limit[type][level] = -1;
		}

		this->m_Schedule[type].Month = -1;
		this->m_Schedule[type].Day = -1;
		this->m_Schedule[type].DayOfWeek = -1;
		this->m_Schedule[type].Hour = -1;
		this->m_Schedule[type].Minute = -1;
	}

	this->m_ResetSystemLoaded = false;
}

void CResetTable::Load(char* path) // OK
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

	this->m_ResetTableInfo.clear();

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

			RESET_TABLE_INFO info;

			info.MinReset = lpMemScript->GetNumber();
			info.MaxReset = lpMemScript->GetAsNumber();

			for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
			{
				info.Level[n] = lpMemScript->GetAsNumber();
			}

			for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
			{
				info.Money[n] = lpMemScript->GetAsNumber();
			}

			for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
			{
				info.Point[n] = lpMemScript->GetAsNumber();
			}

			this->m_ResetTableInfo.push_back(info);
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

void CResetTable::LoadResetSystem(char* path) // OK
{
	CMemScript* lpMemScript = new CMemScript;

	if(lpMemScript == 0)
	{
		LogAdd(LOG_RED,"[ResetSystem] Could not allocate parser (%s)",path);
		return;
	}

	if(lpMemScript->SetBuffer(path) == 0)
	{
		LogAdd(LOG_RED,"[ResetSystem] %s - legacy reset settings remain active",lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	this->InitResetSystem();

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
				eTokenResult token = lpMemScript->GetToken();

				if(token == TOKEN_END || strcmp("end",lpMemScript->GetString()) == 0)
				{
					break;
				}

				switch(section)
				{
					case 0:
					{
						RESET_SYSTEM_REQUIREMENT info;
						info.Index = lpMemScript->GetNumber();
						info.Type = lpMemScript->GetAsNumber();
						info.AccountLevel = lpMemScript->GetAsNumber();
						info.SettingIndex = lpMemScript->GetAsNumber();
						info.RequiredValue = lpMemScript->GetAsNumber();
						info.MinCount = lpMemScript->GetAsNumber();
						info.MaxCount = lpMemScript->GetAsNumber();
						info.RequiredCoin[0] = lpMemScript->GetAsNumber();
						info.RequiredCoin[1] = lpMemScript->GetAsNumber();
						info.RequiredCoin[2] = lpMemScript->GetAsNumber();
						info.ZenType = lpMemScript->GetAsNumber();
						info.ZenValue = lpMemScript->GetAsNumber();
						info.ItemRequirementIndex = lpMemScript->GetAsNumber();
						info.RewardIndex = lpMemScript->GetAsNumber();

						if(info.Type < 0 || info.Type > 1 || info.AccountLevel < -1 || info.AccountLevel >= MAX_ACCOUNT_LEVEL || info.MinCount > info.MaxCount)
						{
							LogAdd(LOG_RED,"[ResetSystem] Invalid requirement row (Index: %d, Type: %d, AccountLevel: %d, Range: %d-%d)",info.Index,info.Type,info.AccountLevel,info.MinCount,info.MaxCount);
							break;
						}

						this->m_RequirementInfo.push_back(info);
					}
					break;

					case 1:
					{
						RESET_SYSTEM_SETTING info;
						info.Index = lpMemScript->GetNumber();
						info.ResetStats = lpMemScript->GetAsNumber();
						info.ResetCommand = lpMemScript->GetAsNumber();
						info.ResetLevelUpPoint = lpMemScript->GetAsNumber();
						info.ClearInventory = lpMemScript->GetAsNumber();
						info.ResetSkills = lpMemScript->GetAsNumber();
						info.ResetQuests = lpMemScript->GetAsNumber();
						info.ResetSkillTree = lpMemScript->GetAsNumber();
						info.ResetGoblinPoint = lpMemScript->GetAsNumber();
						info.MoveToBaseMap = lpMemScript->GetAsNumber();
						this->m_SettingInfo.push_back(info);
					}
					break;

					case 2:
					{
						RESET_SYSTEM_ITEM_REQUIREMENT info;
						info.Group = lpMemScript->GetNumber();
						info.Type = lpMemScript->GetAsNumber();
						info.Index = lpMemScript->GetAsNumber();
						info.Level = lpMemScript->GetAsNumber();
						info.LifeOption = lpMemScript->GetAsNumber();
						info.Skill = lpMemScript->GetAsNumber();
						info.Luck = lpMemScript->GetAsNumber();
						info.Excellent = lpMemScript->GetAsNumber();
						info.Durability = lpMemScript->GetAsNumber();
						info.Count = lpMemScript->GetAsNumber();

						if(info.Type < 0 || info.Type > 15 || info.Index < 0 || info.Count < 1)
						{
							LogAdd(LOG_RED,"[ResetSystem] Invalid item requirement (Group: %d, Item: %d,%d, Count: %d)",info.Group,info.Type,info.Index,info.Count);
							break;
						}

						this->m_ItemRequirementInfo.push_back(info);
					}
					break;

					case 3:
					{
						RESET_SYSTEM_REWARD info;
						info.Index = lpMemScript->GetNumber();
						info.PointsType = lpMemScript->GetAsNumber();
						info.Points = lpMemScript->GetAsNumber();
						info.Coin[0] = lpMemScript->GetAsNumber();
						info.Coin[1] = lpMemScript->GetAsNumber();
						info.Coin[2] = lpMemScript->GetAsNumber();
						info.BagIndex = lpMemScript->GetAsNumber();
						this->m_RewardInfo.push_back(info);
					}
					break;

					case 4:
					{
						RESET_SYSTEM_GIFT info;
						info.Type = lpMemScript->GetNumber();
						info.Count = lpMemScript->GetAsNumber();
						info.AccountLevel = lpMemScript->GetAsNumber();
						info.BagIndex = lpMemScript->GetAsNumber();
						info.BagCount = lpMemScript->GetAsNumber();
						info.LevelUpPoint = lpMemScript->GetAsNumber();
						info.Coin[0] = lpMemScript->GetAsNumber();
						info.Coin[1] = lpMemScript->GetAsNumber();
						info.Coin[2] = lpMemScript->GetAsNumber();
						info.Zen = lpMemScript->GetAsNumber();

						if(info.Type < 0 || info.Type > 1 || info.Count < 1 || info.AccountLevel < -1 || info.AccountLevel >= MAX_ACCOUNT_LEVEL)
						{
							LogAdd(LOG_RED,"[ResetSystem] Invalid gift row (Type: %d, Count: %d, AccountLevel: %d)",info.Type,info.Count,info.AccountLevel);
							break;
						}

						this->m_GiftInfo.push_back(info);
					}
					break;

					case 5:
					{
						int type = lpMemScript->GetNumber();

						if(type < 0 || type > 1)
						{
							for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
							{
								lpMemScript->GetAsNumber();
							}
							LogAdd(LOG_RED,"[ResetSystem] Invalid limit type: %d",type);
							break;
						}

						for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
						{
							this->m_Limit[type][n] = lpMemScript->GetAsNumber();
						}

						this->m_LimitConfigured[type] = true;
					}
					break;

					case 6:
					{
						int type = lpMemScript->GetNumber();

						if(type < 0 || type > 1)
						{
							for(int n=0;n < 5;n++)
							{
								lpMemScript->GetAsNumber();
							}
							LogAdd(LOG_RED,"[ResetSystem] Invalid schedule type: %d",type);
							break;
						}

						this->m_Schedule[type].Month = lpMemScript->GetAsNumber();
						this->m_Schedule[type].Day = lpMemScript->GetAsNumber();
						this->m_Schedule[type].DayOfWeek = lpMemScript->GetAsNumber();
						this->m_Schedule[type].Hour = lpMemScript->GetAsNumber();
						this->m_Schedule[type].Minute = lpMemScript->GetAsNumber();
					}
					break;

					case 7:
					{
						RESET_SYSTEM_PERCENT info;
						info.RequirementIndex = lpMemScript->GetNumber();

						for(int n=0;n < MAX_CLASS;n++)
						{
							info.ClassRate[n] = lpMemScript->GetAsNumber();
						}

						this->m_PercentInfo.push_back(info);
					}
					break;

					case 8:
					{
						RESET_SYSTEM_EXTRA info;
						info.Type = lpMemScript->GetNumber();
						info.MinCount = lpMemScript->GetAsNumber();
						info.MaxCount = lpMemScript->GetAsNumber();
						info.AccountLevel = lpMemScript->GetAsNumber();
						info.AddLevel = lpMemScript->GetAsNumber();
						info.AddMasterLevel = lpMemScript->GetAsNumber();
						info.AddMasterPoint = lpMemScript->GetAsNumber();
						info.AddReset = lpMemScript->GetAsNumber();
						info.ResetLevel = lpMemScript->GetAsNumber();

						if(info.Type < 0 || info.Type > 1 || info.MinCount > info.MaxCount || info.AccountLevel < -1 || info.AccountLevel >= MAX_ACCOUNT_LEVEL)
						{
							LogAdd(LOG_RED,"[ResetSystem] Invalid extra row (Type: %d, Range: %d-%d, AccountLevel: %d)",info.Type,info.MinCount,info.MaxCount,info.AccountLevel);
							break;
						}

						this->m_ExtraInfo.push_back(info);
					}
					break;

					default:
						LogAdd(LOG_RED,"[ResetSystem] Unknown section: %d",section);
						throw 1;
				}
			}
		}

		this->m_ResetSystemLoaded = (this->m_RequirementInfo.empty() == 0);

		LogAdd(LOG_BLUE,"[ResetSystem] Loaded (%s) Requirements: %d, Settings: %d, Items: %d, Rewards: %d, Gifts: %d, Rates: %d, Extras: %d",
			path,(int)this->m_RequirementInfo.size(),(int)this->m_SettingInfo.size(),(int)this->m_ItemRequirementInfo.size(),
			(int)this->m_RewardInfo.size(),(int)this->m_GiftInfo.size(),(int)this->m_PercentInfo.size(),(int)this->m_ExtraInfo.size());
	}
	catch(...)
	{
		this->InitResetSystem();
		LogAdd(LOG_RED,"[ResetSystem] Invalid configuration: %s",lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

RESET_SYSTEM_REQUIREMENT* CResetTable::GetResetSystemRequirement(LPOBJ lpObj,int type) // OK
{
	if(this->m_ResetSystemLoaded == false || lpObj == 0 || type < 0 || type > 1)
	{
		return 0;
	}

	return this->GetRequirementByCount(lpObj,type,((type == 0)?lpObj->Reset:lpObj->MasterReset)+1);
}

RESET_SYSTEM_REQUIREMENT* CResetTable::GetRequirementByCount(LPOBJ lpObj,int type,int count) // OK
{
	if(this->m_ResetSystemLoaded == false || lpObj == 0 || type < 0 || type > 1)
	{
		return 0;
	}

	RESET_SYSTEM_REQUIREMENT* fallback = 0;

	for(std::vector<RESET_SYSTEM_REQUIREMENT>::iterator it=this->m_RequirementInfo.begin();it != this->m_RequirementInfo.end();it++)
	{
		if(it->Type != type || count < it->MinCount || count > it->MaxCount)
		{
			continue;
		}

		if(it->AccountLevel == lpObj->AccountLevel)
		{
			return &(*it);
		}

		if(it->AccountLevel == -1)
		{
			fallback = &(*it);
		}
	}

	return fallback;
}

RESET_SYSTEM_SETTING* CResetTable::GetSetting(int index) // OK
{
	for(std::vector<RESET_SYSTEM_SETTING>::iterator it=this->m_SettingInfo.begin();it != this->m_SettingInfo.end();it++)
	{
		if(it->Index == index)
		{
			return &(*it);
		}
	}

	return 0;
}

RESET_SYSTEM_REWARD* CResetTable::GetReward(int index) // OK
{
	for(std::vector<RESET_SYSTEM_REWARD>::iterator it=this->m_RewardInfo.begin();it != this->m_RewardInfo.end();it++)
	{
		if(it->Index == index)
		{
			return &(*it);
		}
	}

	return 0;
}

RESET_SYSTEM_PERCENT* CResetTable::GetPercent(int requirementIndex) // OK
{
	for(std::vector<RESET_SYSTEM_PERCENT>::iterator it=this->m_PercentInfo.begin();it != this->m_PercentInfo.end();it++)
	{
		if(it->RequirementIndex == requirementIndex)
		{
			return &(*it);
		}
	}

	return 0;
}

RESET_SYSTEM_EXTRA* CResetTable::GetExtra(LPOBJ lpObj,int type) // OK
{
	if(lpObj == 0)
	{
		return 0;
	}

	int count = ((type == 0)?lpObj->Reset:lpObj->MasterReset);
	RESET_SYSTEM_EXTRA* fallback = 0;

	for(std::vector<RESET_SYSTEM_EXTRA>::iterator it=this->m_ExtraInfo.begin();it != this->m_ExtraInfo.end();it++)
	{
		if(it->Type != type || count < it->MinCount || count > it->MaxCount)
		{
			continue;
		}

		if(it->AccountLevel == lpObj->AccountLevel)
		{
			return &(*it);
		}

		if(it->AccountLevel == -1)
		{
			fallback = &(*it);
		}
	}

	return fallback;
}

int CResetTable::GetResetLevel(LPOBJ lpObj) // OK
{
	RESET_SYSTEM_REQUIREMENT* lpInfo = this->GetResetSystemRequirement(lpObj,0);

	if(lpInfo != 0)
	{
		return lpInfo->RequiredValue;
	}

	for(std::vector<RESET_TABLE_INFO>::iterator it=this->m_ResetTableInfo.begin();it != this->m_ResetTableInfo.end();it++)
	{
		if((lpObj->Reset+1) >= it->MinReset && (lpObj->Reset+1) <= it->MaxReset)
		{
			return ((it->Level[lpObj->AccountLevel] == -1)?gServerInfo.m_CommandResetLevel[lpObj->AccountLevel]:it->Level[lpObj->AccountLevel]);
		}
	}

	return gServerInfo.m_CommandResetLevel[lpObj->AccountLevel];
}

int CResetTable::GetResetMoney(LPOBJ lpObj) // OK
{
	RESET_SYSTEM_REQUIREMENT* lpInfo = this->GetResetSystemRequirement(lpObj,0);

	if(lpInfo != 0)
	{
		if(lpInfo->ZenType == -1)
		{
			return 0;
		}

		__int64 value = lpInfo->ZenValue;

		if(lpInfo->ZenType == 1)
		{
			value *= (lpObj->Reset+1);
		}

		return (int)std::min<__int64>(value,MAX_MONEY);
	}

	for(std::vector<RESET_TABLE_INFO>::iterator it=this->m_ResetTableInfo.begin();it != this->m_ResetTableInfo.end();it++)
	{
		if((lpObj->Reset+1) >= it->MinReset && (lpObj->Reset+1) <= it->MaxReset)
		{
			return ((it->Money[lpObj->AccountLevel] == -1)?gServerInfo.m_CommandResetMoney[lpObj->AccountLevel]:it->Money[lpObj->AccountLevel]);
		}
	}

	return gServerInfo.m_CommandResetMoney[lpObj->AccountLevel];
}

int CResetTable::GetMasterResetRequiredReset(LPOBJ lpObj) // OK
{
	RESET_SYSTEM_REQUIREMENT* lpInfo = this->GetResetSystemRequirement(lpObj,1);
	return ((lpInfo == 0)?gServerInfo.m_CommandMasterResetReset[lpObj->AccountLevel]:lpInfo->RequiredValue);
}

int CResetTable::GetMasterResetMoney(LPOBJ lpObj) // OK
{
	RESET_SYSTEM_REQUIREMENT* lpInfo = this->GetResetSystemRequirement(lpObj,1);

	if(lpInfo == 0)
	{
		return gServerInfo.m_CommandMasterResetMoney[lpObj->AccountLevel];
	}

	if(lpInfo->ZenType == -1)
	{
		return 0;
	}

	__int64 value = lpInfo->ZenValue;

	if(lpInfo->ZenType == 1)
	{
		value *= (lpObj->MasterReset+1);
	}

	return (int)std::min<__int64>(value,MAX_MONEY);
}

int CResetTable::GetResetPoint(LPOBJ lpObj) // OK
{
	int point = 0;

	for(int n=1;n <= lpObj->Reset;n++)
	{
		int AddPoint = gServerInfo.m_CommandResetPoint[lpObj->AccountLevel];

		for(std::vector<RESET_TABLE_INFO>::iterator it=this->m_ResetTableInfo.begin();it != this->m_ResetTableInfo.end();it++)
		{
			if(n >= it->MinReset && n <= it->MaxReset)
			{
				AddPoint = ((it->Point[lpObj->AccountLevel] == -1)?gServerInfo.m_CommandResetPoint[lpObj->AccountLevel]:it->Point[lpObj->AccountLevel]);
				break;
			}
		}

		point += AddPoint;
	}

	return point;
}

bool CResetTable::CheckRequiredCoins(LPOBJ lpObj,int type) // OK
{
	RESET_SYSTEM_REQUIREMENT* lpInfo = this->GetResetSystemRequirement(lpObj,type);

	if(lpInfo == 0)
	{
		return true;
	}

	return (lpObj->Coin1 >= lpInfo->RequiredCoin[0] && lpObj->Coin2 >= lpInfo->RequiredCoin[1] && lpObj->Coin3 >= lpInfo->RequiredCoin[2]);
}

bool CResetTable::MatchItem(CItem* lpItem,RESET_SYSTEM_ITEM_REQUIREMENT* lpInfo) // OK
{
	if(lpItem == 0 || lpInfo == 0 || lpItem->IsItem() == 0 || lpItem->m_Index != GET_ITEM(lpInfo->Type,lpInfo->Index))
	{
		return false;
	}

	if(lpInfo->Level != -1 && lpItem->m_Level != lpInfo->Level)
	{
		return false;
	}

	if(lpInfo->LifeOption != -1 && lpItem->m_Option3 != lpInfo->LifeOption)
	{
		return false;
	}

	if(lpInfo->Skill != -1 && lpItem->m_Option1 != lpInfo->Skill)
	{
		return false;
	}

	if(lpInfo->Luck != -1 && lpItem->m_Option2 != lpInfo->Luck)
	{
		return false;
	}

	if(lpInfo->Excellent != -1 && lpItem->m_NewOption != lpInfo->Excellent)
	{
		return false;
	}

	if(lpInfo->Durability != -1 && (int)lpItem->m_Durability < lpInfo->Durability)
	{
		return false;
	}

	return true;
}

int CResetTable::GetItemCount(LPOBJ lpObj,RESET_SYSTEM_ITEM_REQUIREMENT* lpInfo) // OK
{
	int count = 0;
	int maxValue = gItemManager.GetInventoryMaxValue(lpObj);

	for(int n=0;n < maxValue;n++)
	{
		if(this->MatchItem(&lpObj->Inventory[n],lpInfo) == false)
		{
			continue;
		}

		if(gItemStack.GetItemMaxStack(lpObj->Inventory[n].m_Index,lpObj->Inventory[n].m_Level) <= 0)
		{
			count++;
		}
		else
		{
			count += (int)lpObj->Inventory[n].m_Durability;
		}
	}

	return count;
}

bool CResetTable::CheckRequiredItems(LPOBJ lpObj,int type) // OK
{
	RESET_SYSTEM_REQUIREMENT* lpRequirement = this->GetResetSystemRequirement(lpObj,type);

	if(lpRequirement == 0 || lpRequirement->ItemRequirementIndex == -1)
	{
		return true;
	}

	bool found = false;

	for(std::vector<RESET_SYSTEM_ITEM_REQUIREMENT>::iterator it=this->m_ItemRequirementInfo.begin();it != this->m_ItemRequirementInfo.end();it++)
	{
		if(it->Group != lpRequirement->ItemRequirementIndex)
		{
			continue;
		}

		found = true;

		if(this->GetItemCount(lpObj,&(*it)) < it->Count)
		{
			return false;
		}
	}

	return found;
}

void CResetTable::DeleteItemCount(LPOBJ lpObj,RESET_SYSTEM_ITEM_REQUIREMENT* lpInfo) // OK
{
	int remaining = lpInfo->Count;
	int maxValue = gItemManager.GetInventoryMaxValue(lpObj);

	for(int n=0;n < maxValue && remaining > 0;n++)
	{
		CItem* lpItem = &lpObj->Inventory[n];

		if(this->MatchItem(lpItem,lpInfo) == false)
		{
			continue;
		}

		if(gItemStack.GetItemMaxStack(lpItem->m_Index,lpItem->m_Level) <= 0)
		{
			gItemManager.InventoryDelItem(lpObj->Index,n);
			gItemManager.GCItemDeleteSend(lpObj->Index,n,1);
			remaining--;
		}
		else if(lpItem->m_Durability > remaining)
		{
			lpItem->m_Durability -= remaining;
			gItemManager.GCItemDurSend(lpObj->Index,n,(BYTE)lpItem->m_Durability,0);
			remaining = 0;
		}
		else
		{
			remaining -= (int)lpItem->m_Durability;
			gItemManager.InventoryDelItem(lpObj->Index,n);
			gItemManager.GCItemDeleteSend(lpObj->Index,n,1);
		}
	}
}

void CResetTable::ConsumeRequirements(LPOBJ lpObj,int type) // OK
{
	RESET_SYSTEM_REQUIREMENT* lpRequirement = this->GetResetSystemRequirement(lpObj,type);

	if(lpRequirement == 0)
	{
		return;
	}

	if(lpRequirement->RequiredCoin[0] > 0 || lpRequirement->RequiredCoin[1] > 0 || lpRequirement->RequiredCoin[2] > 0)
	{
		GDSetCoinSend(lpObj->Index,-lpRequirement->RequiredCoin[0],-lpRequirement->RequiredCoin[1],-lpRequirement->RequiredCoin[2],"ResetSystemRequirement");
	}

	if(lpRequirement->ItemRequirementIndex != -1)
	{
		for(std::vector<RESET_SYSTEM_ITEM_REQUIREMENT>::iterator it=this->m_ItemRequirementInfo.begin();it != this->m_ItemRequirementInfo.end();it++)
		{
			if(it->Group == lpRequirement->ItemRequirementIndex)
			{
				this->DeleteItemCount(lpObj,&(*it));
			}
		}
	}
}

DWORD CResetTable::GetScheduleCycle(int type) // OK
{
	if(type < 0 || type > 1)
	{
		return 0;
	}

	RESET_SYSTEM_SCHEDULE* lpInfo = &this->m_Schedule[type];
	time_t now = time(0);

	if(lpInfo->Month == -1 && lpInfo->Day == -1 && lpInfo->DayOfWeek == -1 && lpInfo->Hour == -1 && lpInfo->Minute == -1)
	{
		return (DWORD)(now/60);
	}

	struct tm current;
	localtime_s(&current,&now);
	current.tm_sec = 0;

	if(lpInfo->Minute != -1)
	{
		current.tm_min = lpInfo->Minute;
	}

	if(lpInfo->Hour != -1)
	{
		current.tm_hour = lpInfo->Hour;
	}

	time_t candidate = mktime(&current);

	if(candidate > now)
	{
		current.tm_mday--;
		candidate = mktime(&current);
	}

	for(int n=0;n < 3660;n++)
	{
		struct tm value;
		localtime_s(&value,&candidate);

		bool monthMatch = (lpInfo->Month == -1 || lpInfo->Month == value.tm_mon);
		bool dayMatch = (lpInfo->Day == -1 || lpInfo->Day == value.tm_mday);
		bool weekMatch = (lpInfo->DayOfWeek == -1 || lpInfo->DayOfWeek == (value.tm_wday+1));
		bool hourMatch = (lpInfo->Hour == -1 || lpInfo->Hour == value.tm_hour);
		bool minuteMatch = (lpInfo->Minute == -1 || lpInfo->Minute == value.tm_min);

		if(monthMatch && dayMatch && weekMatch && hourMatch && minuteMatch)
		{
			return (DWORD)(candidate/60);
		}

		value.tm_mday--;

		if(lpInfo->Hour != -1)
		{
			value.tm_hour = lpInfo->Hour;
		}

		if(lpInfo->Minute != -1)
		{
			value.tm_min = lpInfo->Minute;
		}

		value.tm_sec = 0;
		candidate = mktime(&value);
	}

	return (DWORD)(now/60);
}

void CResetTable::PrepareLimitCounters(int type,UINT* count,UINT* cycle,UINT* reserved) // OK
{
	if(type < 0 || type > 1 || count == 0 || cycle == 0 || reserved == 0)
	{
		return;
	}

	bool enabled = false;

	for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
	{
		enabled = ((this->m_Limit[type][n] != -1)?true:enabled);
	}

	if(enabled == false)
	{
		return;
	}

	DWORD currentCycle = this->GetScheduleCycle(type);

	if((*cycle) != currentCycle)
	{
		(*count) = 0;
		(*cycle) = currentCycle;
		(*reserved) = 0;
	}
}

bool CResetTable::CheckLimit(int type,int accountLevel,UINT count) // OK
{
	if(type < 0 || type > 1 || accountLevel < 0 || accountLevel >= MAX_ACCOUNT_LEVEL)
	{
		return true;
	}

	int limit = this->m_Limit[type][accountLevel];
	return (limit == -1 || count < (UINT)limit);
}

bool CResetTable::HasCustomLimit(int type,int accountLevel) // OK
{
	return (type >= 0 && type <= 1 && accountLevel >= 0 && accountLevel < MAX_ACCOUNT_LEVEL && this->m_LimitConfigured[type] != false);
}

void CResetTable::IncreaseLimitCounter(int type,UINT amount,UINT* count,UINT* cycle,UINT* reserved) // OK
{
	this->PrepareLimitCounters(type,count,cycle,reserved);

	if(type >= 0 && type <= 1 && count != 0)
	{
		bool enabled = false;

		for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
		{
			enabled = ((this->m_Limit[type][n] != -1)?true:enabled);
		}

		if(enabled != false)
		{
			(*count) += amount;
		}
	}
}

void CResetTable::ApplyResetOptions(LPOBJ lpObj,int type) // OK
{
	RESET_SYSTEM_REQUIREMENT* lpRequirement = this->GetResetSystemRequirement(lpObj,type);

	if(lpRequirement == 0)
	{
		return;
	}

	RESET_SYSTEM_SETTING* lpInfo = this->GetSetting(lpRequirement->SettingIndex);

	if(lpInfo == 0)
	{
		LogAdd(LOG_RED,"[ResetSystem] Setting %d not found for requirement %d",lpRequirement->SettingIndex,lpRequirement->Index);
		return;
	}

	if(lpInfo->ResetStats != 0)
	{
		lpObj->Strength = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Strength;
		lpObj->Dexterity = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Dexterity;
		lpObj->Vitality = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Vitality;
		lpObj->Energy = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Energy;
		lpObj->Leadership = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Leadership;
	}
	else if(lpInfo->ResetCommand != 0 && lpObj->Class == CLASS_DL)
	{
		lpObj->Leadership = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Leadership;
	}

	if(lpInfo->ResetLevelUpPoint != 0)
	{
		lpObj->LevelUpPoint = 0;
	}

	if(lpInfo->ClearInventory > 0)
	{
		int start = ((lpInfo->ClearInventory >= 2)?0:INVENTORY_WEAR_SIZE);
		int maxValue = gItemManager.GetInventoryMaxValue(lpObj);

		for(int n=start;n < maxValue;n++)
		{
			if(lpObj->Inventory[n].IsItem() != 0)
			{
				gItemManager.InventoryDelItem(lpObj->Index,n);
				gItemManager.GCItemDeleteSend(lpObj->Index,n,1);
			}
		}

		gObjectManager.CharacterMakePreviewCharSet(lpObj->Index);
		gObjViewportListProtocolCreate(lpObj);
	}

	if(lpInfo->ResetSkills != 0)
	{
		for(int n=0;n < MAX_SKILL_LIST;n++)
		{
			lpObj->Skill[n].Clear();
		}

		gSkillManager.GCSkillListSend(lpObj,0);
	}

	if(lpInfo->ResetQuests != 0)
	{
		lpObj->DBClass = ((lpObj->DBClass/16)*16);
		lpObj->ChangeUp = lpObj->DBClass%16;
		gObjectManager.CharacterMakePreviewCharSet(lpObj->Index);

		BYTE Class = (lpObj->ChangeUp*16);
		Class -= (Class/32);
		Class += (lpObj->Class*32);

		gQuest.GCQuestRewardSend(lpObj->Index,201,Class);
		memset(lpObj->Quest,0xFF,sizeof(lpObj->Quest));
		gQuest.GCQuestInfoSend(lpObj->Index);
	}

	if(lpInfo->ResetSkillTree != 0)
	{
		for(int n=0;n < MAX_MASTER_SKILL_LIST;n++)
		{
			lpObj->MasterSkill[n].Clear();
		}

		lpObj->MasterPoint = lpObj->MasterLevel;
		gMasterSkillTree.GCMasterSkillListSend(lpObj->Index);
		gMasterSkillTree.GCMasterInfoSend(lpObj);
	}

	if(lpInfo->ResetGoblinPoint != 0 && lpObj->Coin3 > 0)
	{
		GDSetCoinSend(lpObj->Index,0,0,-lpObj->Coin3,"ResetSystemClearGoblinPoint");
	}
}

void CResetTable::DropBag(LPOBJ lpObj,int bagIndex,int count) // OK
{
	if(bagIndex < 0 || count <= 0)
	{
		return;
	}

	std::map<int,ITEM_BAG_MANAGER_INFO>::iterator it = gItemBagManager.m_ItemBagManagerInfo.find(bagIndex);

	if(it == gItemBagManager.m_ItemBagManagerInfo.end())
	{
		LogAdd(LOG_RED,"[ResetSystem] EventItemBag %d not found for [%s][%s]",bagIndex,lpObj->Account,lpObj->Name);
		return;
	}

	for(int n=0;n < count;n++)
	{
		it->second.ItemBag.DropItem(lpObj,lpObj->Map,lpObj->X,lpObj->Y);
	}
}

void CResetTable::ApplyRewardsAndExtras(LPOBJ lpObj,int type) // OK
{
	int currentCount = ((type == 0)?lpObj->Reset:lpObj->MasterReset);
	RESET_SYSTEM_REQUIREMENT* lpRequirement = this->GetRequirementByCount(lpObj,type,currentCount);

	if(lpRequirement != 0)
	{
		RESET_SYSTEM_REWARD* lpReward = this->GetReward(lpRequirement->RewardIndex);

		if(lpReward != 0)
		{
			int points = lpReward->Points;
			int count = ((type == 0)?lpObj->Reset:lpObj->MasterReset);

			if(lpReward->PointsType == 1 || lpReward->PointsType == 3)
			{
				points *= count;
			}

			RESET_SYSTEM_PERCENT* lpPercent = this->GetPercent(lpRequirement->Index);

			if(lpPercent != 0 && lpObj->Class >= 0 && lpObj->Class < MAX_CLASS)
			{
				points = (points*lpPercent->ClassRate[lpObj->Class])/100;
			}

			if(lpReward->PointsType == 0 || lpReward->PointsType == 1)
			{
				lpObj->LevelUpPoint += points;
			}
			else if(lpReward->PointsType == 2 || lpReward->PointsType == 3)
			{
				lpObj->MasterPoint += points;
			}

			if(lpReward->Coin[0] > 0 || lpReward->Coin[1] > 0 || lpReward->Coin[2] > 0)
			{
				GDSetCoinSend(lpObj->Index,lpReward->Coin[0],lpReward->Coin[1],lpReward->Coin[2],"ResetSystemReward");
			}

			this->DropBag(lpObj,lpReward->BagIndex,1);
		}
	}

	for(std::vector<RESET_SYSTEM_GIFT>::iterator it=this->m_GiftInfo.begin();it != this->m_GiftInfo.end();it++)
	{
		if(it->Type != type || it->Count != currentCount || (it->AccountLevel != -1 && it->AccountLevel != lpObj->AccountLevel))
		{
			continue;
		}

		lpObj->LevelUpPoint += it->LevelUpPoint;

		if(it->Coin[0] > 0 || it->Coin[1] > 0 || it->Coin[2] > 0)
		{
			GDSetCoinSend(lpObj->Index,it->Coin[0],it->Coin[1],it->Coin[2],"ResetSystemGift");
		}

		if(it->Zen > 0)
		{
			lpObj->Money = (DWORD)std::min<__int64>((__int64)lpObj->Money+it->Zen,MAX_MONEY);
			GCMoneySend(lpObj->Index,lpObj->Money);
		}

		this->DropBag(lpObj,it->BagIndex,it->BagCount);
	}

	RESET_SYSTEM_EXTRA* lpExtra = this->GetExtra(lpObj,type);

	if(lpExtra != 0)
	{
		if(lpExtra->AddLevel > 0 && (type == 0 || lpExtra->ResetLevel != 0))
		{
			lpObj->Level = ((lpExtra->AddLevel > MAX_CHARACTER_LEVEL)?MAX_CHARACTER_LEVEL:lpExtra->AddLevel);
			lpObj->Experience = gLevelExperience[lpObj->Level-1];
		}

		if(lpExtra->AddMasterLevel > 0)
		{
			lpObj->MasterLevel += lpExtra->AddMasterLevel;
		}

		if(lpExtra->AddMasterPoint > 0)
		{
			lpObj->MasterPoint += lpExtra->AddMasterPoint;
		}

		if(lpExtra->AddReset > 0)
		{
			lpObj->Reset += lpExtra->AddReset;
		}
	}
}

bool CResetTable::MoveToBaseMap(LPOBJ lpObj,int type) // OK
{
	int currentCount = ((type == 0)?lpObj->Reset:lpObj->MasterReset);
	RESET_SYSTEM_REQUIREMENT* lpRequirement = this->GetRequirementByCount(lpObj,type,currentCount);

	if(lpRequirement == 0)
	{
		return false;
	}

	RESET_SYSTEM_SETTING* lpInfo = this->GetSetting(lpRequirement->SettingIndex);

	if(lpInfo == 0 || lpInfo->MoveToBaseMap == 0)
	{
		return false;
	}

	switch(lpObj->Class)
	{
		case CLASS_DW:
		case CLASS_DK:
		case CLASS_MG:
		case CLASS_DL:
		case CLASS_RF:
			gObjMoveGate(lpObj->Index,17);
			break;
		case CLASS_FE:
			gObjMoveGate(lpObj->Index,27);
			break;
		case CLASS_SU:
			gObjMoveGate(lpObj->Index,267);
			break;
	}

	return true;
}
