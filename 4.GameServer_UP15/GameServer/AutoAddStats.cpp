#include "stdafx.h"
#include "AutoAddStats.h"
#include "DSProtocol.h"
#include "Notice.h"
#include "ObjectManager.h"
#include "ServerInfo.h"
#include "Util.h"

CAutoAddStats gAutoAddStats;

CAutoAddStats::CAutoAddStats()
{
}

CAutoAddStats::~CAutoAddStats()
{
}

void CAutoAddStats::GCStatusSend(int aIndex)
{
	if(OBJECT_RANGE(aIndex) == 0 || gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_AUTO_ADD_STATS_SEND pMsg;
	pMsg.header.set(0xF3,0xFA,sizeof(pMsg));
	pMsg.ServerEnabled = (gServerInfo.m_AddStatsPanelEnable != 0);
	pMsg.Enabled = lpObj->AutoAddStatsEnabled;
	pMsg.Interval = (WORD)((lpObj->AutoAddStatsInterval < 1) ? 1 : lpObj->AutoAddStatsInterval);
	pMsg.CurrentPoints = lpObj->LevelUpPoint;

	for(int n=0;n < 4;n++)
	{
		pMsg.Percent[n] = lpObj->AutoAddStatsPercent[n];
	}

	DataSend(aIndex,(BYTE*)&pMsg,pMsg.header.size);
}

void CAutoAddStats::CGRequestRecv(PMSG_AUTO_ADD_STATS_RECV* lpMsg,int aIndex)
{
	if(OBJECT_RANGE(aIndex) == 0 || gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpMsg->Mode == 2)
	{
		this->GCStatusSend(aIndex);
		return;
	}

	if(gServerInfo.m_AddStatsPanelEnable == 0)
	{
		gNotice.GCNoticeSend(aIndex,1,0,0,0,0,0,"Auto Add esta deshabilitado en GameServer.");
		this->GCStatusSend(aIndex);
		return;
	}

	if(lpMsg->Mode == 0)
	{
		this->AddFixedStats(lpObj,lpMsg);
	}
	else if(lpMsg->Mode == 1)
	{
		this->SaveAutomaticConfig(lpObj,lpMsg);
	}

	this->GCStatusSend(aIndex);
}

void CAutoAddStats::AddFixedStats(LPOBJ lpObj,PMSG_AUTO_ADD_STATS_RECV* lpMsg)
{
	int* stat[4] = {&lpObj->Strength,&lpObj->Dexterity,&lpObj->Vitality,&lpObj->Energy};
	int add[4] = {0,0,0,0};
	int remaining = lpObj->LevelUpPoint;
	int maxStat = gServerInfo.m_MaxStatPoint[lpObj->AccountLevel];

	for(int n=0;n < 4;n++)
	{
		if(lpMsg->Full[n] != 0)
		{
			continue;
		}

		if(lpMsg->Value[n] > (DWORD)remaining || ((*stat[n])+(int)lpMsg->Value[n]) > maxStat)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"No hay puntos suficientes o el stat supera el maximo.");
			return;
		}

		add[n] = (int)lpMsg->Value[n];
		remaining -= add[n];
	}

	for(int n=0;n < 4;n++)
	{
		if(lpMsg->Full[n] == 0 || remaining <= 0)
		{
			continue;
		}

		int capacity = maxStat-(*stat[n])-add[n];
		if(capacity > 0)
		{
			add[n] += ((capacity > remaining) ? remaining : capacity);
			remaining -= ((capacity > remaining) ? remaining : capacity);
		}
	}

	bool changed = false;
	for(int n=0;n < 4;n++)
	{
		if(add[n] > 0 && gObjectManager.CharacterLevelUpPointAdd(lpObj,n,add[n]) != 0)
		{
			changed = true;
		}
	}

	if(changed != 0)
	{
		GCNewCharacterInfoSend(lpObj);
		GDCharacterInfoSaveSend(lpObj->Index);
	}
}

void CAutoAddStats::SaveAutomaticConfig(LPOBJ lpObj,PMSG_AUTO_ADD_STATS_RECV* lpMsg)
{
	DWORD total = 0;

	for(int n=0;n < 4;n++)
	{
		if(lpMsg->Value[n] > 100)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Cada porcentaje debe estar entre 0 y 100.");
			return;
		}

		total += lpMsg->Value[n];
	}

	if(lpMsg->Enabled != 0 && total != 100)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Los porcentajes deben sumar exactamente 100.");
		return;
	}

	lpObj->AutoAddStatsEnabled = (lpMsg->Enabled != 0);
	lpObj->AutoAddStatsInterval = ((lpMsg->Interval < 1) ? 1 : ((lpMsg->Interval > 400) ? 400 : lpMsg->Interval));
	lpObj->AutoAddStatsLastLevel = lpObj->Level;

	for(int n=0;n < 4;n++)
	{
		lpObj->AutoAddStatsPercent[n] = lpMsg->Value[n];
	}

	GDCharacterInfoSaveSend(lpObj->Index);
	gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Configuracion Auto Add guardada.");
}

void CAutoAddStats::ApplyAutomaticStats(LPOBJ lpObj)
{
	int* stat[4] = {&lpObj->Strength,&lpObj->Dexterity,&lpObj->Vitality,&lpObj->Energy};
	int maxStat = gServerInfo.m_MaxStatPoint[lpObj->AccountLevel];
	int remaining = lpObj->LevelUpPoint;
	int initialPoints = remaining;
	int add[4] = {0,0,0,0};

	for(int n=0;n < 4;n++)
	{
		int capacity = maxStat-(*stat[n]);
		int amount = (initialPoints*(int)lpObj->AutoAddStatsPercent[n])/100;
		if(amount > capacity) amount = capacity;
		if(amount > remaining) amount = remaining;
		if(amount < 0) amount = 0;
		add[n] += amount;
		remaining -= amount;
	}

	while(remaining > 0)
	{
		int activeWeight = 0;
		for(int n=0;n < 4;n++)
		{
			if(lpObj->AutoAddStatsPercent[n] > 0 && ((*stat[n])+add[n]) < maxStat)
			{
				activeWeight += lpObj->AutoAddStatsPercent[n];
			}
		}

		if(activeWeight == 0)
		{
			break;
		}

		bool progress = false;
		int cyclePoints = remaining;

		for(int n=0;n < 4 && remaining > 0;n++)
		{
			if(lpObj->AutoAddStatsPercent[n] == 0 || ((*stat[n])+add[n]) >= maxStat)
			{
				continue;
			}

			int amount = (cyclePoints*(int)lpObj->AutoAddStatsPercent[n])/activeWeight;
			if(amount < 1) amount = 1;

			int capacity = maxStat-(*stat[n])-add[n];
			if(amount > capacity) amount = capacity;
			if(amount > remaining) amount = remaining;

			if(amount > 0)
			{
				add[n] += amount;
				remaining -= amount;
				progress = true;
			}
		}

		if(progress == false)
		{
			break;
		}
	}

	int added = 0;
	for(int n=0;n < 4;n++)
	{
		(*stat[n]) += add[n];
		added += add[n];
	}

	if(added > 0)
	{
		lpObj->LevelUpPoint -= added;
		gObjectManager.CharacterCalcAttribute(lpObj->Index);
		GCNewCharacterInfoSend(lpObj);
		GDCharacterInfoSaveSend(lpObj->Index);
		this->GCStatusSend(lpObj->Index);
	}
}

void CAutoAddStats::MainProc(LPOBJ lpObj)
{
	if(gServerInfo.m_AddStatsPanelEnable == 0 || lpObj->AutoAddStatsEnabled == 0)
	{
		return;
	}

	if(lpObj->AutoAddStatsInterval < 1)
	{
		lpObj->AutoAddStatsInterval = 1;
	}

	if(lpObj->Level < lpObj->AutoAddStatsLastLevel)
	{
		if(gServerInfo.m_ActivateAutoAddWhenReset == 0)
		{
			lpObj->AutoAddStatsEnabled = 0;
		}

		lpObj->AutoAddStatsLastLevel = lpObj->Level;
		GDCharacterInfoSaveSend(lpObj->Index);
		this->GCStatusSend(lpObj->Index);
		return;
	}

	int levelDifference = lpObj->Level-lpObj->AutoAddStatsLastLevel;
	if(levelDifference < lpObj->AutoAddStatsInterval)
	{
		return;
	}

	lpObj->AutoAddStatsLastLevel += (levelDifference/lpObj->AutoAddStatsInterval)*lpObj->AutoAddStatsInterval;

	if(lpObj->LevelUpPoint > 0)
	{
		this->ApplyAutomaticStats(lpObj);
	}
	else
	{
		GDCharacterInfoSaveSend(lpObj->Index);
	}
}
