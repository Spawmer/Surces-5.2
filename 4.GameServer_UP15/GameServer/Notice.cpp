// Notice.cpp: implementation of the CNotice class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Notice.h"
#include "MemScript.h"
#include "Util.h"
#include <time.h>

CNotice gNotice;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

static BYTE NoticeFloatToByte(float value)
{
	int result = 0;

	if(value < 0.0f)
	{
		result = 0;
	}
	else if(value <= 1.0f)
	{
		result = (int)(value*255.0f);
	}
	else
	{
		result = (int)value;
	}

	if(result < 0)
	{
		result = 0;
	}
	else if(result > 255)
	{
		result = 255;
	}

	return (BYTE)result;
}

static DWORD NoticeMakeColor(float red,float green,float blue,float alpha)
{
	return (((DWORD)NoticeFloatToByte(alpha)) << 24) | RGB(NoticeFloatToByte(red),NoticeFloatToByte(green),NoticeFloatToByte(blue));
}

CNotice::CNotice() // OK
{
	this->Clear();
	this->m_NoticeValue = 0;
	this->m_NoticeTime = GetTickCount();
	this->m_ScheduleTime = GetTickCount();
}

CNotice::~CNotice() // OK
{

}

void CNotice::Load(char* path) // OK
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

	this->Clear();

	try
	{
		while(true)
		{
			eTokenResult token = lpMemScript->GetToken();

			if(token == TOKEN_END)
			{
				break;
			}

			if(strcmp("end",lpMemScript->GetString()) == 0)
			{
				break;
			}

			if(token == TOKEN_STRING)
			{
				NOTICE_INFO info;

				memset(&info,0,sizeof(info));

				strcpy_s(info.Message,lpMemScript->GetString());

				info.Type = lpMemScript->GetAsNumber();

				info.Count = lpMemScript->GetAsNumber();

				info.Opacity = lpMemScript->GetAsNumber();

				info.Delay = lpMemScript->GetAsNumber();

				info.Color = RGB(lpMemScript->GetAsNumber(),lpMemScript->GetAsNumber(),lpMemScript->GetAsNumber());

				info.Speed = lpMemScript->GetAsNumber();

				info.RepeatTime = lpMemScript->GetAsNumber()*1000;

				this->SetInfo(info);
				continue;
			}

			int section = lpMemScript->GetNumber();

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

				if(section == 0 || section == 3)
				{
					NOTICE_TIME_INFO info;

					memset(&info,0,sizeof(info));

					info.Index = lpMemScript->GetNumber();
					info.StartYear = lpMemScript->GetAsNumber();
					info.StartMonth = lpMemScript->GetAsNumber();
					info.StartDay = lpMemScript->GetAsNumber();
					info.StartDoW = lpMemScript->GetAsNumber();
					info.StartHour = lpMemScript->GetAsNumber();
					info.StartMin = lpMemScript->GetAsNumber();
					info.StartSec = lpMemScript->GetAsNumber();
					info.LastTriggerTime = 0;

					if(section == 0)
					{
						this->SetBasicTimeInfo(info);
					}
					else
					{
						this->SetCustomTimeInfo(info);
					}
				}
				else if(section == 1 || section == 4)
				{
					NOTICE_TEXT_INFO info;

					memset(&info,0,sizeof(info));

					info.Index = lpMemScript->GetNumber();
					strcpy_s(info.Message,lpMemScript->GetAsString());
					info.MapNumber = lpMemScript->GetAsNumber();
					info.AccountLevel = lpMemScript->GetAsNumber();

					if(section == 1)
					{
						info.Type = lpMemScript->GetAsNumber();
						info.Blink = 0;
						info.Background = 0;
						info.Color1 = 1;
						info.Color2 = 2;
						this->SetBasicTextInfo(info);
					}
					else
					{
						info.Type = 15;
						info.Blink = lpMemScript->GetAsNumber();
						info.Background = lpMemScript->GetAsNumber();
						info.Color1 = lpMemScript->GetAsNumber();
						info.Color2 = lpMemScript->GetAsNumber();
						this->SetCustomTextInfo(info);
					}
				}
				else if(section == 2)
				{
					NOTICE_COLOR_INFO info;

					memset(&info,0,sizeof(info));

					info.Active = true;
					info.Index = lpMemScript->GetNumber();
					info.Red = lpMemScript->GetAsFloatNumber();
					info.Green = lpMemScript->GetAsFloatNumber();
					info.Blue = lpMemScript->GetAsFloatNumber();
					info.Alpha = lpMemScript->GetAsFloatNumber();
					info.Color = NoticeMakeColor(info.Red,info.Green,info.Blue,info.Alpha);

					this->SetColorInfo(info);
				}
			}
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

void CNotice::Clear() // OK
{
	memset(this->m_NoticeInfo,0,sizeof(this->m_NoticeInfo));
	memset(this->m_BasicTimeInfo,0,sizeof(this->m_BasicTimeInfo));
	memset(this->m_BasicTextInfo,0,sizeof(this->m_BasicTextInfo));
	memset(this->m_CustomTimeInfo,0,sizeof(this->m_CustomTimeInfo));
	memset(this->m_CustomTextInfo,0,sizeof(this->m_CustomTextInfo));
	memset(this->m_NoticeColorInfo,0,sizeof(this->m_NoticeColorInfo));

	this->m_count = 0;
	this->m_BasicTimeCount = 0;
	this->m_BasicTextCount = 0;
	this->m_CustomTimeCount = 0;
	this->m_CustomTextCount = 0;
	this->m_NoticeValue = 0;
	this->m_NoticeTime = GetTickCount();
	this->m_ScheduleTime = GetTickCount();
}

void CNotice::SetInfo(NOTICE_INFO info) // OK
{
	if(this->m_count < 0 || this->m_count >= MAX_NOTICE)
	{
		return;
	}

	this->m_NoticeInfo[this->m_count++] = info;
}

void CNotice::SetBasicTimeInfo(NOTICE_TIME_INFO info) // OK
{
	if(this->m_BasicTimeCount < 0 || this->m_BasicTimeCount >= MAX_NOTICE_TIME)
	{
		return;
	}

	this->m_BasicTimeInfo[this->m_BasicTimeCount++] = info;
}

void CNotice::SetBasicTextInfo(NOTICE_TEXT_INFO info) // OK
{
	if(this->m_BasicTextCount < 0 || this->m_BasicTextCount >= MAX_NOTICE)
	{
		return;
	}

	this->m_BasicTextInfo[this->m_BasicTextCount++] = info;
}

void CNotice::SetCustomTimeInfo(NOTICE_TIME_INFO info) // OK
{
	if(this->m_CustomTimeCount < 0 || this->m_CustomTimeCount >= MAX_NOTICE_TIME)
	{
		return;
	}

	this->m_CustomTimeInfo[this->m_CustomTimeCount++] = info;
}

void CNotice::SetCustomTextInfo(NOTICE_TEXT_INFO info) // OK
{
	if(this->m_CustomTextCount < 0 || this->m_CustomTextCount >= MAX_NOTICE)
	{
		return;
	}

	this->m_CustomTextInfo[this->m_CustomTextCount++] = info;
}

void CNotice::SetColorInfo(NOTICE_COLOR_INFO info) // OK
{
	if(info.Index < 0 || info.Index >= MAX_NOTICE_COLOR)
	{
		return;
	}

	this->m_NoticeColorInfo[info.Index] = info;
}

void CNotice::MainProc() // OK
{
	if(this->m_count > 0)
	{
		NOTICE_INFO* lpInfo = &this->m_NoticeInfo[this->m_NoticeValue];

		if((GetTickCount()-this->m_NoticeTime) >= ((DWORD)lpInfo->RepeatTime))
		{
			this->m_NoticeValue = (((this->m_NoticeValue+1)>=this->m_count)?0:(this->m_NoticeValue+1));
			this->m_NoticeTime = GetTickCount();
			this->GCNoticeSendToAll(lpInfo->Type,lpInfo->Count,lpInfo->Opacity,lpInfo->Delay,lpInfo->Color,lpInfo->Speed,"%s",lpInfo->Message);
		}
	}

	if((GetTickCount()-this->m_ScheduleTime) < 250)
	{
		return;
	}

	this->m_ScheduleTime = GetTickCount();

	SYSTEMTIME time;
	GetLocalTime(&time);

	DWORD currentTime = (DWORD)::time(0);

	for(int n=0;n < this->m_BasicTimeCount;n++)
	{
		NOTICE_TIME_INFO* lpInfo = &this->m_BasicTimeInfo[n];

		if(lpInfo->LastTriggerTime != currentTime && this->CheckNoticeTime(lpInfo,&time) != 0)
		{
			lpInfo->LastTriggerTime = currentTime;
			this->SendBasicNoticeByIndex(lpInfo->Index);
		}
	}

	for(int n=0;n < this->m_CustomTimeCount;n++)
	{
		NOTICE_TIME_INFO* lpInfo = &this->m_CustomTimeInfo[n];

		if(lpInfo->LastTriggerTime != currentTime && this->CheckNoticeTime(lpInfo,&time) != 0)
		{
			lpInfo->LastTriggerTime = currentTime;
			this->SendCustomNoticeByIndex(lpInfo->Index);
		}
	}
}

void CNotice::SendBasicNoticeByIndex(int index) // OK
{
	for(int n=0;n < this->m_BasicTextCount;n++)
	{
		NOTICE_TEXT_INFO* lpInfo = &this->m_BasicTextInfo[n];

		if(lpInfo->Index != index)
		{
			continue;
		}

		for(int i=OBJECT_START_USER;i < MAX_OBJECT;i++)
		{
			if(this->CheckNoticeTarget(i,lpInfo) != 0)
			{
				this->GCNoticeSend(i,(BYTE)lpInfo->Type,0,0,0,0,0,"%s",lpInfo->Message);
			}
		}
	}
}

void CNotice::SendCustomNoticeByIndex(int index) // OK
{
	for(int n=0;n < this->m_CustomTextCount;n++)
	{
		NOTICE_TEXT_INFO* lpInfo = &this->m_CustomTextInfo[n];

		if(lpInfo->Index != index)
		{
			continue;
		}

		for(int i=OBJECT_START_USER;i < MAX_OBJECT;i++)
		{
			if(this->CheckNoticeTarget(i,lpInfo) != 0)
			{
				this->GCNoticeColorSend(i,lpInfo->Blink,lpInfo->Background,lpInfo->Color1,lpInfo->Color2,"%s",lpInfo->Message);
			}
		}
	}
}

bool CNotice::CheckNoticeTime(NOTICE_TIME_INFO* lpInfo,SYSTEMTIME* lpTime) // OK
{
	if(lpInfo->StartYear != -1 && lpInfo->StartYear != lpTime->wYear)
	{
		return false;
	}

	if(lpInfo->StartMonth != -1 && lpInfo->StartMonth != lpTime->wMonth)
	{
		return false;
	}

	if(lpInfo->StartDay != -1 && lpInfo->StartDay != lpTime->wDay)
	{
		return false;
	}

	if(lpInfo->StartDoW != -1 && lpInfo->StartDoW != (lpTime->wDayOfWeek+1))
	{
		return false;
	}

	if(lpInfo->StartHour != -1 && lpInfo->StartHour != lpTime->wHour)
	{
		return false;
	}

	if(lpInfo->StartMin != -1 && lpInfo->StartMin != lpTime->wMinute)
	{
		return false;
	}

	if(lpInfo->StartSec != -1 && lpInfo->StartSec != lpTime->wSecond)
	{
		return false;
	}

	return true;
}

bool CNotice::CheckNoticeTarget(int aIndex,NOTICE_TEXT_INFO* lpInfo) // OK
{
	if(gObjIsConnectedGP(aIndex) == 0)
	{
		return false;
	}

	if(lpInfo->MapNumber != -1 && gObj[aIndex].Map != lpInfo->MapNumber)
	{
		return false;
	}

	if(lpInfo->AccountLevel != -1 && gObj[aIndex].AccountLevel < lpInfo->AccountLevel)
	{
		return false;
	}

	return true;
}

DWORD CNotice::GetColorByIndex(int index,DWORD DefaultColor) // OK
{
	if(index >= 0 && index < MAX_NOTICE_COLOR && this->m_NoticeColorInfo[index].Active != 0)
	{
		return this->m_NoticeColorInfo[index].Color;
	}

	if((DefaultColor & 0xFF000000) == 0)
	{
		DefaultColor |= 0xFF000000;
	}

	return DefaultColor;
}

void CNotice::GCNoticeSend(int aIndex,BYTE type,BYTE count,BYTE opacity,WORD delay,DWORD color,BYTE speed,char* message,...) // OK
{
	char buff[256] = {0};

	va_list arg;
	va_start(arg,message);
	vsprintf_s(buff,message,arg);
	va_end(arg);

	int size = strlen(buff);

	size = ((size>MAX_MESSAGE_SIZE)?MAX_MESSAGE_SIZE:size);

	PMSG_NOTICE_SEND pMsg;

	pMsg.header.set(0x0D,(sizeof(pMsg)-(sizeof(pMsg.message)-(size+1))));

	pMsg.type = type;

	pMsg.count = count;

	pMsg.opacity = opacity;

	pMsg.delay = delay;

	pMsg.color = color;

	pMsg.speed = speed;

	memcpy(pMsg.message,buff,size);

	pMsg.message[size] = 0;

	DataSend(aIndex,(BYTE*)&pMsg,pMsg.header.size);
}

void CNotice::GCNoticeSendToAll(BYTE type,BYTE count,BYTE opacity,WORD delay,DWORD color,BYTE speed,char* message,...) // OK
{
	char buff[256] = {0};

	va_list arg;
	va_start(arg,message);
	vsprintf_s(buff,message,arg);
	va_end(arg);

	int size = strlen(buff);

	size = ((size>MAX_MESSAGE_SIZE)?MAX_MESSAGE_SIZE:size);

	PMSG_NOTICE_SEND pMsg;

	pMsg.header.set(0x0D,(sizeof(pMsg)-(sizeof(pMsg.message)-(size+1))));

	pMsg.type = type;

	pMsg.count = count;

	pMsg.opacity = opacity;

	pMsg.delay = delay;

	pMsg.color = color;

	pMsg.speed = speed;

	memcpy(pMsg.message,buff,size);

	pMsg.message[size] = 0;

	for(int n=OBJECT_START_USER;n < MAX_OBJECT;n++)
	{
		if(gObjIsConnectedGP(n) != 0)
		{
			DataSend(n,(BYTE*)&pMsg,pMsg.header.size);
		}
	}

	gServerDisplayer.LogAddTextGlobal(LOG_BLUE,buff,strlen(buff));
}

void CNotice::GCNoticeColorSend(int aIndex,int blink,int background,int color1,int color2,char* message,...) // OK
{
	char buff[256] = {0};

	va_list arg;
	va_start(arg,message);
	vsprintf_s(buff,message,arg);
	va_end(arg);

	DWORD color = this->GetColorByIndex(color1,(0xFF000000 | RGB(255,200,80)));
	BYTE count = 1;
	BYTE opacity = (BYTE)((background >= 0 && background < MAX_NOTICE_COLOR && this->m_NoticeColorInfo[background].Active != 0)?NoticeFloatToByte(this->m_NoticeColorInfo[background].Alpha):0);
	BYTE speed = 25;

	if(blink > 1 && blink <= 30)
	{
		count = (BYTE)blink;
	}

	this->GCNoticeSend(aIndex,15,count,opacity,0,color,speed,"%s",buff);
}

void CNotice::GCNoticeColorSendToAll(int blink,int background,int color1,int color2,char* message,...) // OK
{
	char buff[256] = {0};

	va_list arg;
	va_start(arg,message);
	vsprintf_s(buff,message,arg);
	va_end(arg);

	DWORD color = this->GetColorByIndex(color1,(0xFF000000 | RGB(255,200,80)));
	BYTE count = 1;
	BYTE opacity = (BYTE)((background >= 0 && background < MAX_NOTICE_COLOR && this->m_NoticeColorInfo[background].Active != 0)?NoticeFloatToByte(this->m_NoticeColorInfo[background].Alpha):0);
	BYTE speed = 25;

	if(blink > 1 && blink <= 30)
	{
		count = (BYTE)blink;
	}

	this->GCNoticeSendToAll(15,count,opacity,0,color,speed,"%s",buff);
}

// SCF BOT 
void CNotice::NewMessageDevTeam(int aIndex,char* message,...) // OK
{
	char buff[256] = {0};

	va_list arg;
	va_start(arg,message);
	vsprintf_s(buff,message,arg);
	va_end(arg);

	int size = strlen(buff);

	size = ((size>MAX_MESSAGE_SIZE)?MAX_MESSAGE_SIZE:size);

	PMSG_NOTICE_DEV_SEND pMsg;

	pMsg.header.set(0x00,(sizeof(pMsg)-(sizeof(pMsg.message)-(size+1))));

	memcpy(pMsg.message,buff,size);

	pMsg.message[size] = 0;

	DataSend(aIndex,(BYTE*)&pMsg,pMsg.header.size);

}

void CNotice::NewNoticeSend(int aIndex,BYTE count,BYTE opacity,WORD delay,DWORD color,BYTE speed,char* message,...) // OK
{
	char buff[256] = {0};

	va_list arg;
	va_start(arg,message);
	vsprintf_s(buff,message,arg);
	va_end(arg);

	int size = strlen(buff);

	size = ((size>MAX_MESSAGE_SIZE)?MAX_MESSAGE_SIZE:size);

	PMSG_NOTICE_SEND_NEW pMsg;

	pMsg.header.set(0x00,(sizeof(pMsg)-(sizeof(pMsg.message)-(size+1))));

	pMsg.count = count;

	pMsg.opacity = opacity;

	pMsg.delay = delay;

	pMsg.color = color;

	pMsg.speed = speed;

	memcpy(pMsg.message,buff,size);

	pMsg.message[size] = 0;

	DataSend(aIndex,(BYTE*)&pMsg,pMsg.header.size);
}
