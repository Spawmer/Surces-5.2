// Command.cpp: implementation of the CCommand class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Command.h"
#include "CashShop.h"
#include "CommandManager.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "GuildClass.h"
#include "ItemBagManager.h"
#include "Log.h"
#include "Map.h"
#include "MemScript.h"
#include "Message.h"
#include "Notice.h"
#include "Protocol.h"
#include "Util.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

CCommand gCommand;

static std::string CommandTrim(const std::string& value)
{
	size_t start = value.find_first_not_of(" \t\r\n");
	if(start == std::string::npos)
	{
		return "";
	}

	size_t end = value.find_last_not_of(" \t\r\n");
	return value.substr(start,(end-start)+1);
}

static std::string CommandUnquote(std::string value)
{
	value = CommandTrim(value);

	if(value.size() >= 2 && ((value[0] == '"' && value[value.size()-1] == '"') || (value[0] == '\'' && value[value.size()-1] == '\'')))
	{
		value = value.substr(1,value.size()-2);
	}

	return value;
}

static bool CommandFileExists(char* path)
{
	return (GetFileAttributes(path) != INVALID_FILE_ATTRIBUTES);
}

static bool CommandLooksLikeMSPro(char* path)
{
	std::ifstream file(path);

	if(file.is_open() == false)
	{
		return false;
	}

	std::string line;

	while(std::getline(file,line))
	{
		line = CommandTrim(line);

		if(line.empty() != false || line.find("//") == 0)
		{
			continue;
		}

		if(line.size() > 2 && line[0] == '[')
		{
			return true;
		}

		if(line.find("Syntax") != std::string::npos && line.find("=") != std::string::npos)
		{
			return true;
		}

		return false;
	}

	return false;
}

static void CommandParseIntList(const char* value,int* out,int count,int defaultValue)
{
	for(int n=0;n < count;n++)
	{
		out[n] = defaultValue;
	}

	if(value == 0 || value[0] == 0)
	{
		return;
	}

	std::string data = CommandUnquote(value);
	std::replace(data.begin(),data.end(),';',',');

	std::stringstream stream(data);
	std::string part;
	int index = 0;
	int lastValue = defaultValue;

	while(std::getline(stream,part,',') && index < count)
	{
		part = CommandTrim(part);

		if(part.empty() == false)
		{
			lastValue = atoi(part.c_str());
		}

		out[index++] = lastValue;
	}

	for(;index < count;index++)
	{
		out[index] = lastValue;
	}
}

static bool CommandGetProfileString(char* section,char* key,char* path,char* out,int size)
{
	out[0] = 0;

	GetPrivateProfileString(section,key,"",out,size,path);

	std::string value = CommandUnquote(out);

	strcpy_s(out,size,value.c_str());

	return (out[0] != 0);
}

static int CommandGetProfileInt(char* section,char* key,int defaultValue,char* path)
{
	char value[256] = {0};

	if(CommandGetProfileString(section,key,path,value,sizeof(value)) == false)
	{
		return defaultValue;
	}

	return atoi(value);
}

static void CommandReadProfileIntArray(char* section,char* key,char* path,int* out,int count,int defaultValue)
{
	char value[512] = {0};

	if(CommandGetProfileString(section,key,path,value,sizeof(value)) == false)
	{
		for(int n=0;n < count;n++)
		{
			out[n] = defaultValue;
		}

		return;
	}

	CommandParseIntList(value,out,count,defaultValue);
}

static int CommandReadProfileIntSingleOrArray(char* section,char* key,char* path,int* out,int count,int defaultValue)
{
	char value[512] = {0};

	if(CommandGetProfileString(section,key,path,value,sizeof(value)) == false)
	{
		for(int n=0;n < count;n++)
		{
			out[n] = defaultValue;
		}

		return 0;
	}

	CommandParseIntList(value,out,count,defaultValue);
	return 1;
}

static int CommandReadMSProIntToken(const std::string& token,int defaultValue)
{
	std::string value = CommandTrim(token);

	if(value == "*")
	{
		return defaultValue;
	}

	return atoi(value.c_str());
}

static std::vector<std::string> CommandTokenizeDataLine(std::string line)
{
	size_t comment = line.find("//");

	if(comment != std::string::npos)
	{
		line = line.substr(0,comment);
	}

	std::vector<std::string> tokens;
	std::string token;
	bool quote = false;

	for(size_t n=0;n < line.size();n++)
	{
		char ch = line[n];

		if(ch == '"')
		{
			quote = !quote;
			continue;
		}

		if(quote == false && (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'))
		{
			if(token.empty() == false)
			{
				tokens.push_back(token);
				token.clear();
			}
		}
		else
		{
			token.push_back(ch);
		}
	}

	if(token.empty() == false)
	{
		tokens.push_back(token);
	}

	return tokens;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCommand::CCommand() // OK
{
	memset(this->m_DefaultCommand,0,sizeof(this->m_DefaultCommand));

	this->m_CommandInfo.clear();
	this->m_PKClearInfo.clear();
	this->m_PostItemBlockedMap.clear();
	this->m_PostItemRequirement.clear();
	this->m_MarryPosition.clear();
	this->m_MarryReward.clear();
	this->m_MarryDivorceRequirement.clear();
	this->m_MarryTraceBlock.clear();
	this->m_MarryTraceRequirement.clear();

	this->m_PostItemLoaded = 0;
	this->m_PostItemSendAllServers = 0;
	this->m_PostItemDelay = 0;
	this->m_MarryLoaded = 0;
	this->m_MarryEnable = 0;
	this->m_MarryLog = 0;
	this->m_MarryNoticeAllMarry = 0;
	this->m_MarryNoticeAllDivorce = 0;
	this->m_MarrySingleMsgSend = 1;
	this->m_MarryMarryMsgSend = 1;
	this->m_MarryDivorceMsgSend = 1;
	this->m_MarryDivorceNormalDays = 0;
	this->m_MarryDivorceForceDays = 0;

	for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
	{
		this->m_PostItemEnable[n] = 1;
	}

	memset(this->m_PostItemDelayTick,0,sizeof(this->m_PostItemDelayTick));
}

CCommand::~CCommand() // OK
{

}

void CCommand::InitCommandInfo(COMMAND_LIST* lpInfo,int index,int code,char* command)
{
	memset(lpInfo,0,sizeof(COMMAND_LIST));

	lpInfo->Index = index;
	lpInfo->Code = code;

	strcpy_s(lpInfo->Command,command);

	for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
	{
		lpInfo->Enable[n] = 1;
		lpInfo->Money[n] = 0;
		lpInfo->MinLevel[n] = 0;
		lpInfo->MaxLevel[n] = 0;
		lpInfo->MinReset[n] = 0;
		lpInfo->MaxReset[n] = 0;
		lpInfo->MinMasterReset[n] = 0;
		lpInfo->MaxMasterReset[n] = 0;
		lpInfo->Delay[n] = 0;
		lpInfo->GameMaster[n] = 0;
		lpInfo->OnlyGuildMaster[n] = 0;
		lpInfo->OnlySafeZone[n] = 0;
		lpInfo->AllowPK[n] = -1;
		lpInfo->Coin1[n] = 0;
		lpInfo->Coin2[n] = 0;
		lpInfo->Coin3[n] = 0;
		lpInfo->Ruud[n] = 0;
		lpInfo->ValueLimit[n] = -1;
		lpInfo->ResetAutoEnable[n] = 0;
	}

	for(int n=0;n < COMMAND_MAX_CLASS;n++)
	{
		lpInfo->AllowClass[n] = 1;
	}

	lpInfo->PostSendAllServers = 0;
	lpInfo->PostShowServerName = 0;
	lpInfo->PostBG_RGBA[0] = 255;
	lpInfo->PostBG_RGBA[1] = 255;
	lpInfo->PostBG_RGBA[2] = 255;
	lpInfo->PostBG_RGBA[3] = 255;
	lpInfo->PostFont_RGBA[0] = 255;
	lpInfo->PostFont_RGBA[1] = 255;
	lpInfo->PostFont_RGBA[2] = 255;
	lpInfo->PostFont_RGBA[3] = 255;
}

void CCommand::InsertCommandInfo(COMMAND_LIST info,int key)
{
	this->m_CommandInfo[key] = info;
}

void CCommand::Load(char* path) // OK
{
	this->m_CommandInfo.clear();

	if(CommandLooksLikeMSPro(path) != false)
	{
		this->LoadMSPro(path);
	}
	else
	{
		this->LoadLegacy(path);
	}
}

void CCommand::LoadLegacy(char* path) // OK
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

	try
	{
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

			COMMAND_LIST info;

			int index = lpMemScript->GetNumber();

			char command[128] = {0};
			strcpy_s(command,lpMemScript->GetAsString());

			this->InitCommandInfo(&info,index,index+1,command);

			info.Enable[0] = lpMemScript->GetAsNumber();
			info.Enable[1] = lpMemScript->GetAsNumber();
			info.Enable[2] = lpMemScript->GetAsNumber();
			info.Enable[3] = lpMemScript->GetAsNumber();

			info.Money[0] = lpMemScript->GetAsNumber();
			info.Money[1] = lpMemScript->GetAsNumber();
			info.Money[2] = lpMemScript->GetAsNumber();
			info.Money[3] = lpMemScript->GetAsNumber();

			info.MinLevel[0] = lpMemScript->GetAsNumber();
			info.MinLevel[1] = lpMemScript->GetAsNumber();
			info.MinLevel[2] = lpMemScript->GetAsNumber();
			info.MinLevel[3] = lpMemScript->GetAsNumber();

			info.MaxLevel[0] = lpMemScript->GetAsNumber();
			info.MaxLevel[1] = lpMemScript->GetAsNumber();
			info.MaxLevel[2] = lpMemScript->GetAsNumber();
			info.MaxLevel[3] = lpMemScript->GetAsNumber();

			info.MinReset[0] = lpMemScript->GetAsNumber();
			info.MinReset[1] = lpMemScript->GetAsNumber();
			info.MinReset[2] = lpMemScript->GetAsNumber();
			info.MinReset[3] = lpMemScript->GetAsNumber();

			info.MaxReset[0] = lpMemScript->GetAsNumber();
			info.MaxReset[1] = lpMemScript->GetAsNumber();
			info.MaxReset[2] = lpMemScript->GetAsNumber();
			info.MaxReset[3] = lpMemScript->GetAsNumber();

			int delay = lpMemScript->GetAsNumber();
			int gameMaster = lpMemScript->GetAsNumber();
			int coin1 = lpMemScript->GetAsNumber();
			int coin2 = lpMemScript->GetAsNumber();
			int coin3 = lpMemScript->GetAsNumber();

			for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
			{
				info.Delay[n] = delay;
				info.GameMaster[n] = gameMaster;
				info.Coin1[n] = coin1;
				info.Coin2[n] = coin2;
				info.Coin3[n] = coin3;
			}

			this->InsertCommandInfo(info,info.Index);
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	LogAdd(LOG_BLUE,"[Command] Loaded legacy command file (%s) Commands: %d",path,(int)this->m_CommandInfo.size());

	delete lpMemScript;
}

void CCommand::LoadMSPro(char* path) // OK
{
	struct COMMAND_SECTION_MAP
	{
		char Section[48];
		int Code;
	};

	static COMMAND_SECTION_MAP sectionMap[] =
	{
		{"MOVE",COMMAND_MOVE},
		{"POST",COMMAND_POST},
		{"ADDSTR",COMMAND_ADD_POINT1},
		{"ADDAGI",COMMAND_ADD_POINT2},
		{"ADDVIT",COMMAND_ADD_POINT3},
		{"ADDENE",COMMAND_ADD_POINT4},
		{"ADDCMD",COMMAND_ADD_POINT5},
		{"PKCLEAR",COMMAND_PK_CLEAR},
		{"MONEY",COMMAND_MONEY},
		{"EVO",COMMAND_CHANGE},
		{"WARE",COMMAND_WARE},
		{"RESET",COMMAND_RESET},
		{"GMMOVE",COMMAND_GM_MOVE},
		{"GMPOST",COMMAND_GM_POST},
		{"TRACK",COMMAND_TRACK},
		{"TRACE",COMMAND_TRACE},
		{"DISCONNECT",COMMAND_DISCONNECT},
		{"FIREWORKS",COMMAND_FIREWORKS},
		{"MAKE",COMMAND_MAKE},
		{"SKIN",COMMAND_SKIN},
		{"SET_MONEY",COMMAND_SET_MONEY},
		{"SET_LEVEL",COMMAND_SET_LEVEL},
		{"NOTICE",COMMAND_NOTICE},
		{"MASTERRESET",COMMAND_MASTER_RESET},
		{"GUILD_WAR",COMMAND_GUILD_WAR},
		{"BATTLE_SOCCER",COMMAND_BATTLE_SOCCER},
		{"REQUEST",COMMAND_REQUEST},
		{"HIDE",COMMAND_HIDE},
		{"KING_OF_MU",COMMAND_REI},
		{"CLEARINVENTORY",COMMAND_CLEAR_INVENTORY},
		{"SET_VIP",COMMAND_SETVIP},
		{"MARRY_PROPOSE",COMMAND_MARRY},
		{"OPENWARE",COMMAND_OPENWAREHOUSE},
		{"CHANGECLASS",COMMAND_CHANGECLASS},
		{"REWARD_COINS",COMMAND_REWARD},
		{"REWARD_COINSALL",COMMAND_REWARDALL},
		{"RELOAD",COMMAND_RELOAD},
		{"BAN_CHARACTER",COMMAND_BLOCCHAR},
		{"BAN_ACCOUNT",COMMAND_BLOCACC},
		{"RENAME_CHARACTER",COMMAND_RENAME},
		{"INFO",COMMAND_INF},
		{"START_GMEVENT",COMMAND_EVENTSTART},
		{"START_GMEVENT_JOIN",COMMAND_EVENTSTARTJOIN},
		{"START_RUN_AND_CATCH",COMMAND_EVENTGET},
		{"EVENT_JOIN",COMMAND_EVENTGETJOIN},
		{"START_HIDE_AND_SEEK_ESCAPE",COMMAND_EVENTESC},
		{"MAKE_SET",COMMAND_MAKESET},
		{"DROP",COMMAND_DROP},
		{"QUEST",COMMAND_QUEST},
		{"GIFT",COMMAND_GIFT},
		{"START_ROULETTE",COMMAND_EVENTROULETTE},
		{"READD",COMMAND_READD},
		{"QUIZ_RESP",COMMAND_QUIZ},
		{"PICK",COMMAND_PICK},
		{"HELPER",COMMAND_HELPER},
		{"READD_SKILLTREE",COMMAND_REMASTER},
		{"START_BC",COMMAND_STARTBC},
		{"START_DS",COMMAND_STARTDS},
		{"START_CC",COMMAND_STARTCC},
		{"START_IT",COMMAND_STARTIT},
		{"DISABLE_PVP",COMMAND_DISABLEPVP},
		{"LOCK",COMMAND_LOCK},
		{"UNLOCK",COMMAND_UNLOCK},
		{"STORE",COMMAND_CUSTOM_STORE},
		{"OFFSTORE",COMMAND_CUSTOM_OFFSTORE},
		{"ATTACK",COMMAND_CUSTOM_ATTACK},
		{"OFFATTACK",COMMAND_CUSTOM_OFFATTACK},
		{"MOVEALL",COMMAND_MOVEALL},
		{"MOVEGUILD",COMMAND_MOVEGUILD},
		{"START_PVP",COMMAND_PVP},
		{"START_KILLALL",COMMAND_KILLALL},
		{"START_TVT",COMMAND_STARTTVT},
		{"SPOT",COMMAND_SPOT},
		{"SET_COIN",COMMAND_SETCOIN},
		{"JEWEL_PACK",COMMAND_PACK},
		{"JEWEL_UNPACK",COMMAND_UNPACK},
		{"START_QUIZ",COMMAND_STARTQUIZ},
		{"START_EVENT_DROP",COMMAND_STARTDROP},
		{"START_KING_OF_MU",COMMAND_STARTKING},
		{"START_INVASION",COMMAND_STARTINVASION},
		{"START_CUSTOM_ARENA",COMMAND_STARTARENA},
		{"AUTOHP",COMMAND_AUTOHP},
		{"MARRY_DIVORCE",COMMAND_MARRY_DIVORCE},
		{"MARRY_FORCEDIVORCE",COMMAND_MARRY_FORCEDIVORCE},
		{"TRACE_MARRY",COMMAND_TRACE_MARRY},
		{"MARRY_ACCEPT",COMMAND_MARRY_ACCEPT},
		{"NCRELOAD",COMMAND_NCRELOAD},
		{"SET_PARTY",COMMAND_SET_PARTY},
		{"JOIN_PARTY",COMMAND_JOIN_PARTY},
	};

	int loaded = 0;
	int unsupported = 0;

	for(int n=0;n < (int)(sizeof(sectionMap)/sizeof(sectionMap[0]));n++)
	{
		char syntax[128] = {0};

		if(CommandGetProfileString(sectionMap[n].Section,"Syntax",path,syntax,sizeof(syntax)) == false)
		{
			continue;
		}

		COMMAND_LIST info;

		this->InitCommandInfo(&info,sectionMap[n].Code-1,sectionMap[n].Code,syntax);

		CommandReadProfileIntArray(sectionMap[n].Section,"Enable",path,info.Enable,MAX_ACCOUNT_LEVEL,1);
		CommandReadProfileIntArray(sectionMap[n].Section,"OnlyGuildMaster",path,info.OnlyGuildMaster,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"OnlySafeZone",path,info.OnlySafeZone,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"OnlyGameMaster",path,info.GameMaster,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"Delay",path,info.Delay,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"MinLevel",path,info.MinLevel,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"MaxLevel",path,info.MaxLevel,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"MinReset",path,info.MinReset,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"MaxReset",path,info.MaxReset,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"MinMasterReset",path,info.MinMasterReset,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"MaxMasterReset",path,info.MaxMasterReset,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"AllowPK",path,info.AllowPK,MAX_ACCOUNT_LEVEL,-1);
		CommandReadProfileIntArray(sectionMap[n].Section,"Money",path,info.Money,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"WC",path,info.Coin1,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"WP",path,info.Coin2,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"GP",path,info.Coin3,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"Ruud",path,info.Ruud,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"ValueLimit",path,info.ValueLimit,MAX_ACCOUNT_LEVEL,-1);
		CommandReadProfileIntSingleOrArray(sectionMap[n].Section,"ResetAutoEnable",path,info.ResetAutoEnable,MAX_ACCOUNT_LEVEL,0);
		CommandReadProfileIntArray(sectionMap[n].Section,"AllowClass",path,info.AllowClass,COMMAND_MAX_CLASS,1);

		info.PostSendAllServers = CommandGetProfileInt(sectionMap[n].Section,"SendAllServers",0,path);
		info.PostShowServerName = CommandGetProfileInt(sectionMap[n].Section,"ShowServerName",0,path);

		CommandReadProfileIntSingleOrArray(sectionMap[n].Section,"BG_RGBA",path,info.PostBG_RGBA,4,255);
		CommandReadProfileIntSingleOrArray(sectionMap[n].Section,"Font_RGBA",path,info.PostFont_RGBA,4,255);

		this->InsertCommandInfo(info,info.Index);

		loaded++;
	}

	std::ifstream file(path);
	std::string line;

	while(std::getline(file,line))
	{
		line = CommandTrim(line);

		if(line.size() > 2 && line[0] == '[')
		{
			std::string section = line.substr(1,line.find(']')-1);
			bool found = false;

			for(int n=0;n < (int)(sizeof(sectionMap)/sizeof(sectionMap[0]));n++)
			{
				if(_stricmp(section.c_str(),sectionMap[n].Section) == 0)
				{
					found = true;
					break;
				}
			}

			if(found == false)
			{
				unsupported++;
			}
		}
	}

	LogAdd(LOG_BLUE,"[Command] Loaded MSPro command file (%s) Supported: %d, Ignored: %d",path,loaded,unsupported);
}

void CCommand::LoadPKClearSettings(char* path)
{
	this->m_PKClearInfo.clear();

	if(CommandFileExists(path) == false)
	{
		return;
	}

	std::ifstream file(path);

	if(file.is_open() == false)
	{
		return;
	}

	std::string line;
	int section = -1;

	while(std::getline(file,line))
	{
		std::vector<std::string> tokens = CommandTokenizeDataLine(line);

		if(tokens.empty() != false)
		{
			continue;
		}

		if(_stricmp(tokens[0].c_str(),"end") == 0)
		{
			section = -1;
			continue;
		}

		if(tokens.size() == 1 && (tokens[0] == "0"))
		{
			section = atoi(tokens[0].c_str());
			continue;
		}

		if(section == 0 && tokens.size() >= 8)
		{
			COMMAND_PK_CLEAR_INFO info;

			info.AccountLevel = CommandReadMSProIntToken(tokens[0],-1);
			info.MinPKCount = CommandReadMSProIntToken(tokens[1],0);
			info.MaxPKCount = CommandReadMSProIntToken(tokens[2],100);
			info.ZenFormula = CommandReadMSProIntToken(tokens[3],0);
			info.Zen = CommandReadMSProIntToken(tokens[4],0);
			info.Coin2 = CommandReadMSProIntToken(tokens[5],0); // WP
			info.Coin1 = CommandReadMSProIntToken(tokens[6],0); // WC
			info.Coin3 = CommandReadMSProIntToken(tokens[7],0); // GP

			this->m_PKClearInfo.push_back(info);
		}
	}

	LogAdd(LOG_BLUE,"[Command] Loaded PKClear settings (%s) Rules: %d",path,(int)this->m_PKClearInfo.size());
}

void CCommand::LoadPostItemSettings(char* path)
{
	this->m_PostItemLoaded = 0;
	this->m_PostItemBlockedMap.clear();
	this->m_PostItemRequirement.clear();
	this->m_PostItemSendAllServers = 0;
	this->m_PostItemDelay = 0;

	for(int n=0;n < MAX_ACCOUNT_LEVEL;n++)
	{
		this->m_PostItemEnable[n] = 1;
	}

	memset(this->m_PostItemDelayTick,0,sizeof(this->m_PostItemDelayTick));

	if(CommandFileExists(path) == false)
	{
		return;
	}

	std::ifstream file(path);

	if(file.is_open() == false)
	{
		return;
	}

	std::string line;
	int section = -1;

	while(std::getline(file,line))
	{
		std::vector<std::string> tokens = CommandTokenizeDataLine(line);

		if(tokens.empty() != false)
		{
			continue;
		}

		if(_stricmp(tokens[0].c_str(),"end") == 0)
		{
			section = -1;
			continue;
		}

		if(tokens.size() == 1 && tokens[0].size() <= 2 && isdigit((unsigned char)tokens[0][0]) != 0)
		{
			section = atoi(tokens[0].c_str());
			continue;
		}

		if(section == 0 && tokens.size() >= 6)
		{
			this->m_PostItemEnable[0] = CommandReadMSProIntToken(tokens[0],1);
			this->m_PostItemEnable[1] = CommandReadMSProIntToken(tokens[1],1);
			this->m_PostItemEnable[2] = CommandReadMSProIntToken(tokens[2],1);
			this->m_PostItemEnable[3] = CommandReadMSProIntToken(tokens[3],1);
			this->m_PostItemSendAllServers = CommandReadMSProIntToken(tokens[4],0);
			this->m_PostItemDelay = CommandReadMSProIntToken(tokens[5],0);
			this->m_PostItemLoaded = 1;
		}
		else if(section == 2 && tokens.size() >= 1)
		{
			this->m_PostItemBlockedMap.push_back(CommandReadMSProIntToken(tokens[0],-1));
		}
		else if(section == 3 && tokens.size() >= 15)
		{
			COMMAND_POST_ITEM_REQUIREMENT info;

			info.Map = CommandReadMSProIntToken(tokens[0],-1);
			info.OnlyGuildMaster = CommandReadMSProIntToken(tokens[1],0);
			info.MinLevel = CommandReadMSProIntToken(tokens[2],0);
			info.MaxLevel = CommandReadMSProIntToken(tokens[3],0);
			info.MinMasterLevel = CommandReadMSProIntToken(tokens[4],0);
			info.MaxMasterLevel = CommandReadMSProIntToken(tokens[5],0);
			info.MinReset = CommandReadMSProIntToken(tokens[6],0);
			info.MaxReset = CommandReadMSProIntToken(tokens[7],0);
			info.MinMasterReset = CommandReadMSProIntToken(tokens[8],0);
			info.MaxMasterReset = CommandReadMSProIntToken(tokens[9],0);
			info.Coin1 = CommandReadMSProIntToken(tokens[10],0);
			info.Coin2 = CommandReadMSProIntToken(tokens[11],0);
			info.Coin3 = CommandReadMSProIntToken(tokens[12],0);
			info.Zen = CommandReadMSProIntToken(tokens[13],0);
			info.Ruud = CommandReadMSProIntToken(tokens[14],0);

			this->m_PostItemRequirement.push_back(info);
		}
	}

	LogAdd(LOG_BLUE,"[Command] Loaded PostItem settings (%s) BlockMaps: %d, Requirements: %d",path,(int)this->m_PostItemBlockedMap.size(),(int)this->m_PostItemRequirement.size());
}

void CCommand::LoadMarrySettings(char* path)
{
	this->m_MarryLoaded = 0;
	this->m_MarryEnable = 0;
	this->m_MarryLog = 0;
	this->m_MarryNoticeAllMarry = 0;
	this->m_MarryNoticeAllDivorce = 0;
	this->m_MarrySingleMsgSend = 1;
	this->m_MarryMarryMsgSend = 1;
	this->m_MarryDivorceMsgSend = 1;
	this->m_MarryDivorceNormalDays = 0;
	this->m_MarryDivorceForceDays = 0;
	this->m_MarryPosition.clear();
	this->m_MarryReward.clear();
	this->m_MarryDivorceRequirement.clear();
	this->m_MarryTraceBlock.clear();
	this->m_MarryTraceRequirement.clear();

	if(CommandFileExists(path) == false)
	{
		return;
	}

	std::ifstream file(path);

	if(file.is_open() == false)
	{
		return;
	}

	std::string line;
	int section = -1;

	while(std::getline(file,line))
	{
		std::vector<std::string> tokens = CommandTokenizeDataLine(line);

		if(tokens.empty() != false)
		{
			continue;
		}

		if(_stricmp(tokens[0].c_str(),"end") == 0)
		{
			section = -1;
			continue;
		}

		if(tokens.size() == 1 && (tokens[0][0] == '-' || isdigit((unsigned char)tokens[0][0]) != 0))
		{
			section = atoi(tokens[0].c_str());
			continue;
		}

		if(section == 0 && tokens.size() >= 7)
		{
			this->m_MarryEnable = CommandReadMSProIntToken(tokens[0],0);
			this->m_MarryLog = CommandReadMSProIntToken(tokens[1],0);
			this->m_MarryNoticeAllMarry = CommandReadMSProIntToken(tokens[2],0);
			this->m_MarryNoticeAllDivorce = CommandReadMSProIntToken(tokens[3],0);
			this->m_MarrySingleMsgSend = CommandReadMSProIntToken(tokens[4],1);
			this->m_MarryMarryMsgSend = CommandReadMSProIntToken(tokens[5],1);
			this->m_MarryDivorceMsgSend = CommandReadMSProIntToken(tokens[6],1);
			this->m_MarryLoaded = 1;
		}
		else if(section == 1 && tokens.size() >= 8)
		{
			COMMAND_MARRY_POSITION info;

			info.Map = CommandReadMSProIntToken(tokens[0],-1);
			info.HusbandX = CommandReadMSProIntToken(tokens[1],0);
			info.HusbandY = CommandReadMSProIntToken(tokens[2],0);
			info.WifeX = CommandReadMSProIntToken(tokens[3],0);
			info.WifeY = CommandReadMSProIntToken(tokens[4],0);
			info.TimeMin = CommandReadMSProIntToken(tokens[5],1);
			info.ShopID = CommandReadMSProIntToken(tokens[6],-1);
			info.AllowSameGender = CommandReadMSProIntToken(tokens[7],0);

			this->m_MarryPosition.push_back(info);
		}
		else if(section == 2 && tokens.size() >= 11)
		{
			COMMAND_MARRY_REWARD info;

			info.Map = CommandReadMSProIntToken(tokens[0],-1);
			info.Effect = CommandReadMSProIntToken(tokens[1],0);
			info.Msg = CommandReadMSProIntToken(tokens[2],0);
			info.Enable = CommandReadMSProIntToken(tokens[3],0);
			info.Rate = CommandReadMSProIntToken(tokens[4],0);
			info.BagID = CommandReadMSProIntToken(tokens[5],-1);
			info.Zen = CommandReadMSProIntToken(tokens[6],0);
			info.Coin1 = CommandReadMSProIntToken(tokens[7],0);
			info.Coin2 = CommandReadMSProIntToken(tokens[8],0);
			info.Coin3 = CommandReadMSProIntToken(tokens[9],0);
			info.Ruud = CommandReadMSProIntToken(tokens[10],0);

			this->m_MarryReward.push_back(info);
		}
		else if(section == 3 && tokens.size() >= 13)
		{
			COMMAND_MARRY_REQUIREMENT info;

			info.Map = CommandReadMSProIntToken(tokens[0],-1);
			info.Enable = CommandReadMSProIntToken(tokens[1],0);
			info.MinLevel = CommandReadMSProIntToken(tokens[2],0);
			info.MaxLevel = CommandReadMSProIntToken(tokens[3],0);
			info.MinReset = CommandReadMSProIntToken(tokens[4],0);
			info.MaxReset = CommandReadMSProIntToken(tokens[5],0);
			info.MinMasterReset = CommandReadMSProIntToken(tokens[6],0);
			info.MaxMasterReset = CommandReadMSProIntToken(tokens[7],0);
			info.Zen = CommandReadMSProIntToken(tokens[8],0);
			info.Coin1 = CommandReadMSProIntToken(tokens[9],0);
			info.Coin2 = CommandReadMSProIntToken(tokens[10],0);
			info.Coin3 = CommandReadMSProIntToken(tokens[11],0);
			info.Ruud = CommandReadMSProIntToken(tokens[12],0);

			this->m_MarryDivorceRequirement.push_back(info);
		}
		else if(section == 5 && tokens.size() >= 2)
		{
			this->m_MarryDivorceNormalDays = CommandReadMSProIntToken(tokens[0],0);
			this->m_MarryDivorceForceDays = CommandReadMSProIntToken(tokens[1],0);
		}
		else if(section == 6 && tokens.size() >= 5)
		{
			COMMAND_MARRY_TRACE_BLOCK info;

			info.Map = CommandReadMSProIntToken(tokens[0],-1);
			info.X1 = CommandReadMSProIntToken(tokens[1],0);
			info.X2 = CommandReadMSProIntToken(tokens[2],255);
			info.Y1 = CommandReadMSProIntToken(tokens[3],0);
			info.Y2 = CommandReadMSProIntToken(tokens[4],255);

			this->m_MarryTraceBlock.push_back(info);
		}
		else if(section == 7 && tokens.size() >= 15)
		{
			COMMAND_MARRY_TRACE_REQUIREMENT info;

			info.Map = CommandReadMSProIntToken(tokens[0],-1);
			info.X1 = CommandReadMSProIntToken(tokens[1],0);
			info.Y1 = CommandReadMSProIntToken(tokens[2],0);
			info.X2 = CommandReadMSProIntToken(tokens[3],255);
			info.Y2 = CommandReadMSProIntToken(tokens[4],255);
			info.MinLevel = CommandReadMSProIntToken(tokens[5],0);
			info.MaxLevel = CommandReadMSProIntToken(tokens[6],0);
			info.MinReset = CommandReadMSProIntToken(tokens[7],0);
			info.MaxReset = CommandReadMSProIntToken(tokens[8],0);
			info.AccountLevel = CommandReadMSProIntToken(tokens[9],0);
			info.MaxPKLevel = CommandReadMSProIntToken(tokens[10],-1);
			info.Coin1 = CommandReadMSProIntToken(tokens[11],0);
			info.Coin2 = CommandReadMSProIntToken(tokens[12],0);
			info.Coin3 = CommandReadMSProIntToken(tokens[13],0);
			info.Zen = CommandReadMSProIntToken(tokens[14],0);

			this->m_MarryTraceRequirement.push_back(info);
		}
	}

	LogAdd(LOG_BLUE,"[Command] Loaded Marry settings (%s) Positions: %d, Rewards: %d, DivorceReq: %d, TraceBlock: %d, TraceReq: %d",path,(int)this->m_MarryPosition.size(),(int)this->m_MarryReward.size(),(int)this->m_MarryDivorceRequirement.size(),(int)this->m_MarryTraceBlock.size(),(int)this->m_MarryTraceRequirement.size());
}

char* CCommand::GetCommand(int index) // OK
{
	std::map<int,COMMAND_LIST>::iterator it = this->m_CommandInfo.find(index);

	if(it == this->m_CommandInfo.end())
	{
		wsprintf(this->m_DefaultCommand,"Could not find command %d!",index);
		return this->m_DefaultCommand;
	}
	else
	{
		return it->second.Command;
	}
}

bool CCommand::GetInfo(int index,COMMAND_LIST* lpInfo) // OK
{
	std::map<int,COMMAND_LIST>::iterator it = this->m_CommandInfo.find(index);

	if(it == this->m_CommandInfo.end())
	{
		return 0;
	}
	else
	{
		(*lpInfo) = it->second;
		return 1;
	}
}

bool CCommand::GetInfoByName(char* label,COMMAND_LIST* lpInfo) // OK
{
	for(std::map<int,COMMAND_LIST>::iterator it=this->m_CommandInfo.begin();it != this->m_CommandInfo.end();it++)
	{
		if(_stricmp(it->second.Command,label) == 0)
		{
			(*lpInfo) = it->second;
			return 1;
		}
	}
	return 0;
}

bool CCommand::GetInfoByCode(int code,COMMAND_LIST* lpInfo) // OK
{
	for(std::map<int,COMMAND_LIST>::iterator it=this->m_CommandInfo.begin();it != this->m_CommandInfo.end();it++)
	{
		if(it->second.Code == code)
		{
			(*lpInfo) = it->second;
			return 1;
		}
	}

	return 0;
}

bool CCommand::GetPKClearCost(LPOBJ lpObj,int* money,int* coin1,int* coin2,int* coin3)
{
	(*money) = 0;
	(*coin1) = 0;
	(*coin2) = 0;
	(*coin3) = 0;

	for(std::vector<COMMAND_PK_CLEAR_INFO>::iterator it=this->m_PKClearInfo.begin();it != this->m_PKClearInfo.end();it++)
	{
		if(it->AccountLevel != -1 && it->AccountLevel != lpObj->AccountLevel)
		{
			continue;
		}

		if(lpObj->PKCount < it->MinPKCount || lpObj->PKCount > it->MaxPKCount)
		{
			continue;
		}

		(*money) = ((it->ZenFormula == 1)?(it->Zen*lpObj->PKCount):it->Zen);
		(*coin1) = it->Coin1;
		(*coin2) = it->Coin2;
		(*coin3) = it->Coin3;
		return 1;
	}

	return 0;
}

bool CCommand::GetPostItemRequirement(LPOBJ lpObj,COMMAND_POST_ITEM_REQUIREMENT* lpInfo)
{
	for(std::vector<COMMAND_POST_ITEM_REQUIREMENT>::iterator it=this->m_PostItemRequirement.begin();it != this->m_PostItemRequirement.end();it++)
	{
		if(it->Map == lpObj->Map)
		{
			(*lpInfo) = (*it);
			return 1;
		}
	}

	for(std::vector<COMMAND_POST_ITEM_REQUIREMENT>::iterator it=this->m_PostItemRequirement.begin();it != this->m_PostItemRequirement.end();it++)
	{
		if(it->Map == -1)
		{
			(*lpInfo) = (*it);
			return 1;
		}
	}

	return 0;
}

bool CCommand::CheckPostItem(LPOBJ lpObj)
{
	if(this->m_PostItemLoaded == 0)
	{
		return 1;
	}

	if(this->m_PostItemEnable[lpObj->AccountLevel] == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Post item is disabled for your account level.");
		return 0;
	}

	for(std::vector<int>::iterator it=this->m_PostItemBlockedMap.begin();it != this->m_PostItemBlockedMap.end();it++)
	{
		if((*it) == lpObj->Map)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Post item is blocked in this map.");
			return 0;
		}
	}

	if(this->m_PostItemDelay > 0)
	{
		DWORD tick = (GetTickCount()-this->m_PostItemDelayTick[lpObj->Index])/1000;

		if(tick < (DWORD)this->m_PostItemDelay)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(68),(this->m_PostItemDelay-tick));
			return 0;
		}
	}

	COMMAND_POST_ITEM_REQUIREMENT requirement;

	if(this->GetPostItemRequirement(lpObj,&requirement) != 0)
	{
		if(requirement.OnlyGuildMaster != 0 && lpObj->GuildStatus != GUILD_MASTER)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Only guild masters can use post item in this map.");
			return 0;
		}

		if(requirement.MinLevel > 0 && lpObj->Level < requirement.MinLevel)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(65),requirement.MinLevel);
			return 0;
		}

		if(requirement.MaxLevel > 0 && lpObj->Level > requirement.MaxLevel)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(765),requirement.MaxLevel);
			return 0;
		}

		if(requirement.MinMasterLevel > 0 && lpObj->MasterLevel < requirement.MinMasterLevel)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"You need at least master level %d to post item.",requirement.MinMasterLevel);
			return 0;
		}

		if(requirement.MaxMasterLevel > 0 && lpObj->MasterLevel > requirement.MaxMasterLevel)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Maximum master level allowed is %d.",requirement.MaxMasterLevel);
			return 0;
		}

		if(requirement.MinReset > 0 && lpObj->Reset < requirement.MinReset)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(66),requirement.MinReset);
			return 0;
		}

		if(requirement.MaxReset > 0 && lpObj->Reset > requirement.MaxReset)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(232),requirement.MaxReset);
			return 0;
		}

		if(requirement.MinMasterReset > 0 && lpObj->MasterReset < requirement.MinMasterReset)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"You need at least %d master resets.",requirement.MinMasterReset);
			return 0;
		}

		if(requirement.MaxMasterReset > 0 && lpObj->MasterReset > requirement.MaxMasterReset)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Maximum master resets allowed is %d.",requirement.MaxMasterReset);
			return 0;
		}

		if(requirement.Zen > 0 && lpObj->Money < (DWORD)requirement.Zen)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(67),requirement.Zen);
			return 0;
		}

		if(requirement.Coin1 > 0 && lpObj->Coin1 < requirement.Coin1)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(766),requirement.Coin1);
			return 0;
		}

		if(requirement.Coin2 > 0 && lpObj->Coin2 < requirement.Coin2)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(767),requirement.Coin2);
			return 0;
		}

		if(requirement.Coin3 > 0 && lpObj->Coin3 < requirement.Coin3)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(768),requirement.Coin3);
			return 0;
		}

		if(requirement.Ruud > 0 && lpObj->Ruud < requirement.Ruud)
		{
			gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"You need %d Ruud to post item.",requirement.Ruud);
			return 0;
		}
	}

	return 1;
}

void CCommand::ApplyPostItemCost(LPOBJ lpObj)
{
	this->m_PostItemDelayTick[lpObj->Index] = GetTickCount();

	if(this->m_PostItemLoaded == 0)
	{
		return;
	}

	COMMAND_POST_ITEM_REQUIREMENT requirement;

	if(this->GetPostItemRequirement(lpObj,&requirement) == 0)
	{
		return;
	}

	if(requirement.Zen > 0)
	{
		lpObj->Money -= requirement.Zen;
		GCMoneySend(lpObj->Index,lpObj->Money);
	}

	if(requirement.Coin1 > 0 || requirement.Coin2 > 0 || requirement.Coin3 > 0)
	{
		GDSetCoinSend(lpObj->Index,-requirement.Coin1,-requirement.Coin2,-requirement.Coin3,"PostItem");
	}

	if(requirement.Ruud > 0)
	{
		gCashShop.GDCashShopSubPointSaveSend(lpObj->Index,0,0,0,0,requirement.Ruud);
	}
}

bool CCommand::IsMarrySettingsLoaded()
{
	return (this->m_MarryLoaded != 0);
}

bool CCommand::IsMarryEnabled()
{
	return (this->m_MarryLoaded == 0 || this->m_MarryEnable != 0);
}

int CCommand::GetMarryInvitationTime()
{
	if(this->m_MarryLoaded == 0 || this->m_MarryPosition.empty() != false)
	{
		return 0;
	}

	int timeMin = ((this->m_MarryPosition[0].TimeMin>0)?this->m_MarryPosition[0].TimeMin:1);

	return (timeMin*60);
}

int CCommand::GetMarrySex(LPOBJ lpObj)
{
	if(lpObj->DBClass == DB_CLASS_FE || lpObj->DBClass == DB_CLASS_ME || lpObj->DBClass == DB_CLASS_HE || lpObj->DBClass == DB_CLASS_SU || lpObj->DBClass == DB_CLASS_BS || lpObj->DBClass == DB_CLASS_DS)
	{
		return 1;
	}

	return 0;
}

bool CCommand::GetMarryPosition(LPOBJ lpObj,LPOBJ lpTarget,COMMAND_MARRY_POSITION* lpInfo)
{
	for(std::vector<COMMAND_MARRY_POSITION>::iterator it=this->m_MarryPosition.begin();it != this->m_MarryPosition.end();it++)
	{
		if(it->Map != lpObj->Map || it->Map != lpTarget->Map)
		{
			continue;
		}

		bool direct = (lpObj->X == it->HusbandX && lpObj->Y == it->HusbandY && lpTarget->X == it->WifeX && lpTarget->Y == it->WifeY);
		bool swapped = (lpObj->X == it->WifeX && lpObj->Y == it->WifeY && lpTarget->X == it->HusbandX && lpTarget->Y == it->HusbandY);

		if(direct != false || swapped != false)
		{
			(*lpInfo) = (*it);
			return 1;
		}
	}

	return 0;
}

bool CCommand::CheckMarryProposal(LPOBJ lpObj,LPOBJ lpTarget)
{
	if(this->m_MarryLoaded == 0)
	{
		return 1;
	}

	if(this->m_MarryEnable == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Marry system is disabled.");
		return 0;
	}

	COMMAND_MARRY_POSITION position;

	if(this->GetMarryPosition(lpObj,lpTarget,&position) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Both characters must be in the configured marry positions.");
		gNotice.GCNoticeSend(lpTarget->Index,1,0,0,0,0,0,"Both characters must be in the configured marry positions.");
		return 0;
	}

	if(position.AllowSameGender == 0 && this->GetMarrySex(lpObj) == this->GetMarrySex(lpTarget))
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Same gender marriage is disabled.");
		return 0;
	}

	return 1;
}

bool CCommand::GetMarryDivorceRequirement(LPOBJ lpObj,COMMAND_MARRY_REQUIREMENT* lpInfo)
{
	for(std::vector<COMMAND_MARRY_REQUIREMENT>::iterator it=this->m_MarryDivorceRequirement.begin();it != this->m_MarryDivorceRequirement.end();it++)
	{
		if(it->Map == lpObj->Map)
		{
			(*lpInfo) = (*it);
			return 1;
		}
	}

	for(std::vector<COMMAND_MARRY_REQUIREMENT>::iterator it=this->m_MarryDivorceRequirement.begin();it != this->m_MarryDivorceRequirement.end();it++)
	{
		if(it->Map == -1)
		{
			(*lpInfo) = (*it);
			return 1;
		}
	}

	return 0;
}

bool CCommand::CheckMarryDivorce(LPOBJ lpObj)
{
	if(this->m_MarryLoaded == 0)
	{
		return 1;
	}

	if(this->m_MarryEnable == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Marry system is disabled.");
		return 0;
	}

	COMMAND_MARRY_REQUIREMENT requirement;

	if(this->GetMarryDivorceRequirement(lpObj,&requirement) == 0)
	{
		return 1;
	}

	if(requirement.Enable == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Divorce is disabled in this map.");
		return 0;
	}

	if(requirement.MinLevel > 0 && lpObj->Level < requirement.MinLevel)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(65),requirement.MinLevel);
		return 0;
	}

	if(requirement.MaxLevel > 0 && lpObj->Level > requirement.MaxLevel)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(765),requirement.MaxLevel);
		return 0;
	}

	if(requirement.MinReset > 0 && lpObj->Reset < requirement.MinReset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(66),requirement.MinReset);
		return 0;
	}

	if(requirement.MaxReset > 0 && lpObj->Reset > requirement.MaxReset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(232),requirement.MaxReset);
		return 0;
	}

	if(requirement.MinMasterReset > 0 && lpObj->MasterReset < requirement.MinMasterReset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"You need at least %d master resets.",requirement.MinMasterReset);
		return 0;
	}

	if(requirement.MaxMasterReset > 0 && lpObj->MasterReset > requirement.MaxMasterReset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Maximum master resets allowed is %d.",requirement.MaxMasterReset);
		return 0;
	}

	if(requirement.Zen > 0 && lpObj->Money < (DWORD)requirement.Zen)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(67),requirement.Zen);
		return 0;
	}

	if(requirement.Coin1 > 0 && lpObj->Coin1 < requirement.Coin1)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(766),requirement.Coin1);
		return 0;
	}

	if(requirement.Coin2 > 0 && lpObj->Coin2 < requirement.Coin2)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(767),requirement.Coin2);
		return 0;
	}

	if(requirement.Coin3 > 0 && lpObj->Coin3 < requirement.Coin3)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(768),requirement.Coin3);
		return 0;
	}

	if(requirement.Ruud > 0 && lpObj->Ruud < requirement.Ruud)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"You need %d Ruud.",requirement.Ruud);
		return 0;
	}

	return 1;
}

void CCommand::ApplyMarryDivorceCost(LPOBJ lpObj)
{
	if(this->m_MarryLoaded == 0)
	{
		return;
	}

	COMMAND_MARRY_REQUIREMENT requirement;

	if(this->GetMarryDivorceRequirement(lpObj,&requirement) == 0 || requirement.Enable == 0)
	{
		return;
	}

	if(requirement.Zen > 0)
	{
		lpObj->Money -= requirement.Zen;
		GCMoneySend(lpObj->Index,lpObj->Money);
	}

	if(requirement.Coin1 > 0 || requirement.Coin2 > 0 || requirement.Coin3 > 0)
	{
		GDSetCoinSend(lpObj->Index,-requirement.Coin1,-requirement.Coin2,-requirement.Coin3,"MarryDivorce");
	}

	if(requirement.Ruud > 0)
	{
		gCashShop.GDCashShopSubPointSaveSend(lpObj->Index,0,0,0,0,requirement.Ruud);
	}
}

bool CCommand::GetMarryReward(LPOBJ lpObj,COMMAND_MARRY_REWARD* lpInfo)
{
	for(std::vector<COMMAND_MARRY_REWARD>::iterator it=this->m_MarryReward.begin();it != this->m_MarryReward.end();it++)
	{
		if(it->Map == lpObj->Map)
		{
			(*lpInfo) = (*it);
			return 1;
		}
	}

	for(std::vector<COMMAND_MARRY_REWARD>::iterator it=this->m_MarryReward.begin();it != this->m_MarryReward.end();it++)
	{
		if(it->Map == -1)
		{
			(*lpInfo) = (*it);
			return 1;
		}
	}

	return 0;
}

void CCommand::ApplyMarryReward(LPOBJ lpObj,LPOBJ lpTarget)
{
	if(this->m_MarryLoaded == 0)
	{
		return;
	}

	COMMAND_MARRY_REWARD reward;

	if(this->GetMarryReward(lpObj,&reward) == 0 || reward.Enable == 0)
	{
		return;
	}

	if(reward.Rate <= 0 || (GetLargeRand()%100) >= reward.Rate)
	{
		return;
	}

	LPOBJ users[2] = {lpObj,lpTarget};

	for(int n=0;n < 2;n++)
	{
		if(users[n] == 0)
		{
			continue;
		}

		if(reward.Effect != 0)
		{
			GCFireworksSend(users[n],users[n]->X,users[n]->Y);
		}

		if(reward.BagID >= 0)
		{
			gItemBagManager.DropItemBySpecialValue(reward.BagID,users[n],users[n]->Map,users[n]->X,users[n]->Y);
		}

		if(reward.Zen > 0)
		{
			users[n]->Money += reward.Zen;
			GCMoneySend(users[n]->Index,users[n]->Money);
		}

		if(reward.Coin1 > 0 || reward.Coin2 > 0 || reward.Coin3 > 0)
		{
			GDSetCoinSend(users[n]->Index,reward.Coin1,reward.Coin2,reward.Coin3,"MarryReward");
		}

		if(reward.Ruud > 0)
		{
			gCashShop.GDCashShopAddPointSaveSend(users[n]->Index,0,0,0,0,reward.Ruud);
		}

		if(reward.Msg != 0)
		{
			gNotice.GCNoticeSend(users[n]->Index,1,0,0,0,0,0,"Marriage reward delivered.");
		}
	}
}

int CCommand::GetMarryDivorceMinTime()
{
	if(this->m_MarryLoaded == 0 || this->m_MarryDivorceNormalDays <= 0)
	{
		return 0;
	}

	return (this->m_MarryDivorceNormalDays*86400);
}

bool CCommand::IsMarryTraceBlocked(LPOBJ lpObj)
{
	for(std::vector<COMMAND_MARRY_TRACE_BLOCK>::iterator it=this->m_MarryTraceBlock.begin();it != this->m_MarryTraceBlock.end();it++)
	{
		if(it->Map != lpObj->Map)
		{
			continue;
		}

		int minX = min(it->X1,it->X2);
		int maxX = max(it->X1,it->X2);
		int minY = min(it->Y1,it->Y2);
		int maxY = max(it->Y1,it->Y2);

		if(lpObj->X >= minX && lpObj->X <= maxX && lpObj->Y >= minY && lpObj->Y <= maxY)
		{
			return 1;
		}
	}

	return 0;
}

bool CCommand::GetMarryTraceRequirement(LPOBJ lpObj,COMMAND_MARRY_TRACE_REQUIREMENT* lpInfo)
{
	for(std::vector<COMMAND_MARRY_TRACE_REQUIREMENT>::iterator it=this->m_MarryTraceRequirement.begin();it != this->m_MarryTraceRequirement.end();it++)
	{
		if(it->Map != lpObj->Map && it->Map != -1)
		{
			continue;
		}

		int minX = min(it->X1,it->X2);
		int maxX = max(it->X1,it->X2);
		int minY = min(it->Y1,it->Y2);
		int maxY = max(it->Y1,it->Y2);

		if(lpObj->X >= minX && lpObj->X <= maxX && lpObj->Y >= minY && lpObj->Y <= maxY)
		{
			(*lpInfo) = (*it);
			return 1;
		}
	}

	return 0;
}

bool CCommand::CheckMarryTrace(LPOBJ lpObj,LPOBJ lpTarget)
{
	if(this->m_MarryLoaded == 0)
	{
		return 1;
	}

	if(this->m_MarryEnable == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Marry system is disabled.");
		return 0;
	}

	if(this->IsMarryTraceBlocked(lpObj) != 0 || (lpTarget != 0 && this->IsMarryTraceBlocked(lpTarget) != 0))
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Trace marry is blocked in this map.");
		return 0;
	}

	COMMAND_MARRY_TRACE_REQUIREMENT requirement;

	if(this->GetMarryTraceRequirement(lpObj,&requirement) == 0)
	{
		return 1;
	}

	if(requirement.MinLevel > 0 && lpObj->Level < requirement.MinLevel)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(65),requirement.MinLevel);
		return 0;
	}

	if(requirement.MaxLevel > 0 && lpObj->Level > requirement.MaxLevel)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(765),requirement.MaxLevel);
		return 0;
	}

	if(requirement.MinReset > 0 && lpObj->Reset < requirement.MinReset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(66),requirement.MinReset);
		return 0;
	}

	if(requirement.MaxReset > 0 && lpObj->Reset > requirement.MaxReset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(232),requirement.MaxReset);
		return 0;
	}

	if(requirement.AccountLevel > 0 && lpObj->AccountLevel < requirement.AccountLevel)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Your account level cannot use trace marry here.");
		return 0;
	}

	if(requirement.MaxPKLevel >= 0 && lpObj->PKLevel > requirement.MaxPKLevel)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,"Your PK level cannot use trace marry here.");
		return 0;
	}

	if(requirement.Zen > 0 && lpObj->Money < (DWORD)requirement.Zen)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(67),requirement.Zen);
		return 0;
	}

	if(requirement.Coin1 > 0 && lpObj->Coin1 < requirement.Coin1)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(766),requirement.Coin1);
		return 0;
	}

	if(requirement.Coin2 > 0 && lpObj->Coin2 < requirement.Coin2)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(767),requirement.Coin2);
		return 0;
	}

	if(requirement.Coin3 > 0 && lpObj->Coin3 < requirement.Coin3)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GetMessage(768),requirement.Coin3);
		return 0;
	}

	return 1;
}

void CCommand::ApplyMarryTraceCost(LPOBJ lpObj)
{
	if(this->m_MarryLoaded == 0)
	{
		return;
	}

	COMMAND_MARRY_TRACE_REQUIREMENT requirement;

	if(this->GetMarryTraceRequirement(lpObj,&requirement) == 0)
	{
		return;
	}

	if(requirement.Zen > 0)
	{
		lpObj->Money -= requirement.Zen;
		GCMoneySend(lpObj->Index,lpObj->Money);
	}

	if(requirement.Coin1 > 0 || requirement.Coin2 > 0 || requirement.Coin3 > 0)
	{
		GDSetCoinSend(lpObj->Index,-requirement.Coin1,-requirement.Coin2,-requirement.Coin3,"MarryTrace");
	}
}
