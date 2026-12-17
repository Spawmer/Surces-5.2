// Notice.h: interface for the CNotice class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "Protocol.h"

#define MAX_NOTICE 100
#define MAX_NOTICE_COLOR 256
#define MAX_NOTICE_TIME 512

//**********************************************//
//************ GameServer -> Client ************//
//**********************************************//

struct PMSG_NOTICE_SEND
{
	PBMSG_HEAD header; // C1:0D
	BYTE type;
	BYTE count;
	BYTE opacity;
	WORD delay;
	DWORD color;
	BYTE speed;
	char message[256];
};

struct PMSG_NOTICE_SEND_NEW
{
	PBMSG_HEAD header; // C1:00
	
	BYTE count;
	BYTE opacity;
	WORD delay;
	DWORD color;
	BYTE speed;
	char message[256];
};

struct PMSG_NOTICE_DEV_SEND
{
	PBMSG_HEAD header; // C1:00
	char message[256];
};

//**********************************************//
//**********************************************//
//**********************************************//

struct NOTICE_INFO
{
	char Message[128];
	int Type;
	int Count;
	int Opacity;
	int Delay;
	int Color;
	int Speed;
	int RepeatTime;
};

struct NOTICE_TIME_INFO
{
	int Index;
	int StartYear;
	int StartMonth;
	int StartDay;
	int StartDoW;
	int StartHour;
	int StartMin;
	int StartSec;
	DWORD LastTriggerTime;
};

struct NOTICE_COLOR_INFO
{
	bool Active;
	int Index;
	float Red;
	float Green;
	float Blue;
	float Alpha;
	DWORD Color;
};

struct NOTICE_TEXT_INFO
{
	int Index;
	char Message[128];
	int MapNumber;
	int AccountLevel;
	int Type;
	int Blink;
	int Background;
	int Color1;
	int Color2;
};

class CNotice
{
public:
	CNotice();
	virtual ~CNotice();
	void Load(char* path);
	void SetInfo(NOTICE_INFO info);
	void SetBasicTimeInfo(NOTICE_TIME_INFO info);
	void SetBasicTextInfo(NOTICE_TEXT_INFO info);
	void SetCustomTimeInfo(NOTICE_TIME_INFO info);
	void SetCustomTextInfo(NOTICE_TEXT_INFO info);
	void SetColorInfo(NOTICE_COLOR_INFO info);
	void MainProc();
	void GCNoticeSend(int aIndex,BYTE type,BYTE count,BYTE opacity,WORD delay,DWORD color,BYTE speed,char* message,...);
	void GCNoticeSendToAll(BYTE type,BYTE count,BYTE opacity,WORD delay,DWORD color,BYTE speed,char* message,...);
	void GCNoticeColorSend(int aIndex,int blink,int background,int color1,int color2,char* message,...);
	void GCNoticeColorSendToAll(int blink,int background,int color1,int color2,char* message,...);
	void CNotice::NewMessageDevTeam(int aIndex,char* message,...);
	void NewNoticeSend(int aIndex,BYTE count,BYTE opacity,WORD delay,DWORD color,BYTE speed,char* message,...);
private:
	void Clear();
	void SendBasicNoticeByIndex(int index);
	void SendCustomNoticeByIndex(int index);
	bool CheckNoticeTime(NOTICE_TIME_INFO* lpInfo,SYSTEMTIME* lpTime);
	bool CheckNoticeTarget(int aIndex,NOTICE_TEXT_INFO* lpInfo);
	DWORD GetColorByIndex(int index,DWORD DefaultColor);
	NOTICE_INFO m_NoticeInfo[MAX_NOTICE];
	NOTICE_TIME_INFO m_BasicTimeInfo[MAX_NOTICE_TIME];
	NOTICE_TEXT_INFO m_BasicTextInfo[MAX_NOTICE];
	NOTICE_TIME_INFO m_CustomTimeInfo[MAX_NOTICE_TIME];
	NOTICE_TEXT_INFO m_CustomTextInfo[MAX_NOTICE];
	NOTICE_COLOR_INFO m_NoticeColorInfo[MAX_NOTICE_COLOR];
	int m_count;
	int m_BasicTimeCount;
	int m_BasicTextCount;
	int m_CustomTimeCount;
	int m_CustomTextCount;
	int m_NoticeValue;
	DWORD m_NoticeTime;
	DWORD m_ScheduleTime;
};

extern CNotice gNotice;
