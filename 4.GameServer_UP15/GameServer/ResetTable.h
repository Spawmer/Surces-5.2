// ResetTable.h: interface for the CResetTable class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "DefaultClassInfo.h"
#include "User.h"

struct RESET_TABLE_INFO
{
	int MinReset;
	int MaxReset;
	int Level[MAX_ACCOUNT_LEVEL];
	int Money[MAX_ACCOUNT_LEVEL];
	int Point[MAX_ACCOUNT_LEVEL];
};

struct RESET_SYSTEM_REQUIREMENT
{
	int Index;
	int Type;
	int AccountLevel;
	int SettingIndex;
	int RequiredValue;
	int MinCount;
	int MaxCount;
	int RequiredCoin[3];
	int ZenType;
	int ZenValue;
	int ItemRequirementIndex;
	int RewardIndex;
};

struct RESET_SYSTEM_SETTING
{
	int Index;
	int ResetStats;
	int ResetCommand;
	int ResetLevelUpPoint;
	int ClearInventory;
	int ResetSkills;
	int ResetQuests;
	int ResetSkillTree;
	int ResetGoblinPoint;
	int MoveToBaseMap;
};

struct RESET_SYSTEM_ITEM_REQUIREMENT
{
	int Group;
	int Type;
	int Index;
	int Level;
	int LifeOption;
	int Skill;
	int Luck;
	int Excellent;
	int Durability;
	int Count;
};

struct RESET_SYSTEM_REWARD
{
	int Index;
	int PointsType;
	int Points;
	int Coin[3];
	int BagIndex;
};

struct RESET_SYSTEM_GIFT
{
	int Type;
	int Count;
	int AccountLevel;
	int BagIndex;
	int BagCount;
	int LevelUpPoint;
	int Coin[3];
	int Zen;
};

struct RESET_SYSTEM_SCHEDULE
{
	int Month;
	int Day;
	int DayOfWeek;
	int Hour;
	int Minute;
};

struct RESET_SYSTEM_PERCENT
{
	int RequirementIndex;
	int ClassRate[MAX_CLASS];
};

struct RESET_SYSTEM_EXTRA
{
	int Type;
	int MinCount;
	int MaxCount;
	int AccountLevel;
	int AddLevel;
	int AddMasterLevel;
	int AddMasterPoint;
	int AddReset;
	int ResetLevel;
};

class CResetTable
{
public:
	CResetTable();
	virtual ~CResetTable();
	void Load(char* path);
	void LoadResetSystem(char* path);
	int GetResetLevel(LPOBJ lpObj);
	int GetResetMoney(LPOBJ lpObj);
	int GetResetPoint(LPOBJ lpObj);
	int GetMasterResetRequiredReset(LPOBJ lpObj);
	int GetMasterResetMoney(LPOBJ lpObj);
	RESET_SYSTEM_REQUIREMENT* GetResetSystemRequirement(LPOBJ lpObj,int type);
	bool CheckRequiredCoins(LPOBJ lpObj,int type);
	bool CheckRequiredItems(LPOBJ lpObj,int type);
	void ConsumeRequirements(LPOBJ lpObj,int type);
	void PrepareLimitCounters(int type,UINT* count,UINT* cycle,UINT* reserved);
	bool HasCustomLimit(int type,int accountLevel);
	bool CheckLimit(int type,int accountLevel,UINT count);
	void IncreaseLimitCounter(int type,UINT amount,UINT* count,UINT* cycle,UINT* reserved);
	void ApplyResetOptions(LPOBJ lpObj,int type);
	void ApplyRewardsAndExtras(LPOBJ lpObj,int type);
	bool MoveToBaseMap(LPOBJ lpObj,int type);
private:
	void InitResetSystem();
	bool MatchItem(CItem* lpItem,RESET_SYSTEM_ITEM_REQUIREMENT* lpInfo);
	int GetItemCount(LPOBJ lpObj,RESET_SYSTEM_ITEM_REQUIREMENT* lpInfo);
	void DeleteItemCount(LPOBJ lpObj,RESET_SYSTEM_ITEM_REQUIREMENT* lpInfo);
	void DropBag(LPOBJ lpObj,int bagIndex,int count);
	DWORD GetScheduleCycle(int type);
	RESET_SYSTEM_SETTING* GetSetting(int index);
	RESET_SYSTEM_REWARD* GetReward(int index);
	RESET_SYSTEM_PERCENT* GetPercent(int requirementIndex);
	RESET_SYSTEM_EXTRA* GetExtra(LPOBJ lpObj,int type);
	RESET_SYSTEM_REQUIREMENT* GetRequirementByCount(LPOBJ lpObj,int type,int count);
	std::vector<RESET_TABLE_INFO> m_ResetTableInfo;
	std::vector<RESET_SYSTEM_REQUIREMENT> m_RequirementInfo;
	std::vector<RESET_SYSTEM_SETTING> m_SettingInfo;
	std::vector<RESET_SYSTEM_ITEM_REQUIREMENT> m_ItemRequirementInfo;
	std::vector<RESET_SYSTEM_REWARD> m_RewardInfo;
	std::vector<RESET_SYSTEM_GIFT> m_GiftInfo;
	std::vector<RESET_SYSTEM_PERCENT> m_PercentInfo;
	std::vector<RESET_SYSTEM_EXTRA> m_ExtraInfo;
	int m_Limit[2][MAX_ACCOUNT_LEVEL];
	bool m_LimitConfigured[2];
	RESET_SYSTEM_SCHEDULE m_Schedule[2];
	bool m_ResetSystemLoaded;
};

extern CResetTable gResetTable;
