#pragma once

#include "Protocol.h"
#include "EventTimeInfo.h"
#include <vector>

class SauEventTime
{
public:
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

	struct PMSG_SAUEVENT_SEND
	{
		PSWMSG_HEAD header;
		BYTE count;
	};

	struct ITEM_BAG_INFO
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

public:
	SauEventTime();
	virtual ~SauEventTime();

	void Init();
	void Load();
	void Load(char* path);
	void LoadEncoded(EVENT_TIME_NAME_INFO* nameInfo,int nameCount,EVENT_TIME_PAGE_INFO* pageInfo,int pageCount,EVENT_TIME_TOOLTIP_LINK_INFO* linkInfo,int linkCount,EVENT_TIME_TOOLTIP_TEXT_INFO* textInfo,int textCount);
	void ReloadEncoded();
	void RecvListEventTime(BYTE* Recv);
	void RecvListItem(BYTE* Recv);
	void OpenSauEvent();
	void DrawSauEventTime();
	void UpdateTime();

private:
	const char* GetEventName(int type,int index);
	const EVENT_TIME_PAGE_INFO* GetPageInfo(int page);
	int GetTooltipIndex(int type,int index);
	int GetMaxPage();
	DWORD GetTooltipColor(int color);
	DWORD GetTimeColor(int time);
	const char* FormatTime(int time);
	void DrawTooltip(float x,float y,int tooltipIndex);

private:
	std::vector<SendEventTime> m_ListEventTime;
	std::vector<ITEM_BAG_INFO> m_ListItemBag;
	std::vector<EVENT_TIME_NAME_INFO> m_EventNameInfo;
	std::vector<EVENT_TIME_PAGE_INFO> m_PageInfo;
	std::vector<EVENT_TIME_TOOLTIP_LINK_INFO> m_TooltipLinkInfo;
	std::vector<EVENT_TIME_TOOLTIP_TEXT_INFO> m_TooltipTextInfo;
	int m_CurrentPage;
	bool m_Loaded;
	DWORD m_Tick;
};

extern SauEventTime gSauEventTime;
