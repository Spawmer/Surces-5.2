// InvasionManager.h: interface for the CInvasionManager class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "User.h"

#define MAX_INVASION 30
#define MAX_INVASION_MONSTER 500
#define MAX_INVASION_MESSAGE_TYPE 6
#define MAX_INVASION_LANGUAGE 3

enum eInvasionState
{
	INVASION_STATE_BLANK = 0,
	INVASION_STATE_EMPTY = 1,
	INVASION_STATE_START = 2,
};

struct INVASION_START_TIME
{
	int Year;
	int Month;
	int Day;
	int DayOfWeek;
	int Hour;
	int Minute;
	int Second;
};

struct INVASION_RESPAWN_INFO
{
	int Group;
	int SubGroup;
	int Map;
	int X;
	int Y;
	int TX;
	int TY;
};

struct INVASION_MONSTER_INFO
{
	int Group;
	int SubGroup;
	int MonsterClass;
	int Range;
	int Count;
	int Boss;
	int RegenType;
	int RegenTime;
	int ItemBag;
	int MinUsersToSpawn;
};

struct INVASION_INFO
{
	int Index;
	int Loaded;
	int Active;
	int State;
	int RemainTime;
	int TargetTime;
	int TickCount;
	int Duration;
	int StartSound;
	int EndSound;
	int MonsterCountMode;
	int ForcedDelay;
	int LogAllMonster;
	int ActiveInfoMinAlarm;
	int MinUsersToStart;
	int LastAlarmMinute;
	char Name[64];
	char Message[MAX_INVASION_MESSAGE_TYPE][MAX_INVASION_LANGUAGE][256];
	int MonsterIndex[MAX_INVASION_MONSTER];
	int MonsterBoss[MAX_INVASION_MONSTER];
	int MonsterItemBag[MAX_INVASION_MONSTER];
	std::vector<INVASION_START_TIME> StartTime;
	std::vector<INVASION_RESPAWN_INFO> RespawnInfo;
	std::vector<INVASION_MONSTER_INFO> MonsterInfo;
};

class CInvasionManager
{
public:
	CInvasionManager();
	virtual ~CInvasionManager();
	void Init();
	void Load(char* path);
	void MainProc();
	void ProcState_BLANK(INVASION_INFO* lpInfo);
	void ProcState_EMPTY(INVASION_INFO* lpInfo);
	void ProcState_START(INVASION_INFO* lpInfo);
	void SetState(INVASION_INFO* lpInfo,int state);
	void SetState_BLANK(INVASION_INFO* lpInfo);
	void SetState_EMPTY(INVASION_INFO* lpInfo);
	void SetState_START(INVASION_INFO* lpInfo);
	void CheckSync(INVASION_INFO* lpInfo);
	int GetState(int index);
	int GetRemainTime(int index);
	bool AddMonster(INVASION_INFO* lpInfo,int aIndex,int boss,int itemBag);
	bool DelMonster(INVASION_INFO* lpInfo,int aIndex);
	int* GetMonster(INVASION_INFO* lpInfo,int aIndex);
	void CleanMonster(INVASION_INFO* lpInfo);
	void ClearMonster(INVASION_INFO* lpInfo);
	int GetMonsterCount(INVASION_INFO* lpInfo,int bossOnly=0);
	void SetMonster(INVASION_INFO* lpInfo,INVASION_RESPAWN_INFO* lpRespawnInfo,INVASION_MONSTER_INFO* lpMonsterInfo);
	void MonsterDieProc(LPOBJ lpObj,LPOBJ lpTarget);
	void StartInvasion(int index);
private:
	void ResetInfo(INVASION_INFO* lpInfo);
	bool LoadFile(char* path,int index);
	int GetMonsterSlot(INVASION_INFO* lpInfo,int aIndex);
	bool GetRandomPosition(INVASION_RESPAWN_INFO* lpInfo,int* ox,int* oy);
	char* GetMessage(INVASION_INFO* lpInfo,int type);
	void SendMessage(INVASION_INFO* lpInfo,int type,LPOBJ lpObj=0,LPOBJ lpTarget=0,int value=0);
private:
	INVASION_INFO m_InvasionInfo[MAX_INVASION];
};

extern CInvasionManager gInvasionManager;
