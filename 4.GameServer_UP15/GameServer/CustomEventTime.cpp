#include "stdafx.h"
#include "CustomEventTime.h"
#include "InvasionManager.h"
#include "Log.h"
#include "ServerDisplayer.h"
#include "User.h"
#include "Util.h"
#include <fstream>
#include <string>

CSauEventTime gSauEventTime;

static std::string TrimEventTimeText(const std::string& text)
{
	size_t first = text.find_first_not_of(" \t\r\n");

	if(first == std::string::npos)
	{
		return "";
	}

	size_t last = text.find_last_not_of(" \t\r\n");
	return text.substr(first,(last-first)+1);
}

CSauEventTime::CSauEventTime()
{
	this->Init();
}

CSauEventTime::~CSauEventTime()
{
}

void CSauEventTime::Init()
{
	this->m_EventTimeInfo.clear();
}

void CSauEventTime::LoadFileXML(char* path)
{
	this->Load(path);
}

void CSauEventTime::Load(char* path)
{
	this->Init();

	std::ifstream file(path);

	if(file.is_open() == false)
	{
		ErrorMessageBox("File %s load fail.",path);
		return;
	}

	std::string line;

	while(std::getline(file,line))
	{
		size_t comment = line.find("//");

		if(comment != std::string::npos)
		{
			line.erase(comment);
		}

		line = TrimEventTimeText(line);

		if(line.empty() != false)
		{
			continue;
		}

		if(_stricmp(line.c_str(),"end") == 0)
		{
			break;
		}

		int page = -1;
		int type = -1;
		int index = -1;

		if(sscanf_s(line.c_str(),"%d %d %d",&page,&type,&index) != 3)
		{
			continue;
		}

		if(page < 1 || page > MAX_CUSTOM_EVENT_TIME_PAGE)
		{
			continue;
		}

		SAU_EVENT_TIME info = { 0 };
		info.Page = page;
		info.Type = type;
		info.Index = index;

		this->m_EventTimeInfo.push_back(info);
	}

	LogAdd(LOG_BLUE,"[EventTime] Loaded %d entries from %s",(int)this->m_EventTimeInfo.size(),path);
}

int CSauEventTime::GetEventTime(int type,int index)
{
	switch(type)
	{
		case 0:
			switch(index)
			{
				case 0:
					return gServerDisplayer.EventBc;
				case 1:
					return gServerDisplayer.EventDs;
				case 2:
					return gServerDisplayer.EventCc;
				case 3:
					return gServerDisplayer.EventIt;
				case 4:
					return gServerDisplayer.EventMoss;
				case 5:
					return gServerDisplayer.EventCryWolf;
				case 6:
					return gServerDisplayer.EventCs;
				case 7:
					return gServerDisplayer.EventCastleDeep;
				case 8:
					return 0; // Raklion/Selupan is available by map state on this source.
				case 9:
					return 0; // Kanturu is shown as available when enabled in the list.
				case 10:
					return 0; // Doppelganger has no ServerDisplayer timer in this source.
				case 11:
					return 0; // Imperial Guardian has no ServerDisplayer timer in this source.
				case 12:
					return gServerDisplayer.EventCustomLottery;
				case 13:
					return gServerDisplayer.EventCustomQuiz;
				case 14:
					return gServerDisplayer.EventCustomBonus;
				case 15:
					return gServerDisplayer.EventDrop;
				case 16:
					return gServerDisplayer.EventKing;
				case 17:
					return gServerDisplayer.EventTvT;
				default:
					return -1;
			}
		case 1:
			if(index >= 0 && index < 30)
			{
				if(gServerDisplayer.EventInvasion[index] >= 0)
				{
					return gServerDisplayer.EventInvasion[index];
				}

				int state = gInvasionManager.GetState(index);

				if(state == INVASION_STATE_START)
				{
					return 0;
				}

				if(state == INVASION_STATE_EMPTY)
				{
					int remain = gInvasionManager.GetRemainTime(index);
					return ((remain > 0) ? (remain*60) : 0);
				}

				return -1;
			}
			break;
		case 3:
			if(index >= 0 && index < 30)
			{
				return gServerDisplayer.EventCustomArena[index];
			}
			break;
		case 4:
			return gServerDisplayer.EventCustomBonus;
	}

	return -1;
}

void CSauEventTime::GetEventEnterInfo(int type,int index,int* enterCount,int* maxUser)
{
	(*enterCount) = 0;
	(*maxUser) = 0;

	if(type != 0)
	{
		return;
	}

	switch(index)
	{
		case 0: // Blood Castle
		case 1: // Devil Square
		case 2: // Chaos Castle
		case 3: // Illusion Temple
		case 10: // Doppelganger
		case 11: // Imperial Guardian
			(*maxUser) = 10;
			break;
	}
}

void CSauEventTime::UserSendClientInfo(int aIndex)
{
	if(gObjIsConnected(aIndex) == false)
	{
		return;
	}

	if(gObj[aIndex].Type != OBJECT_USER)
	{
		return;
	}

	if(gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0 || gObj[aIndex].IsFakeOnline != 0)
	{
		return;
	}

	BYTE send[4096];
	PMSG_SAUEVENT_SEND pMsg = { 0 };

	pMsg.header.set(0xD7,0x41,0);

	int size = sizeof(pMsg);
	pMsg.count = 0;

	for(std::vector<SAU_EVENT_TIME>::iterator it = this->m_EventTimeInfo.begin(); it != this->m_EventTimeInfo.end(); ++it)
	{
		SendEventTime info = { 0 };
		info.Page = it->Page;
		info.Type = it->Type;
		info.Index = it->Index;
		info.Time = this->GetEventTime(info.Type,info.Index);
		info.State = (info.Time < 0) ? 0 : ((info.Time == 0) ? 1 : 2);

		this->GetEventEnterInfo(info.Type,info.Index,&info.EnterCount,&info.MaxUser);

		if((size + (int)sizeof(info)) >= (int)sizeof(send))
		{
			break;
		}

		memcpy(&send[size],&info,sizeof(info));
		size += sizeof(info);
		pMsg.count++;
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send,&pMsg,sizeof(pMsg));

	DataSend(aIndex,send,size);
}

void CSauEventTime::SendInfoItemBag(int aIndex,int BagId)
{
	UNREFERENCED_PARAMETER(aIndex);
	UNREFERENCED_PARAMETER(BagId);
}
