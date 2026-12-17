// InvasionManager.cpp: implementation of the CInvasionManager class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "InvasionManager.h"
#include "FlyingDragons.h"
#include "ItemBagManager.h"
#include "Map.h"
#include "MapManager.h"
#include "MemScript.h"
#include "Monster.h"
#include "MonsterManager.h"
#include "Notice.h"
#include "ScheduleManager.h"
#include "ServerInfo.h"
#include "Util.h"

CInvasionManager gInvasionManager;

CInvasionManager::CInvasionManager() // OK
{
	for(int n=0;n < MAX_INVASION;n++)
	{
		this->m_InvasionInfo[n].Index = n;
		this->CleanMonster(&this->m_InvasionInfo[n]);
		this->ResetInfo(&this->m_InvasionInfo[n]);
	}
}

CInvasionManager::~CInvasionManager() // OK
{
}

void CInvasionManager::ResetInfo(INVASION_INFO* lpInfo) // OK
{
	this->ClearMonster(lpInfo);

	lpInfo->Loaded = 0;
	lpInfo->Active = 0;
	lpInfo->State = INVASION_STATE_BLANK;
	lpInfo->RemainTime = 0;
	lpInfo->TargetTime = 0;
	lpInfo->TickCount = GetTickCount();
	lpInfo->Duration = 0;
	lpInfo->StartSound = 0;
	lpInfo->EndSound = 0;
	lpInfo->MonsterCountMode = 0;
	lpInfo->ForcedDelay = 0;
	lpInfo->LogAllMonster = 0;
	lpInfo->ActiveInfoMinAlarm = 0;
	lpInfo->MinUsersToStart = 0;
	lpInfo->LastAlarmMinute = -1;

	memset(lpInfo->Name,0,sizeof(lpInfo->Name));
	memset(lpInfo->Message,0,sizeof(lpInfo->Message));

	lpInfo->StartTime.clear();
	lpInfo->RespawnInfo.clear();
	lpInfo->MonsterInfo.clear();

	this->CleanMonster(lpInfo);
}

void CInvasionManager::Init() // OK
{
	for(int n=0;n < MAX_INVASION;n++)
	{
		INVASION_INFO* lpInfo = &this->m_InvasionInfo[n];

		if(gServerInfo.m_InvasionManagerSwitch == 0 || lpInfo->Loaded == 0 || lpInfo->Active == 0)
		{
			this->SetState(lpInfo,INVASION_STATE_BLANK);
		}
		else
		{
			this->SetState(lpInfo,INVASION_STATE_EMPTY);
		}
	}
}

void CInvasionManager::Load(char* path) // OK
{
	for(int n=0;n < MAX_INVASION;n++)
	{
		this->ResetInfo(&this->m_InvasionInfo[n]);
	}

	char directory[MAX_PATH];
	strcpy_s(directory,path);

	DWORD attributes = GetFileAttributes(directory);

	if(attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
	{
		char* separator = strrchr(directory,'\\');

		if(separator != 0)
		{
			separator[1] = 0;
			strcat_s(directory,"Invasions\\");
			attributes = GetFileAttributes(directory);
		}

		if(attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
		{
			ErrorMessageBox("[InvasionManager] Directory not found: %s",directory);
			return;
		}
	}

	char wildcard_path[MAX_PATH];
	wsprintf(wildcard_path,"%s*",directory);

	WIN32_FIND_DATA data;
	HANDLE file = FindFirstFile(wildcard_path,&data);

	if(file == INVALID_HANDLE_VALUE)
	{
		ErrorMessageBox("[InvasionManager] Could not enumerate directory: %s",directory);
		return;
	}

	int count = 0;

	do
	{
		if((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 || strlen(data.cFileName) < 10)
		{
			continue;
		}

		if(isdigit(data.cFileName[0]) == 0 || isdigit(data.cFileName[1]) == 0 || isdigit(data.cFileName[2]) == 0)
		{
			continue;
		}

		if(data.cFileName[3] != ' ' || data.cFileName[4] != '-' || data.cFileName[5] != ' ')
		{
			continue;
		}

		char* extension = strrchr(data.cFileName,'.');

		if(extension == 0 || _stricmp(extension,".txt") != 0)
		{
			continue;
		}

		int index = atoi(data.cFileName);

		if(index < 0 || index >= MAX_INVASION)
		{
			LogAdd(LOG_RED,"[InvasionManager] Invalid invasion index %d in %s",index,data.cFileName);
			continue;
		}

		char file_path[MAX_PATH];
		wsprintf(file_path,"%s%s",directory,data.cFileName);

		if(this->LoadFile(file_path,index) != 0)
		{
			count++;
		}
	}
	while(FindNextFile(file,&data) != 0);

	FindClose(file);
	LogAdd(LOG_BLUE,"[InvasionManager] Loaded %d invasion files from %s",count,directory);
}

bool CInvasionManager::LoadFile(char* path,int index) // OK
{
	CMemScript* lpMemScript = new CMemScript;

	if(lpMemScript == 0)
	{
		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR,path);
		return 0;
	}

	if(lpMemScript->SetBuffer(path) == 0)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
		delete lpMemScript;
		return 0;
	}

	INVASION_INFO* lpInfo = &this->m_InvasionInfo[index];
	int general_count = 0;

	try
	{
		while(true)
		{
			if(lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			int section = lpMemScript->GetNumber();

			if(section < 0 || section > 4)
			{
				ErrorMessageBox("[InvasionManager] Invalid section %d in %s",section,path);
				break;
			}

			while(true)
			{
				if(lpMemScript->GetToken() == TOKEN_END || strcmp("end",lpMemScript->GetString()) == 0)
				{
					break;
				}

				if(section == 0)
				{
					strcpy_s(lpInfo->Name,sizeof(lpInfo->Name),lpMemScript->GetString());
					lpInfo->Duration = lpMemScript->GetAsNumber();
					lpInfo->StartSound = lpMemScript->GetAsNumber();
					lpInfo->EndSound = lpMemScript->GetAsNumber();
					lpInfo->MonsterCountMode = lpMemScript->GetAsNumber();
					lpInfo->ForcedDelay = lpMemScript->GetAsNumber();
					lpInfo->LogAllMonster = lpMemScript->GetAsNumber();
					lpInfo->Active = lpMemScript->GetAsNumber();
					lpInfo->ActiveInfoMinAlarm = lpMemScript->GetAsNumber();
					lpInfo->MinUsersToStart = lpMemScript->GetAsNumber();
					general_count++;
				}
				else if(section == 1)
				{
					int type = lpMemScript->GetNumber();
					int language = lpMemScript->GetAsNumber();
					char* message = lpMemScript->GetAsString();

					if(type >= 0 && type < MAX_INVASION_MESSAGE_TYPE && language >= 0 && language < MAX_INVASION_LANGUAGE)
					{
						strcpy_s(lpInfo->Message[type][language],sizeof(lpInfo->Message[type][language]),message);
					}
				}
				else if(section == 2)
				{
					INVASION_START_TIME info;
					info.Year = lpMemScript->GetNumber();
					info.Month = lpMemScript->GetAsNumber();
					info.Day = lpMemScript->GetAsNumber();
					info.DayOfWeek = lpMemScript->GetAsNumber();
					info.Hour = lpMemScript->GetAsNumber();
					info.Minute = lpMemScript->GetAsNumber();
					info.Second = lpMemScript->GetAsNumber();
					lpInfo->StartTime.push_back(info);
				}
				else if(section == 3)
				{
					INVASION_RESPAWN_INFO info;
					info.Group = lpMemScript->GetNumber();
					info.SubGroup = lpMemScript->GetAsNumber();
					info.Map = lpMemScript->GetAsNumber();
					info.X = lpMemScript->GetAsNumber();
					info.Y = lpMemScript->GetAsNumber();
					info.TX = lpMemScript->GetAsNumber();
					info.TY = lpMemScript->GetAsNumber();

					if(info.Group >= 0 && info.Group < 100 && info.SubGroup >= 0 && info.SubGroup < 100 && MAP_RANGE(info.Map) != 0)
					{
						lpInfo->RespawnInfo.push_back(info);
					}
					else
					{
						LogAdd(LOG_RED,"[InvasionManager] Invalid map group in %s (Group: %d, SubGroup: %d, Map: %d)",path,info.Group,info.SubGroup,info.Map);
					}
				}
				else if(section == 4)
				{
					INVASION_MONSTER_INFO info;
					info.Group = lpMemScript->GetNumber();
					info.SubGroup = lpMemScript->GetAsNumber();
					info.MonsterClass = lpMemScript->GetAsNumber();
					info.Range = lpMemScript->GetAsNumber();
					info.Count = lpMemScript->GetAsNumber();
					info.Boss = lpMemScript->GetAsNumber();
					info.RegenType = lpMemScript->GetAsNumber();
					info.RegenTime = lpMemScript->GetAsNumber();
					info.ItemBag = lpMemScript->GetAsNumber();
					info.MinUsersToSpawn = lpMemScript->GetAsNumber();

					if(info.Group < 0 || info.Group >= 100 || info.SubGroup < 0 || info.SubGroup >= 100 || info.Count <= 0)
					{
						LogAdd(LOG_RED,"[InvasionManager] Invalid monster rule in %s (Group: %d, SubGroup: %d, Count: %d)",path,info.Group,info.SubGroup,info.Count);
						continue;
					}

					lpInfo->MonsterInfo.push_back(info);
				}
			}
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
		delete lpMemScript;
		return 0;
	}

	delete lpMemScript;

	if(general_count != 1 || lpInfo->Duration <= 0 || lpInfo->StartTime.empty() != 0 || lpInfo->RespawnInfo.empty() != 0 || lpInfo->MonsterInfo.empty() != 0)
	{
		LogAdd(LOG_RED,"[InvasionManager] Incomplete invasion file %s (General: %d, Time: %d, Maps: %d, Monsters: %d)",path,general_count,(int)lpInfo->StartTime.size(),(int)lpInfo->RespawnInfo.size(),(int)lpInfo->MonsterInfo.size());
		lpInfo->Loaded = 0;
		return 0;
	}

	int monster_count = 0;

	for(std::vector<INVASION_MONSTER_INFO>::iterator it=lpInfo->MonsterInfo.begin();it != lpInfo->MonsterInfo.end();it++)
	{
		monster_count += it->Count;
	}

	if(monster_count > MAX_INVASION_MONSTER)
	{
		LogAdd(LOG_RED,"[InvasionManager] Invasion %d exceeds monster capacity (%d/%d)",index,monster_count,MAX_INVASION_MONSTER);
		lpInfo->Loaded = 0;
		return 0;
	}

	lpInfo->Loaded = 1;
	LogAdd(LOG_BLUE,"[InvasionManager] Index %d loaded [%s] (Times: %d, Maps: %d, Rules: %d, Monsters: %d, Active: %d)",index,lpInfo->Name,(int)lpInfo->StartTime.size(),(int)lpInfo->RespawnInfo.size(),(int)lpInfo->MonsterInfo.size(),monster_count,lpInfo->Active);
	return 1;
}

void CInvasionManager::MainProc() // OK
{
	for(int n=0;n < MAX_INVASION;n++)
	{
		INVASION_INFO* lpInfo = &this->m_InvasionInfo[n];

		if(lpInfo->Loaded == 0 || lpInfo->Active == 0 || gServerInfo.m_InvasionManagerSwitch == 0)
		{
			gServerDisplayer.EventInvasion[n] = -1;
			continue;
		}

		if((GetTickCount()-lpInfo->TickCount) < 1000)
		{
			continue;
		}

		lpInfo->TickCount = GetTickCount();
		lpInfo->RemainTime = (int)difftime(lpInfo->TargetTime,time(0));

		if(lpInfo->State == INVASION_STATE_BLANK)
		{
			gServerDisplayer.EventInvasion[n] = -1;
		}
		else if(lpInfo->State == INVASION_STATE_EMPTY)
		{
			gServerDisplayer.EventInvasion[n] = ((lpInfo->RemainTime > 0)?lpInfo->RemainTime:0);
		}
		else
		{
			gServerDisplayer.EventInvasion[n] = 0;
		}

		switch(lpInfo->State)
		{
			case INVASION_STATE_BLANK:
				this->ProcState_BLANK(lpInfo);
				break;
			case INVASION_STATE_EMPTY:
				this->ProcState_EMPTY(lpInfo);
				break;
			case INVASION_STATE_START:
				this->ProcState_START(lpInfo);
				break;
		}
	}
}

void CInvasionManager::ProcState_BLANK(INVASION_INFO* lpInfo) // OK
{
}

void CInvasionManager::ProcState_EMPTY(INVASION_INFO* lpInfo) // OK
{
	if(lpInfo->RemainTime > 0)
	{
		if(lpInfo->ActiveInfoMinAlarm > 0)
		{
			int minute = ((lpInfo->RemainTime%60)==0)?(lpInfo->RemainTime/60):((lpInfo->RemainTime/60)+1);

			if(minute > 0 && minute <= lpInfo->ActiveInfoMinAlarm && minute != lpInfo->LastAlarmMinute)
			{
				lpInfo->LastAlarmMinute = minute;
				this->SendMessage(lpInfo,3,0,0,minute);
			}
		}

		return;
	}

	if(lpInfo->MinUsersToStart > 0 && gObjTotalUser < lpInfo->MinUsersToStart)
	{
		this->SendMessage(lpInfo,5);

		if(lpInfo->ForcedDelay > 0)
		{
			lpInfo->RemainTime = lpInfo->ForcedDelay*60;
			lpInfo->TargetTime = (int)(time(0)+lpInfo->RemainTime);
			lpInfo->LastAlarmMinute = -1;
		}
		else
		{
			this->CheckSync(lpInfo);
		}

		return;
	}

	this->SendMessage(lpInfo,0);
	this->SetState(lpInfo,INVASION_STATE_START);
}

void CInvasionManager::ProcState_START(INVASION_INFO* lpInfo) // OK
{
	if(lpInfo->RemainTime <= 0)
	{
		this->SendMessage(lpInfo,1);
		this->SetState(lpInfo,INVASION_STATE_EMPTY);
	}
}

void CInvasionManager::SetState(INVASION_INFO* lpInfo,int state) // OK
{
	lpInfo->State = state;

	switch(lpInfo->State)
	{
		case INVASION_STATE_BLANK:
			this->SetState_BLANK(lpInfo);
			break;
		case INVASION_STATE_EMPTY:
			this->SetState_EMPTY(lpInfo);
			break;
		case INVASION_STATE_START:
			this->SetState_START(lpInfo);
			break;
	}
}

void CInvasionManager::SetState_BLANK(INVASION_INFO* lpInfo) // OK
{
	this->ClearMonster(lpInfo);
	lpInfo->RemainTime = 0;
	lpInfo->TargetTime = 0;
	lpInfo->LastAlarmMinute = -1;
}

void CInvasionManager::SetState_EMPTY(INVASION_INFO* lpInfo) // OK
{
	this->ClearMonster(lpInfo);
	lpInfo->LastAlarmMinute = -1;
	this->CheckSync(lpInfo);
}

void CInvasionManager::SetState_START(INVASION_INFO* lpInfo) // OK
{
	this->ClearMonster(lpInfo);

	for(std::vector<INVASION_RESPAWN_INFO>::iterator respawn=lpInfo->RespawnInfo.begin();respawn != lpInfo->RespawnInfo.end();respawn++)
	{
		for(std::vector<INVASION_MONSTER_INFO>::iterator monster=lpInfo->MonsterInfo.begin();monster != lpInfo->MonsterInfo.end();monster++)
		{
			if(monster->Group == respawn->Group && monster->SubGroup == respawn->SubGroup)
			{
				this->SetMonster(lpInfo,&(*respawn),&(*monster));
			}
		}
	}

	lpInfo->RemainTime = lpInfo->Duration*60;
	lpInfo->TargetTime = (int)(time(0)+lpInfo->RemainTime);

	LogAdd(LOG_EVENT,"[InvasionManager] Index %d started [%s] (Monsters: %d, Duration: %d minutes)",lpInfo->Index,lpInfo->Name,this->GetMonsterCount(lpInfo),lpInfo->Duration);
}

void CInvasionManager::CheckSync(INVASION_INFO* lpInfo) // OK
{
	if(lpInfo->Loaded == 0 || lpInfo->Active == 0 || lpInfo->StartTime.empty() != 0)
	{
		lpInfo->State = INVASION_STATE_BLANK;
		lpInfo->RemainTime = 0;
		lpInfo->TargetTime = 0;
		return;
	}

	CTime ScheduleTime;
	CScheduleManager ScheduleManager;

	for(std::vector<INVASION_START_TIME>::iterator it=lpInfo->StartTime.begin();it != lpInfo->StartTime.end();it++)
	{
		ScheduleManager.AddSchedule(it->Year,it->Month,it->Day,it->Hour,it->Minute,it->Second,it->DayOfWeek);
	}

	if(ScheduleManager.GetSchedule(&ScheduleTime) == 0)
	{
		lpInfo->State = INVASION_STATE_BLANK;
		lpInfo->RemainTime = 0;
		lpInfo->TargetTime = 0;
		return;
	}

	lpInfo->RemainTime = (int)difftime(ScheduleTime.GetTime(),time(0));
	lpInfo->TargetTime = (int)ScheduleTime.GetTime();
}

int CInvasionManager::GetState(int index) // OK
{
	if(index < 0 || index >= MAX_INVASION)
	{
		return INVASION_STATE_BLANK;
	}

	return this->m_InvasionInfo[index].State;
}

int CInvasionManager::GetRemainTime(int index) // OK
{
	if(index < 0 || index >= MAX_INVASION)
	{
		return 0;
	}

	INVASION_INFO* lpInfo = &this->m_InvasionInfo[index];

	if(lpInfo->Loaded == 0 || lpInfo->Active == 0 || lpInfo->StartTime.empty() != 0)
	{
		return 0;
	}

	CTime ScheduleTime;
	CScheduleManager ScheduleManager;

	for(std::vector<INVASION_START_TIME>::iterator it=lpInfo->StartTime.begin();it != lpInfo->StartTime.end();it++)
	{
		ScheduleManager.AddSchedule(it->Year,it->Month,it->Day,it->Hour,it->Minute,it->Second,it->DayOfWeek);
	}

	if(ScheduleManager.GetSchedule(&ScheduleTime) == 0)
	{
		return 0;
	}

	int remain_time = (int)difftime(ScheduleTime.GetTime(),time(0));
	return (((remain_time%60)==0)?(remain_time/60):((remain_time/60)+1));
}

bool CInvasionManager::AddMonster(INVASION_INFO* lpInfo,int aIndex,int boss,int itemBag) // OK
{
	if(OBJECT_RANGE(aIndex) == 0 || this->GetMonster(lpInfo,aIndex) != 0)
	{
		return 0;
	}

	for(int n=0;n < MAX_INVASION_MONSTER;n++)
	{
		if(OBJECT_RANGE(lpInfo->MonsterIndex[n]) == 0)
		{
			lpInfo->MonsterIndex[n] = aIndex;
			lpInfo->MonsterBoss[n] = boss;
			lpInfo->MonsterItemBag[n] = itemBag;
			return 1;
		}
	}

	return 0;
}

bool CInvasionManager::DelMonster(INVASION_INFO* lpInfo,int aIndex) // OK
{
	int slot = this->GetMonsterSlot(lpInfo,aIndex);

	if(slot < 0)
	{
		return 0;
	}

	lpInfo->MonsterIndex[slot] = -1;
	lpInfo->MonsterBoss[slot] = 0;
	lpInfo->MonsterItemBag[slot] = -1;
	return 1;
}

int* CInvasionManager::GetMonster(INVASION_INFO* lpInfo,int aIndex) // OK
{
	int slot = this->GetMonsterSlot(lpInfo,aIndex);
	return ((slot < 0)?0:&lpInfo->MonsterIndex[slot]);
}

int CInvasionManager::GetMonsterSlot(INVASION_INFO* lpInfo,int aIndex) // OK
{
	if(OBJECT_RANGE(aIndex) == 0)
	{
		return -1;
	}

	for(int n=0;n < MAX_INVASION_MONSTER;n++)
	{
		if(lpInfo->MonsterIndex[n] == aIndex)
		{
			return n;
		}
	}

	return -1;
}

void CInvasionManager::CleanMonster(INVASION_INFO* lpInfo) // OK
{
	for(int n=0;n < MAX_INVASION_MONSTER;n++)
	{
		lpInfo->MonsterIndex[n] = -1;
		lpInfo->MonsterBoss[n] = 0;
		lpInfo->MonsterItemBag[n] = -1;
	}
}

void CInvasionManager::ClearMonster(INVASION_INFO* lpInfo) // OK
{
	for(int n=0;n < MAX_INVASION_MONSTER;n++)
	{
		if(OBJECT_RANGE(lpInfo->MonsterIndex[n]) != 0)
		{
			gObjDel(lpInfo->MonsterIndex[n]);
		}

		lpInfo->MonsterIndex[n] = -1;
		lpInfo->MonsterBoss[n] = 0;
		lpInfo->MonsterItemBag[n] = -1;
	}
}

int CInvasionManager::GetMonsterCount(INVASION_INFO* lpInfo,int bossOnly) // OK
{
	int count = 0;

	for(int n=0;n < MAX_INVASION_MONSTER;n++)
	{
		if(OBJECT_RANGE(lpInfo->MonsterIndex[n]) == 0 || (bossOnly != 0 && lpInfo->MonsterBoss[n] == 0))
		{
			continue;
		}

		LPOBJ lpObj = &gObj[lpInfo->MonsterIndex[n]];

		if(lpObj->Connected != OBJECT_OFFLINE && lpObj->Live != 0)
		{
			count++;
		}
	}

	return count;
}

bool CInvasionManager::GetRandomPosition(INVASION_RESPAWN_INFO* lpInfo,int* ox,int* oy) // OK
{
	if(MAP_RANGE(lpInfo->Map) == 0)
	{
		return 0;
	}

	int min_x = ((lpInfo->X < lpInfo->TX)?lpInfo->X:lpInfo->TX);
	int max_x = ((lpInfo->X > lpInfo->TX)?lpInfo->X:lpInfo->TX);
	int min_y = ((lpInfo->Y < lpInfo->TY)?lpInfo->Y:lpInfo->TY);
	int max_y = ((lpInfo->Y > lpInfo->TY)?lpInfo->Y:lpInfo->TY);

	min_x = ((min_x < 0)?0:((min_x > 255)?255:min_x));
	max_x = ((max_x < 0)?0:((max_x > 255)?255:max_x));
	min_y = ((min_y < 0)?0:((min_y > 255)?255:min_y));
	max_y = ((max_y < 0)?0:((max_y > 255)?255:max_y));

	for(int n=0;n < 100;n++)
	{
		int x = min_x+(GetLargeRand()%((max_x-min_x)+1));
		int y = min_y+(GetLargeRand()%((max_y-min_y)+1));

		if(gMap[lpInfo->Map].CheckAttr(x,y,1) == 0 && gMap[lpInfo->Map].CheckAttr(x,y,4) == 0 && gMap[lpInfo->Map].CheckAttr(x,y,8) == 0)
		{
			(*ox) = x;
			(*oy) = y;
			return 1;
		}
	}

	return 0;
}

void CInvasionManager::SetMonster(INVASION_INFO* lpInfo,INVASION_RESPAWN_INFO* lpRespawnInfo,INVASION_MONSTER_INFO* lpMonsterInfo) // OK
{
	if(lpMonsterInfo->MinUsersToSpawn > 0 && gObjTotalUser < lpMonsterInfo->MinUsersToSpawn)
	{
		return;
	}

	for(int n=0;n < lpMonsterInfo->Count;n++)
	{
		int px = lpRespawnInfo->X;
		int py = lpRespawnInfo->Y;

		if(this->GetRandomPosition(lpRespawnInfo,&px,&py) == 0)
		{
			LogAdd(LOG_RED,"[InvasionManager] No valid position (Index: %d, Map: %d, Group: %d, SubGroup: %d)",lpInfo->Index,lpRespawnInfo->Map,lpRespawnInfo->Group,lpRespawnInfo->SubGroup);
			continue;
		}

		int index = gObjAddMonster(lpRespawnInfo->Map);

		if(OBJECT_RANGE(index) == 0)
		{
			continue;
		}

		LPOBJ lpObj = &gObj[index];
		lpObj->PosNum = -1;
		lpObj->X = px;
		lpObj->Y = py;
		lpObj->TX = px;
		lpObj->TY = py;
		lpObj->OldX = px;
		lpObj->OldY = py;
		lpObj->StartX = px;
		lpObj->StartY = py;
		lpObj->Dir = GetLargeRand()%8;
		lpObj->Map = lpRespawnInfo->Map;

		if(gObjSetMonster(index,lpMonsterInfo->MonsterClass) == 0)
		{
			LogAdd(LOG_RED,"[InvasionManager] Could not spawn monster %d (Index: %d, Map: %d, X: %d, Y: %d)",lpMonsterInfo->MonsterClass,lpInfo->Index,lpRespawnInfo->Map,px,py);
			gObjDel(index);
			continue;
		}

		lpObj->MoveRange = lpMonsterInfo->Range;
		lpObj->DieRegen = 0;
		lpObj->RegenTime = 1;
		lpObj->Attribute = 62;
		lpObj->MaxRegenTime = ((lpMonsterInfo->RegenType == 0)?(lpInfo->Duration*60*1000):(lpMonsterInfo->RegenTime*1000));
		lpObj->LastCheckTick = GetTickCount();

		if(this->AddMonster(lpInfo,index,lpMonsterInfo->Boss,lpMonsterInfo->ItemBag) == 0)
		{
			gObjDel(index);
			continue;
		}

		if(lpInfo->LogAllMonster != 0)
		{
			LogAdd(LOG_EVENT,"[InvasionManager] Index %d spawn (Monster: %d, Map: %d, X: %d, Y: %d, Boss: %d)",lpInfo->Index,lpMonsterInfo->MonsterClass,lpRespawnInfo->Map,px,py,lpMonsterInfo->Boss);
		}

		if(gServerInfo.m_FlyingDragonsSwitch == 1)
		{
			if(lpInfo->Index == 1)
			{
				gDragonMaps.AddFlyingDragons(lpObj->Map,lpInfo->Duration*60,1);
			}
			else if(lpInfo->Index == 2)
			{
				gDragonMaps.AddFlyingDragons(lpObj->Map,lpInfo->Duration*60,3);
			}
		}
	}
}

char* CInvasionManager::GetMessage(INVASION_INFO* lpInfo,int type) // OK
{
	if(type < 0 || type >= MAX_INVASION_MESSAGE_TYPE)
	{
		return 0;
	}

	int language = 1;

	if(lpInfo->Message[type][language][0] != 0)
	{
		return lpInfo->Message[type][language];
	}

	for(int n=0;n < MAX_INVASION_LANGUAGE;n++)
	{
		if(lpInfo->Message[type][n][0] != 0)
		{
			return lpInfo->Message[type][n];
		}
	}

	return 0;
}

void CInvasionManager::SendMessage(INVASION_INFO* lpInfo,int type,LPOBJ lpObj,LPOBJ lpTarget,int value) // OK
{
	char* source = this->GetMessage(lpInfo,type);

	if(source == 0 || source[0] == 0)
	{
		return;
	}

	std::string message = source;
	std::string::size_type position;
	char number[32];

	if(type == 2)
	{
		position = message.find("{}");

		if(position != std::string::npos)
		{
			message.replace(position,2,((lpTarget == 0)?"Unknown":lpTarget->Name));
		}
	}
	else if(type == 3)
	{
		sprintf_s(number,"%d",value);
		position = message.find("{}");

		if(position != std::string::npos)
		{
			message.replace(position,2,number);
		}
	}
	else if(type == 4)
	{
		const char* values[5];
		char x[16];
		char y[16];

		sprintf_s(x,"%d",((lpObj == 0)?0:lpObj->X));
		sprintf_s(y,"%d",((lpObj == 0)?0:lpObj->Y));

		values[0] = ((lpTarget == 0)?"Unknown":lpTarget->Name);
		values[1] = ((lpObj == 0)?"Unknown":gMonsterManager.GetMonsterName(lpObj->Class));
		values[2] = ((lpObj == 0)?"Unknown":gMapManager.GetMapName(lpObj->Map));
		values[3] = x;
		values[4] = y;

		for(int n=0;n < 5;n++)
		{
			position = message.find("{}");

			if(position == std::string::npos)
			{
				break;
			}

			message.replace(position,2,values[n]);
		}
	}

	gNotice.GCNoticeSendToAll(0,0,0,0,0,0,"%s",message.c_str());
}

void CInvasionManager::MonsterDieProc(LPOBJ lpObj,LPOBJ lpTarget) // OK
{
	int aIndex = gObjMonsterGetTopHitDamageUser(lpObj);

	if(OBJECT_RANGE(aIndex) != 0)
	{
		lpTarget = &gObj[aIndex];
	}

	for(int n=0;n < MAX_INVASION;n++)
	{
		INVASION_INFO* lpInfo = &this->m_InvasionInfo[n];

		if(this->GetState(lpInfo->Index) != INVASION_STATE_START)
		{
			continue;
		}

		int slot = this->GetMonsterSlot(lpInfo,lpObj->Index);

		if(slot < 0)
		{
			continue;
		}

		if(lpInfo->MonsterItemBag[slot] >= 0 && lpTarget != 0)
		{
			std::map<int,ITEM_BAG_MANAGER_INFO>::iterator itemBag = gItemBagManager.m_ItemBagManagerInfo.find(lpInfo->MonsterItemBag[slot]);

			if(itemBag != gItemBagManager.m_ItemBagManagerInfo.end())
			{
				itemBag->second.ItemBag.DropItem(lpTarget,lpObj->Map,lpObj->X,lpObj->Y);
			}
			else
			{
				LogAdd(LOG_RED,"[InvasionManager] ItemBag %d not found (Index: %d, Monster: %d)",lpInfo->MonsterItemBag[slot],lpInfo->Index,lpObj->Class);
			}
		}

		if(lpInfo->MonsterBoss[slot] != 0)
		{
			if(this->GetMessage(lpInfo,4) != 0)
			{
				this->SendMessage(lpInfo,4,lpObj,lpTarget);
			}
			else
			{
				this->SendMessage(lpInfo,2,lpObj,lpTarget);
			}

			if(gServerInfo.m_FlyingDragonsKillBossSwitch == 1 && gServerInfo.m_FlyingDragonsSwitch == 1 && (lpInfo->Index == 1 || lpInfo->Index == 2))
			{
				gDragonMaps.FlyingDragonsBossDieProc(lpObj->Map);
			}
		}

		if(lpInfo->MonsterCountMode != 0)
		{
			int boss_only = ((lpInfo->MonsterCountMode == 3 || lpInfo->MonsterCountMode == 4)?1:0);

			if(boss_only == 0 || lpInfo->MonsterBoss[slot] != 0)
			{
				int count = this->GetMonsterCount(lpInfo,boss_only);

				if(lpObj->Live != 0 && count > 0)
				{
					count--;
				}

				BYTE notice_type = ((lpInfo->MonsterCountMode == 1 || lpInfo->MonsterCountMode == 3)?1:0);
				gNotice.GCNoticeSendToAll(notice_type,0,0,0,0,0,"[%s] Monstruos restantes: %d",lpInfo->Name,count);
			}
		}

		if(lpInfo->LogAllMonster != 0)
		{
			LogAdd(LOG_EVENT,"[InvasionManager] Index %d monster killed (Monster: %d, Map: %d, X: %d, Y: %d, Player: %s)",lpInfo->Index,lpObj->Class,lpObj->Map,lpObj->X,lpObj->Y,((lpTarget == 0)?"Unknown":lpTarget->Name));
		}

		break;
	}
}

void CInvasionManager::StartInvasion(int index) // OK
{
	if(index < 0 || index >= MAX_INVASION)
	{
		return;
	}

	INVASION_INFO* lpInfo = &this->m_InvasionInfo[index];

	if(lpInfo->Loaded == 0 || lpInfo->Active == 0)
	{
		LogAdd(LOG_RED,"[Set Invasion Start] Index %d is not loaded or disabled",index);
		return;
	}

	this->ClearMonster(lpInfo);
	lpInfo->State = INVASION_STATE_EMPTY;
	lpInfo->RemainTime = 120;
	lpInfo->TargetTime = (int)(time(0)+lpInfo->RemainTime);
	lpInfo->LastAlarmMinute = -1;

	LogAdd(LOG_EVENT,"[Set Invasion Start] Index %d [%s] in 2 minutes",index,lpInfo->Name);
}
