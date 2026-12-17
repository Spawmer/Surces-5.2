#pragma once

#include "Protocol.h"
#include "User.h"

struct PMSG_AUTO_ADD_STATS_RECV
{
	PSBMSG_HEAD header; // C1:F3:FA
	BYTE Mode; // 0=fixed points, 1=automatic percentages, 2=request status
	BYTE Enabled;
	WORD Interval;
	DWORD Value[4];
	BYTE Full[4];
};

struct PMSG_AUTO_ADD_STATS_SEND
{
	PSBMSG_HEAD header; // C1:F3:FA
	BYTE ServerEnabled;
	BYTE Enabled;
	WORD Interval;
	DWORD Percent[4];
	DWORD CurrentPoints;
};

class CAutoAddStats
{
public:
	CAutoAddStats();
	virtual ~CAutoAddStats();

	void CGRequestRecv(PMSG_AUTO_ADD_STATS_RECV* lpMsg,int aIndex);
	void GCStatusSend(int aIndex);
	void MainProc(LPOBJ lpObj);

private:
	void AddFixedStats(LPOBJ lpObj,PMSG_AUTO_ADD_STATS_RECV* lpMsg);
	void SaveAutomaticConfig(LPOBJ lpObj,PMSG_AUTO_ADD_STATS_RECV* lpMsg);
	void ApplyAutomaticStats(LPOBJ lpObj);
};

extern CAutoAddStats gAutoAddStats;
