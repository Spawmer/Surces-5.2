// Message.h: interface for the CCommand class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "User.h"
#include <vector>

#define COMMAND_MAX_CLASS 7

struct COMMAND_LIST
{
	int Index;
	int Code;
	char Command[128];
	int Enable[MAX_ACCOUNT_LEVEL];
	int Money[MAX_ACCOUNT_LEVEL];
	int MinLevel[MAX_ACCOUNT_LEVEL];
	int MaxLevel[MAX_ACCOUNT_LEVEL];
	int MinReset[MAX_ACCOUNT_LEVEL];
	int MaxReset[MAX_ACCOUNT_LEVEL];
	int MinMasterReset[MAX_ACCOUNT_LEVEL];
	int MaxMasterReset[MAX_ACCOUNT_LEVEL];
	int Delay[MAX_ACCOUNT_LEVEL];
	int GameMaster[MAX_ACCOUNT_LEVEL];
	int OnlyGuildMaster[MAX_ACCOUNT_LEVEL];
	int OnlySafeZone[MAX_ACCOUNT_LEVEL];
	int AllowPK[MAX_ACCOUNT_LEVEL];
	int Coin1[MAX_ACCOUNT_LEVEL];
	int Coin2[MAX_ACCOUNT_LEVEL];
	int Coin3[MAX_ACCOUNT_LEVEL];
	int Ruud[MAX_ACCOUNT_LEVEL];
	int ValueLimit[MAX_ACCOUNT_LEVEL];
	int ResetAutoEnable[MAX_ACCOUNT_LEVEL];
	int AllowClass[COMMAND_MAX_CLASS];
	int PostSendAllServers;
	int PostShowServerName;
	int PostBG_RGBA[4];
	int PostFont_RGBA[4];
};

struct COMMAND_PK_CLEAR_INFO
{
	int AccountLevel;
	int MinPKCount;
	int MaxPKCount;
	int ZenFormula;
	int Zen;
	int Coin1;
	int Coin2;
	int Coin3;
};

struct COMMAND_POST_ITEM_REQUIREMENT
{
	int Map;
	int OnlyGuildMaster;
	int MinLevel;
	int MaxLevel;
	int MinMasterLevel;
	int MaxMasterLevel;
	int MinReset;
	int MaxReset;
	int MinMasterReset;
	int MaxMasterReset;
	int Coin1;
	int Coin2;
	int Coin3;
	int Zen;
	int Ruud;
};

struct COMMAND_MARRY_POSITION
{
	int Map;
	int HusbandX;
	int HusbandY;
	int WifeX;
	int WifeY;
	int TimeMin;
	int ShopID;
	int AllowSameGender;
};

struct COMMAND_MARRY_REQUIREMENT
{
	int Map;
	int Enable;
	int MinLevel;
	int MaxLevel;
	int MinReset;
	int MaxReset;
	int MinMasterReset;
	int MaxMasterReset;
	int Zen;
	int Coin1;
	int Coin2;
	int Coin3;
	int Ruud;
};

struct COMMAND_MARRY_REWARD
{
	int Map;
	int Effect;
	int Msg;
	int Enable;
	int Rate;
	int BagID;
	int Zen;
	int Coin1;
	int Coin2;
	int Coin3;
	int Ruud;
};

struct COMMAND_MARRY_TRACE_BLOCK
{
	int Map;
	int X1;
	int X2;
	int Y1;
	int Y2;
};

struct COMMAND_MARRY_TRACE_REQUIREMENT
{
	int Map;
	int X1;
	int Y1;
	int X2;
	int Y2;
	int MinLevel;
	int MaxLevel;
	int MinReset;
	int MaxReset;
	int AccountLevel;
	int MaxPKLevel;
	int Coin1;
	int Coin2;
	int Coin3;
	int Zen;
};

class CCommand
{
public:
	CCommand();
	virtual ~CCommand();
	void Load(char* path);
	void LoadPKClearSettings(char* path);
	void LoadPostItemSettings(char* path);
	void LoadMarrySettings(char* path);
	char* GetCommand(int index);
	bool GetInfo(int index,COMMAND_LIST* lpInfo);
	bool GetInfoByName(char* label,COMMAND_LIST* lpInfo);
	bool GetInfoByCode(int code,COMMAND_LIST* lpInfo);
	bool GetPKClearCost(LPOBJ lpObj,int* money,int* coin1,int* coin2,int* coin3);
	bool CheckPostItem(LPOBJ lpObj);
	void ApplyPostItemCost(LPOBJ lpObj);
	bool IsMarrySettingsLoaded();
	bool IsMarryEnabled();
	int GetMarryInvitationTime();
	bool CheckMarryProposal(LPOBJ lpObj,LPOBJ lpTarget);
	bool CheckMarryDivorce(LPOBJ lpObj);
	void ApplyMarryDivorceCost(LPOBJ lpObj);
	void ApplyMarryReward(LPOBJ lpObj,LPOBJ lpTarget);
	int GetMarryDivorceMinTime();
	bool CheckMarryTrace(LPOBJ lpObj,LPOBJ lpTarget);
	void ApplyMarryTraceCost(LPOBJ lpObj);
private:
	void LoadLegacy(char* path);
	void LoadMSPro(char* path);
	void InitCommandInfo(COMMAND_LIST* lpInfo,int index,int code,char* command);
	void InsertCommandInfo(COMMAND_LIST info,int key);
	bool GetPostItemRequirement(LPOBJ lpObj,COMMAND_POST_ITEM_REQUIREMENT* lpInfo);
	bool GetMarryPosition(LPOBJ lpObj,LPOBJ lpTarget,COMMAND_MARRY_POSITION* lpInfo);
	bool GetMarryDivorceRequirement(LPOBJ lpObj,COMMAND_MARRY_REQUIREMENT* lpInfo);
	bool GetMarryReward(LPOBJ lpObj,COMMAND_MARRY_REWARD* lpInfo);
	bool GetMarryTraceRequirement(LPOBJ lpObj,COMMAND_MARRY_TRACE_REQUIREMENT* lpInfo);
	bool IsMarryTraceBlocked(LPOBJ lpObj);
	int GetMarrySex(LPOBJ lpObj);
	char m_DefaultCommand[128];
	std::map<int,COMMAND_LIST> m_CommandInfo;
	std::vector<COMMAND_PK_CLEAR_INFO> m_PKClearInfo;
	std::vector<int> m_PostItemBlockedMap;
	std::vector<COMMAND_POST_ITEM_REQUIREMENT> m_PostItemRequirement;
	int m_PostItemLoaded;
	int m_PostItemEnable[MAX_ACCOUNT_LEVEL];
	int m_PostItemSendAllServers;
	int m_PostItemDelay;
	DWORD m_PostItemDelayTick[MAX_OBJECT];
	int m_MarryLoaded;
	int m_MarryEnable;
	int m_MarryLog;
	int m_MarryNoticeAllMarry;
	int m_MarryNoticeAllDivorce;
	int m_MarrySingleMsgSend;
	int m_MarryMarryMsgSend;
	int m_MarryDivorceMsgSend;
	int m_MarryDivorceNormalDays;
	int m_MarryDivorceForceDays;
	std::vector<COMMAND_MARRY_POSITION> m_MarryPosition;
	std::vector<COMMAND_MARRY_REWARD> m_MarryReward;
	std::vector<COMMAND_MARRY_REQUIREMENT> m_MarryDivorceRequirement;
	std::vector<COMMAND_MARRY_TRACE_BLOCK> m_MarryTraceBlock;
	std::vector<COMMAND_MARRY_TRACE_REQUIREMENT> m_MarryTraceRequirement;
};

extern CCommand gCommand;
