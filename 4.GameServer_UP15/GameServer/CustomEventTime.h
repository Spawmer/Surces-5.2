#pragma once

#include "Protocol.h"
#include <vector>

#define MAX_CUSTOM_EVENT_TIME_PAGE 9

struct SAU_EVENT_TIME
{
	int Page;
	int Type;
	int Index;
};

struct SendEventTime
{
	int Page;
	int Type;
	int Index;
	int Time;
	int State;
	int EnterCount;
	int MaxUser;
};

struct ITEM_BAG_INFO_SEND
{
	int Index;
	int MinLevel;
	int MaxLevel;
	int Option1;
	int Option2;
	int Option3;
	int NewOption;
	int SetOption;
	int SocketOption;
	int RateDrop;
};

struct PMSG_SAUEVENT_SEND
{
	PSWMSG_HEAD header;
	BYTE count;
};

class CSauEventTime
{
public:
	CSauEventTime();
	virtual ~CSauEventTime();

	void Init();
	void Load(char* path);
	void LoadFileXML(char* path);
	void UserSendClientInfo(int aIndex);
	void SendInfoItemBag(int aIndex,int BagId);

private:
	int GetEventTime(int type,int index);
	void GetEventEnterInfo(int type,int index,int* enterCount,int* maxUser);

private:
	std::vector<SAU_EVENT_TIME> m_EventTimeInfo;
};

extern CSauEventTime gSauEventTime;
