#include "stdafx.h"
#include "LuaScript.h"
#include "CommandManager.h"
#include "DSProtocol.h"
#include "EffectManager.h"
#include "GameMain.h"
#include "Log.h"
#include "Notice.h"
#include "ObjectManager.h"
#include "Path.h"
#include "Protocol.h"
#include "ServerInfo.h"
#include "Util.h"
#include "..\\..\\Util\\lua\\include\\lua.hpp"

#include <string>
#include <stdio.h>

#pragma comment(lib,"..\\..\\Util\\lua\\lib\\lua52.lib")
#pragma comment(lib,"legacy_stdio_definitions.lib")

CLuaScript gLuaScript;

#if _MSC_VER >= 1900
extern "C" FILE* __cdecl __iob_func(void)
{
	static FILE iob[] = { *stdin, *stdout, *stderr };
	return iob;
}
#endif

static lua_State* LuaState(void* state)
{
	return reinterpret_cast<lua_State*>(state);
}

static int LuaPacketSize(BYTE* lpMsg)
{
	if(lpMsg == 0)
	{
		return 0;
	}

	if(lpMsg[0] == 0xC1 || lpMsg[0] == 0xC3)
	{
		return lpMsg[1];
	}

	if(lpMsg[0] == 0xC2 || lpMsg[0] == 0xC4)
	{
		return MAKE_NUMBERW(lpMsg[1],lpMsg[2]);
	}

	return 0;
}

static LPOBJ LuaGetObject(int aIndex)
{
	if(OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	return &gObj[aIndex];
}

static LPOBJ LuaGetUser(lua_State* L,int arg)
{
	int aIndex = (int)luaL_checkinteger(L,arg);

	if(OBJECT_USER_RANGE(aIndex) == 0)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Connected != OBJECT_ONLINE || lpObj->Type != OBJECT_USER)
	{
		return 0;
	}

	return lpObj;
}

static bool LuaScriptIsAdmin(int aIndex)
{
	if(OBJECT_USER_RANGE(aIndex) == 0)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Connected != OBJECT_ONLINE || lpObj->Type != OBJECT_USER)
	{
		return false;
	}

	return ((lpObj->Authority & 32) == 32);
}

static int LuaPushBool(lua_State* L,bool value)
{
	lua_pushboolean(L,(value != false));
	return 1;
}

static int LuaPushInt(lua_State* L,int value)
{
	lua_pushinteger(L,value);
	return 1;
}

static int LuaPushNumber(lua_State* L,double value)
{
	lua_pushnumber(L,value);
	return 1;
}

static int LuaPushString(lua_State* L,const char* value)
{
	lua_pushstring(L,(value == 0) ? "" : value);
	return 1;
}

static void LuaUpdateCharacter(LPOBJ lpObj,bool save)
{
	if(lpObj == 0)
	{
		return;
	}

	gObjectManager.CharacterCalcAttribute(lpObj->Index);
	GCNewCharacterInfoSend(lpObj);
	GCLifeSend(lpObj->Index,0xFE,(int)(lpObj->MaxLife+lpObj->AddLife),(lpObj->MaxShield+lpObj->AddShield));
	GCLifeSend(lpObj->Index,0xFF,(int)lpObj->Life,lpObj->Shield);
	GCManaSend(lpObj->Index,0xFE,(int)(lpObj->MaxMana+lpObj->AddMana),(lpObj->MaxBP+lpObj->AddBP));
	GCManaSend(lpObj->Index,0xFF,(int)lpObj->Mana,lpObj->BP);
	GCMoneySend(lpObj->Index,lpObj->Money);

	if(save != false)
	{
		GDCharacterInfoSaveSend(lpObj->Index);
	}
}

static int Lua_LogPrint(lua_State* L)
{
	const char* text = luaL_optstring(L,1,"");
	LogAdd(LOG_BLACK,"[Lua] %s",text);
	return 0;
}

static int Lua_LogColor(lua_State* L)
{
	int color = (int)luaL_optinteger(L,1,0);
	const char* text = luaL_optstring(L,2,"");
	int logColor = LOG_BLACK;

	switch(color)
	{
		case 1: logColor = LOG_RED; break;
		case 2: logColor = LOG_GREEN; break;
		case 3: logColor = LOG_BLUE; break;
		default: logColor = LOG_BLACK; break;
	}

	LogAdd((eLogColor)logColor,"[Lua] %s",text);
	return 0;
}

static int Lua_GetMaxIndex(lua_State* L) { return LuaPushInt(L,MAX_OBJECT-1); }
static int Lua_GetMinUserIndex(lua_State* L) { return LuaPushInt(L,OBJECT_START_USER); }
static int Lua_GetMaxUserIndex(lua_State* L) { return LuaPushInt(L,MAX_OBJECT-1); }
static int Lua_GetMinMonsterIndex(lua_State* L) { return LuaPushInt(L,OBJECT_START_MONSTER); }
static int Lua_GetMaxMonsterIndex(lua_State* L) { return LuaPushInt(L,MAX_OBJECT_MONSTER-1); }
static int Lua_GetGameServerCode(lua_State* L) { return LuaPushInt(L,gServerInfo.m_ServerCode); }
static int Lua_GetGameServerVersion(lua_State* L) { return LuaPushString(L,GAMESERVER_VERSION); }
static int Lua_GetGameServerProtocol(lua_State* L) { return LuaPushInt(L,GAMESERVER_LANGUAGE); }
static int Lua_GetGameServerCurUser(lua_State* L) { return LuaPushInt(L,gObjTotalUser); }
static int Lua_GetGameServerMaxUser(lua_State* L) { return LuaPushInt(L,gServerInfo.m_ServerMaxUserNumber); }

static int Lua_GetObjectConnected(lua_State* L)
{
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1));
	return LuaPushInt(L,(lpObj == 0) ? 0 : lpObj->Connected);
}

static int Lua_GetObjectType(lua_State* L)
{
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1));
	return LuaPushInt(L,(lpObj == 0) ? 0 : lpObj->Type);
}

static int Lua_GetObjectIndexByName(lua_State* L)
{
	const char* name = luaL_checkstring(L,1);

	for(int n=OBJECT_START_USER;n < MAX_OBJECT;n++)
	{
		if(gObj[n].Connected == OBJECT_ONLINE && _stricmp(gObj[n].Name,name) == 0)
		{
			return LuaPushInt(L,n);
		}
	}

	return LuaPushInt(L,-1);
}

static int Lua_GetObjectAccount(lua_State* L)
{
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1));
	return LuaPushString(L,(lpObj == 0) ? "" : lpObj->Account);
}

static int Lua_GetObjectName(lua_State* L)
{
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1));
	return LuaPushString(L,(lpObj == 0) ? "" : lpObj->Name);
}

static int Lua_GetObjectIpAddress(lua_State* L)
{
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1));
	return LuaPushString(L,(lpObj == 0) ? "" : lpObj->IpAddr);
}

static int Lua_GetObjectHardwareId(lua_State* L)
{
	return LuaPushString(L,"");
}

static int Lua_GetObjectPersonalCode(lua_State* L)
{
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1));
	return LuaPushString(L,(lpObj == 0) ? "" : lpObj->PersonalCode);
}

#define LUA_GET_INT_OBJECT_FUNCTION(functionName,fieldName) \
static int functionName(lua_State* L) \
{ \
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1)); \
	return LuaPushInt(L,(lpObj == 0) ? 0 : (int)lpObj->fieldName); \
}

#define LUA_GET_NUMBER_OBJECT_FUNCTION(functionName,fieldName) \
static int functionName(lua_State* L) \
{ \
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1)); \
	return LuaPushNumber(L,(lpObj == 0) ? 0 : (double)lpObj->fieldName); \
}

LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectClass,Class)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectChangeUp,ChangeUp)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectLevel,Level)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectLevelUpPoint,LevelUpPoint)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectMoney,Money)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectStrength,Strength)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectDexterity,Dexterity)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectVitality,Vitality)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectEnergy,Energy)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectLeadership,Leadership)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectAddStrength,AddStrength)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectAddDexterity,AddDexterity)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectAddVitality,AddVitality)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectAddEnergy,AddEnergy)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectAddLeadership,AddLeadership)
LUA_GET_NUMBER_OBJECT_FUNCTION(Lua_GetObjectLife,Life)
LUA_GET_NUMBER_OBJECT_FUNCTION(Lua_GetObjectMaxLife,MaxLife)
LUA_GET_NUMBER_OBJECT_FUNCTION(Lua_GetObjectMana,Mana)
LUA_GET_NUMBER_OBJECT_FUNCTION(Lua_GetObjectMaxMana,MaxMana)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectBP,BP)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectMaxBP,MaxBP)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectShield,Shield)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectMaxShield,MaxShield)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectPKCount,PKCount)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectPKLevel,PKLevel)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectPKTimer,PKTime)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectMap,Map)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectMapX,X)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectMapY,Y)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectAuthority,Authority)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectPartyNumber,PartyNumber)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectGuildNumber,GuildNumber)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectGuildStatus,GuildStatus)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectInterface,Interface.type)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectReset,Reset)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectMasterReset,MasterReset)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectAccountLevel,AccountLevel)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectCoin1,Coin1)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectCoin2,Coin2)
LUA_GET_INT_OBJECT_FUNCTION(Lua_GetObjectCoin3,Coin3)

static int Lua_GetObjectGuildName(lua_State* L)
{
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1));
	return LuaPushString(L,(lpObj == 0) ? "" : lpObj->GuildName);
}

static int Lua_GetObjectAccountExpireDate(lua_State* L)
{
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1));
	return LuaPushString(L,(lpObj == 0) ? "" : lpObj->AccountExpireDate);
}

static int Lua_GetObjectValue(lua_State* L)
{
	LPOBJ lpObj = LuaGetObject((int)luaL_checkinteger(L,1));
	const char* field = luaL_checkstring(L,2);

	if(lpObj == 0)
	{
		return LuaPushInt(L,0);
	}

#define LUA_FIELD_INT(name,member) if(_stricmp(field,name) == 0) return LuaPushInt(L,(int)lpObj->member)
#define LUA_FIELD_NUM(name,member) if(_stricmp(field,name) == 0) return LuaPushNumber(L,(double)lpObj->member)
#define LUA_FIELD_STR(name,member) if(_stricmp(field,name) == 0) return LuaPushString(L,lpObj->member)
	LUA_FIELD_STR("Account",Account);
	LUA_FIELD_STR("Name",Name);
	LUA_FIELD_INT("Class",Class);
	LUA_FIELD_INT("Level",Level);
	LUA_FIELD_INT("LevelUpPoint",LevelUpPoint);
	LUA_FIELD_INT("Money",Money);
	LUA_FIELD_INT("Strength",Strength);
	LUA_FIELD_INT("Dexterity",Dexterity);
	LUA_FIELD_INT("Vitality",Vitality);
	LUA_FIELD_INT("Energy",Energy);
	LUA_FIELD_INT("Leadership",Leadership);
	LUA_FIELD_NUM("Life",Life);
	LUA_FIELD_NUM("MaxLife",MaxLife);
	LUA_FIELD_NUM("Mana",Mana);
	LUA_FIELD_NUM("MaxMana",MaxMana);
	LUA_FIELD_INT("BP",BP);
	LUA_FIELD_INT("MaxBP",MaxBP);
	LUA_FIELD_INT("Shield",Shield);
	LUA_FIELD_INT("MaxShield",MaxShield);
	LUA_FIELD_INT("Map",Map);
	LUA_FIELD_INT("X",X);
	LUA_FIELD_INT("Y",Y);
	LUA_FIELD_INT("Reset",Reset);
	LUA_FIELD_INT("MasterReset",MasterReset);
	LUA_FIELD_INT("Coin1",Coin1);
	LUA_FIELD_INT("Coin2",Coin2);
	LUA_FIELD_INT("Coin3",Coin3);
#undef LUA_FIELD_INT
#undef LUA_FIELD_NUM
#undef LUA_FIELD_STR

	return LuaPushInt(L,0);
}

#define LUA_SET_INT_OBJECT_FUNCTION(functionName,fieldName) \
static int functionName(lua_State* L) \
{ \
	LPOBJ lpObj = LuaGetUser(L,1); \
	int value = (int)luaL_checkinteger(L,2); \
	if(lpObj == 0) return LuaPushBool(L,false); \
	lpObj->fieldName = value; \
	LuaUpdateCharacter(lpObj,true); \
	return LuaPushBool(L,true); \
}

#define LUA_SET_NUMBER_OBJECT_FUNCTION(functionName,fieldName) \
static int functionName(lua_State* L) \
{ \
	LPOBJ lpObj = LuaGetUser(L,1); \
	double value = luaL_checknumber(L,2); \
	if(lpObj == 0) return LuaPushBool(L,false); \
	lpObj->fieldName = (float)value; \
	LuaUpdateCharacter(lpObj,true); \
	return LuaPushBool(L,true); \
}

LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectLevel,Level)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectLevelUpPoint,LevelUpPoint)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectMoney,Money)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectStrength,Strength)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectDexterity,Dexterity)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectVitality,Vitality)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectEnergy,Energy)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectLeadership,Leadership)
LUA_SET_NUMBER_OBJECT_FUNCTION(Lua_SetObjectLife,Life)
LUA_SET_NUMBER_OBJECT_FUNCTION(Lua_SetObjectMaxLife,MaxLife)
LUA_SET_NUMBER_OBJECT_FUNCTION(Lua_SetObjectMana,Mana)
LUA_SET_NUMBER_OBJECT_FUNCTION(Lua_SetObjectMaxMana,MaxMana)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectBP,BP)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectMaxBP,MaxBP)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectShield,Shield)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectMaxShield,MaxShield)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectPKCount,PKCount)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectPKLevel,PKLevel)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectPKTimer,PKTime)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectReset,Reset)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectMasterReset,MasterReset)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectCoin1,Coin1)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectCoin2,Coin2)
LUA_SET_INT_OBJECT_FUNCTION(Lua_SetObjectCoin3,Coin3)

static int Lua_SetObjectValue(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	const char* field = luaL_checkstring(L,2);
	int value = (int)luaL_checkinteger(L,3);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

#define LUA_SET_FIELD_INT(name,member) if(_stricmp(field,name) == 0) { lpObj->member = value; LuaUpdateCharacter(lpObj,true); return LuaPushBool(L,true); }
	LUA_SET_FIELD_INT("Level",Level);
	LUA_SET_FIELD_INT("LevelUpPoint",LevelUpPoint);
	LUA_SET_FIELD_INT("Money",Money);
	LUA_SET_FIELD_INT("Strength",Strength);
	LUA_SET_FIELD_INT("Dexterity",Dexterity);
	LUA_SET_FIELD_INT("Vitality",Vitality);
	LUA_SET_FIELD_INT("Energy",Energy);
	LUA_SET_FIELD_INT("Leadership",Leadership);
	LUA_SET_FIELD_INT("BP",BP);
	LUA_SET_FIELD_INT("MaxBP",MaxBP);
	LUA_SET_FIELD_INT("Shield",Shield);
	LUA_SET_FIELD_INT("MaxShield",MaxShield);
	LUA_SET_FIELD_INT("Reset",Reset);
	LUA_SET_FIELD_INT("MasterReset",MasterReset);
	LUA_SET_FIELD_INT("Coin1",Coin1);
	LUA_SET_FIELD_INT("Coin2",Coin2);
	LUA_SET_FIELD_INT("Coin3",Coin3);
#undef LUA_SET_FIELD_INT

	return LuaPushBool(L,false);
}

static int Lua_SetObjectMap(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	int map = (int)luaL_checkinteger(L,2);
	int x = (int)luaL_checkinteger(L,3);
	int y = (int)luaL_checkinteger(L,4);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	gObjTeleport(lpObj->Index,map,x,y);
	return LuaPushBool(L,true);
}

static int Lua_ObjectCalcAttribute(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	LuaUpdateCharacter(lpObj,(lua_toboolean(L,2) != 0));
	return LuaPushBool(L,true);
}

static int Lua_NoticeSend(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	int type = (int)luaL_optinteger(L,2,1);
	const char* text = luaL_optstring(L,3,"");

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	gNotice.GCNoticeSend(lpObj->Index,(BYTE)type,0,0,0,0,0,(char*)"%s",text);
	return LuaPushBool(L,true);
}

static int Lua_NoticeSendToAll(lua_State* L)
{
	int type = (int)luaL_optinteger(L,1,1);
	const char* text = luaL_optstring(L,2,"");
	gNotice.GCNoticeSendToAll((BYTE)type,0,0,0,0,0,(char*)"%s",text);
	return 0;
}

static int Lua_NoticeColorSend(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	int args = lua_gettop(L);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	if(args <= 3)
	{
		int type = (int)luaL_optinteger(L,2,1);
		const char* text = luaL_optstring(L,3,"");
		gNotice.GCNoticeSend(lpObj->Index,(BYTE)type,0,0,0,0,0,(char*)"%s",text);
		return LuaPushBool(L,true);
	}

	int blink = (int)luaL_optinteger(L,2,1);
	int background = (int)luaL_optinteger(L,3,6);
	int color1 = (int)luaL_optinteger(L,4,1);
	int color2 = (int)luaL_optinteger(L,5,2);
	const char* text = luaL_optstring(L,6,"");

	gNotice.GCNoticeColorSend(lpObj->Index,blink,background,color1,color2,(char*)"%s",text);
	return LuaPushBool(L,true);
}

static int Lua_NoticeColorSendToAll(lua_State* L)
{
	int args = lua_gettop(L);

	if(args <= 2)
	{
		int type = (int)luaL_optinteger(L,1,1);
		const char* text = luaL_optstring(L,2,"");
		gNotice.GCNoticeSendToAll((BYTE)type,0,0,0,0,0,(char*)"%s",text);
		return 0;
	}

	int blink = (int)luaL_optinteger(L,1,1);
	int background = (int)luaL_optinteger(L,2,6);
	int color1 = (int)luaL_optinteger(L,3,1);
	int color2 = (int)luaL_optinteger(L,4,2);
	const char* text = luaL_optstring(L,5,"");

	gNotice.GCNoticeColorSendToAll(blink,background,color1,color2,(char*)"%s",text);
	return 0;
}

static int Lua_MessageSend(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	const char* text = luaL_optstring(L,2,"");

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	GCChatTargetNewSend(lpObj,-1,(char*)"%s",text);
	return LuaPushBool(L,true);
}

static int Lua_CommandSend(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	const char* text = luaL_checkstring(L,2);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	char command[256];
	_snprintf_s(command,sizeof(command),_TRUNCATE,"%s",text);
	return LuaPushBool(L,(gCommandManager.ManagementCore(lpObj,command,-1) != 0));
}

static int Lua_MoveUser(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	int gate = (int)luaL_checkinteger(L,2);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	return LuaPushBool(L,(gObjMoveGate(lpObj->Index,gate) != 0));
}

static int Lua_MoveUserEx(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	int map = (int)luaL_checkinteger(L,2);
	int x = (int)luaL_checkinteger(L,3);
	int y = (int)luaL_checkinteger(L,4);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	gObjTeleport(lpObj->Index,map,x,y);
	return LuaPushBool(L,true);
}

static int Lua_AddEffect(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	int index = (int)luaL_checkinteger(L,2);
	int count = (int)luaL_optinteger(L,3,60);
	int value1 = (int)luaL_optinteger(L,4,0);
	int value2 = (int)luaL_optinteger(L,5,0);
	int value3 = (int)luaL_optinteger(L,6,0);
	int value4 = (int)luaL_optinteger(L,7,0);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	return LuaPushBool(L,gEffectManager.AddEffect(lpObj,0,index,count,(WORD)value1,(WORD)value2,(WORD)value3,(WORD)value4));
}

static int Lua_DelEffect(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	int index = (int)luaL_checkinteger(L,2);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	return LuaPushBool(L,gEffectManager.DelEffect(lpObj,index));
}

static int Lua_CheckEffect(lua_State* L)
{
	LPOBJ lpObj = LuaGetUser(L,1);
	int index = (int)luaL_checkinteger(L,2);

	if(lpObj == 0)
	{
		return LuaPushBool(L,false);
	}

	return LuaPushBool(L,gEffectManager.CheckEffect(lpObj,index));
}

static int Lua_ConfigReadNumber(lua_State* L)
{
	const char* section = luaL_checkstring(L,1);
	const char* key = luaL_checkstring(L,2);
	int def = (int)luaL_optinteger(L,3,0);
	const char* path = luaL_checkstring(L,4);
	return LuaPushInt(L,GetPrivateProfileInt(section,key,def,path));
}

static int Lua_ConfigReadString(lua_State* L)
{
	const char* section = luaL_checkstring(L,1);
	const char* key = luaL_checkstring(L,2);
	const char* def = luaL_optstring(L,3,"");
	const char* path = luaL_checkstring(L,4);
	char buff[512] = {0};
	GetPrivateProfileString(section,key,def,buff,sizeof(buff),path);
	return LuaPushString(L,buff);
}

static int Lua_ConfigWriteString(lua_State* L)
{
	const char* section = luaL_checkstring(L,1);
	const char* key = luaL_checkstring(L,2);
	const char* value = luaL_checkstring(L,3);
	const char* path = luaL_checkstring(L,4);
	return LuaPushBool(L,(WritePrivateProfileString(section,key,value,path) != 0));
}

static int Lua_RandomGetNumber(lua_State* L)
{
	int max = (int)luaL_checkinteger(L,1);

	if(max <= 0)
	{
		return LuaPushInt(L,0);
	}

	return LuaPushInt(L,(GetLargeRand()%max));
}

static int Lua_GetTick(lua_State* L)
{
	return LuaPushInt(L,(int)GetTickCount());
}

static int Lua_LuaSendToClient(lua_State* L)
{
	int aIndex = (int)luaL_checkinteger(L,1);
	const char* name = luaL_checkstring(L,2);
	const char* data = luaL_optstring(L,3,"");
	return LuaPushBool(L,gLuaScript.SendToClient(aIndex,name,data));
}

static int Lua_LuaSendToAll(lua_State* L)
{
	const char* name = luaL_checkstring(L,1);
	const char* data = luaL_optstring(L,2,"");
	gLuaScript.SendToAll(name,data);
	return 0;
}

static int Lua_LuaSendToMap(lua_State* L)
{
	int map = (int)luaL_checkinteger(L,1);
	const char* name = luaL_checkstring(L,2);
	const char* data = luaL_optstring(L,3,"");
	gLuaScript.SendToMap(map,name,data);
	return 0;
}

static int Lua_ReloadLua(lua_State* L)
{
	return LuaPushBool(L,gLuaScript.Reload());
}

CLuaScript::CLuaScript()
{
	this->m_State = 0;
	this->m_Loaded = false;
	this->m_LastTimerTick = 0;
}

CLuaScript::~CLuaScript()
{
	this->Close();
}

void CLuaScript::SetPackagePath()
{
	lua_State* L = LuaState(this->m_State);

	if(L == 0)
	{
		return;
	}

	const char* path = "..\\Data\\Script\\?.lua;..\\Data\\Script\\?\\init.lua;..\\Data\\Script\\System\\?.lua;..\\Data\\Script\\Events\\?.lua;..\\Data\\Script\\Custom\\?.lua";

	lua_getglobal(L,"package");
	lua_pushstring(L,path);
	lua_setfield(L,-2,"path");
	lua_pop(L,1);
}

void CLuaScript::RegisterFunctions()
{
	lua_State* L = LuaState(this->m_State);

	lua_register(L,"LogPrint",Lua_LogPrint);
	lua_register(L,"LogColor",Lua_LogColor);
	lua_register(L,"GetMaxIndex",Lua_GetMaxIndex);
	lua_register(L,"GetMinUserIndex",Lua_GetMinUserIndex);
	lua_register(L,"GetMaxUserIndex",Lua_GetMaxUserIndex);
	lua_register(L,"GetMinMonsterIndex",Lua_GetMinMonsterIndex);
	lua_register(L,"GetMaxMonsterIndex",Lua_GetMaxMonsterIndex);
	lua_register(L,"GetGameServerCode",Lua_GetGameServerCode);
	lua_register(L,"GetGameServerVersion",Lua_GetGameServerVersion);
	lua_register(L,"GetGameServerProtocol",Lua_GetGameServerProtocol);
	lua_register(L,"GetGameServerCurUser",Lua_GetGameServerCurUser);
	lua_register(L,"GetGameServerMaxUser",Lua_GetGameServerMaxUser);
	lua_register(L,"GetObjectConnected",Lua_GetObjectConnected);
	lua_register(L,"GetObjectType",Lua_GetObjectType);
	lua_register(L,"GetObjectIndexByName",Lua_GetObjectIndexByName);
	lua_register(L,"GetObjectAccount",Lua_GetObjectAccount);
	lua_register(L,"GetObjectName",Lua_GetObjectName);
	lua_register(L,"GetObjectIpAddress",Lua_GetObjectIpAddress);
	lua_register(L,"GetObjectHardwareId",Lua_GetObjectHardwareId);
	lua_register(L,"GetObjectPersonalCode",Lua_GetObjectPersonalCode);
	lua_register(L,"GetObjectClass",Lua_GetObjectClass);
	lua_register(L,"GetObjectChangeUp",Lua_GetObjectChangeUp);
	lua_register(L,"GetObjectLevel",Lua_GetObjectLevel);
	lua_register(L,"GetObjectLevelUpPoint",Lua_GetObjectLevelUpPoint);
	lua_register(L,"GetObjectMoney",Lua_GetObjectMoney);
	lua_register(L,"GetObjectStrength",Lua_GetObjectStrength);
	lua_register(L,"GetObjectDexterity",Lua_GetObjectDexterity);
	lua_register(L,"GetObjectVitality",Lua_GetObjectVitality);
	lua_register(L,"GetObjectEnergy",Lua_GetObjectEnergy);
	lua_register(L,"GetObjectLeadership",Lua_GetObjectLeadership);
	lua_register(L,"GetObjectAddStrength",Lua_GetObjectAddStrength);
	lua_register(L,"GetObjectAddDexterity",Lua_GetObjectAddDexterity);
	lua_register(L,"GetObjectAddVitality",Lua_GetObjectAddVitality);
	lua_register(L,"GetObjectAddEnergy",Lua_GetObjectAddEnergy);
	lua_register(L,"GetObjectAddLeadership",Lua_GetObjectAddLeadership);
	lua_register(L,"GetObjectLife",Lua_GetObjectLife);
	lua_register(L,"GetObjectMaxLife",Lua_GetObjectMaxLife);
	lua_register(L,"GetObjectMana",Lua_GetObjectMana);
	lua_register(L,"GetObjectMaxMana",Lua_GetObjectMaxMana);
	lua_register(L,"GetObjectBP",Lua_GetObjectBP);
	lua_register(L,"GetObjectMaxBP",Lua_GetObjectMaxBP);
	lua_register(L,"GetObjectShield",Lua_GetObjectShield);
	lua_register(L,"GetObjectMaxShield",Lua_GetObjectMaxShield);
	lua_register(L,"GetObjectPKCount",Lua_GetObjectPKCount);
	lua_register(L,"GetObjectPKLevel",Lua_GetObjectPKLevel);
	lua_register(L,"GetObjectPKTimer",Lua_GetObjectPKTimer);
	lua_register(L,"GetObjectMap",Lua_GetObjectMap);
	lua_register(L,"GetObjectMapX",Lua_GetObjectMapX);
	lua_register(L,"GetObjectMapY",Lua_GetObjectMapY);
	lua_register(L,"GetObjectAuthority",Lua_GetObjectAuthority);
	lua_register(L,"GetObjectPartyNumber",Lua_GetObjectPartyNumber);
	lua_register(L,"GetObjectGuildNumber",Lua_GetObjectGuildNumber);
	lua_register(L,"GetObjectGuildName",Lua_GetObjectGuildName);
	lua_register(L,"GetObjectGuildStatus",Lua_GetObjectGuildStatus);
	lua_register(L,"GetObjectInterface",Lua_GetObjectInterface);
	lua_register(L,"GetObjectReset",Lua_GetObjectReset);
	lua_register(L,"GetObjectMasterReset",Lua_GetObjectMasterReset);
	lua_register(L,"GetObjectAccountLevel",Lua_GetObjectAccountLevel);
	lua_register(L,"GetObjectAccountExpireDate",Lua_GetObjectAccountExpireDate);
	lua_register(L,"GetObjectCoin1",Lua_GetObjectCoin1);
	lua_register(L,"GetObjectCoin2",Lua_GetObjectCoin2);
	lua_register(L,"GetObjectCoin3",Lua_GetObjectCoin3);
	lua_register(L,"GetObjectValue",Lua_GetObjectValue);
	lua_register(L,"SetObjectLevel",Lua_SetObjectLevel);
	lua_register(L,"SetObjectLevelUpPoint",Lua_SetObjectLevelUpPoint);
	lua_register(L,"SetObjectMoney",Lua_SetObjectMoney);
	lua_register(L,"SetObjectStrength",Lua_SetObjectStrength);
	lua_register(L,"SetObjectDexterity",Lua_SetObjectDexterity);
	lua_register(L,"SetObjectVitality",Lua_SetObjectVitality);
	lua_register(L,"SetObjectEnergy",Lua_SetObjectEnergy);
	lua_register(L,"SetObjectLeadership",Lua_SetObjectLeadership);
	lua_register(L,"SetObjectLife",Lua_SetObjectLife);
	lua_register(L,"SetObjectMaxLife",Lua_SetObjectMaxLife);
	lua_register(L,"SetObjectMana",Lua_SetObjectMana);
	lua_register(L,"SetObjectMaxMana",Lua_SetObjectMaxMana);
	lua_register(L,"SetObjectBP",Lua_SetObjectBP);
	lua_register(L,"SetObjectMaxBP",Lua_SetObjectMaxBP);
	lua_register(L,"SetObjectShield",Lua_SetObjectShield);
	lua_register(L,"SetObjectMaxShield",Lua_SetObjectMaxShield);
	lua_register(L,"SetObjectPKCount",Lua_SetObjectPKCount);
	lua_register(L,"SetObjectPKLevel",Lua_SetObjectPKLevel);
	lua_register(L,"SetObjectPKTimer",Lua_SetObjectPKTimer);
	lua_register(L,"SetObjectMap",Lua_SetObjectMap);
	lua_register(L,"SetObjectReset",Lua_SetObjectReset);
	lua_register(L,"SetObjectMasterReset",Lua_SetObjectMasterReset);
	lua_register(L,"SetObjectCoin1",Lua_SetObjectCoin1);
	lua_register(L,"SetObjectCoin2",Lua_SetObjectCoin2);
	lua_register(L,"SetObjectCoin3",Lua_SetObjectCoin3);
	lua_register(L,"SetObjectValue",Lua_SetObjectValue);
	lua_register(L,"ObjectCalcAttribute",Lua_ObjectCalcAttribute);
	lua_register(L,"NoticeSend",Lua_NoticeSend);
	lua_register(L,"NoticeSendToAll",Lua_NoticeSendToAll);
	lua_register(L,"NoticeColorSend",Lua_NoticeColorSend);
	lua_register(L,"NoticeColorSendToAll",Lua_NoticeColorSendToAll);
	lua_register(L,"MessageSend",Lua_MessageSend);
	lua_register(L,"CommandSend",Lua_CommandSend);
	lua_register(L,"MoveUser",Lua_MoveUser);
	lua_register(L,"MoveUserEx",Lua_MoveUserEx);
	lua_register(L,"AddEffect",Lua_AddEffect);
	lua_register(L,"DelEffect",Lua_DelEffect);
	lua_register(L,"CheckEffect",Lua_CheckEffect);
	lua_register(L,"ConfigReadNumber",Lua_ConfigReadNumber);
	lua_register(L,"ConfigReadString",Lua_ConfigReadString);
	lua_register(L,"ConfigWriteString",Lua_ConfigWriteString);
	lua_register(L,"RandomGetNumber",Lua_RandomGetNumber);
	lua_register(L,"GetTick",Lua_GetTick);
	lua_register(L,"LuaSendToClient",Lua_LuaSendToClient);
	lua_register(L,"LuaSendToAll",Lua_LuaSendToAll);
	lua_register(L,"LuaSendToMap",Lua_LuaSendToMap);
	lua_register(L,"ReloadLua",Lua_ReloadLua);
}

bool CLuaScript::DoFile(const char* path)
{
	lua_State* L = LuaState(this->m_State);

	if(luaL_dofile(L,path) != 0)
	{
		LogAdd(LOG_RED,"[Lua] Error loading %s: %s",path,lua_tostring(L,-1));
		lua_pop(L,1);
		return false;
	}

	return true;
}

bool CLuaScript::Load()
{
	this->Close();

	this->m_State = luaL_newstate();

	if(this->m_State == 0)
	{
		LogAdd(LOG_RED,"[Lua] Could not create Lua state");
		return false;
	}

	lua_State* L = LuaState(this->m_State);
	luaL_openlibs(L);

	this->RegisterFunctions();
	this->SetPackagePath();

	if(this->DoFile("..\\Data\\Script\\ScriptMain.lua") == false)
	{
		this->Close();
		return false;
	}

	this->m_Loaded = true;
	this->m_LastTimerTick = GetTickCount();
	this->CallVoid("BridgeFunction_OnReadScript");
	LogAdd(LOG_GREEN,"[Lua] Server scripts loaded");
	return true;
}

bool CLuaScript::Reload()
{
	LogAdd(LOG_BLUE,"[Lua] Reload requested");
	return this->Load();
}

void CLuaScript::Close()
{
	lua_State* L = LuaState(this->m_State);

	if(L != 0)
	{
		if(this->m_Loaded != false)
		{
			this->CallVoid("BridgeFunction_OnShutScript");
		}

		lua_close(L);
	}

	this->m_State = 0;
	this->m_Loaded = false;
}

bool CLuaScript::CallVoid(const char* functionName)
{
	lua_State* L = LuaState(this->m_State);

	if(L == 0)
	{
		return false;
	}

	lua_getglobal(L,functionName);

	if(lua_isfunction(L,-1) == 0)
	{
		lua_pop(L,1);
		return false;
	}

	if(lua_pcall(L,0,0,0) != 0)
	{
		LogAdd(LOG_RED,"[Lua] %s error: %s",functionName,lua_tostring(L,-1));
		lua_pop(L,1);
		return false;
	}

	return true;
}

bool CLuaScript::CallVoidInt(const char* functionName,int value)
{
	lua_State* L = LuaState(this->m_State);

	if(L == 0)
	{
		return false;
	}

	lua_getglobal(L,functionName);

	if(lua_isfunction(L,-1) == 0)
	{
		lua_pop(L,1);
		return false;
	}

	lua_pushinteger(L,value);

	if(lua_pcall(L,1,0,0) != 0)
	{
		LogAdd(LOG_RED,"[Lua] %s error: %s",functionName,lua_tostring(L,-1));
		lua_pop(L,1);
		return false;
	}

	return true;
}

int CLuaScript::CallIntIntString(const char* functionName,int value,const char* text)
{
	lua_State* L = LuaState(this->m_State);

	if(L == 0)
	{
		return 0;
	}

	lua_getglobal(L,functionName);

	if(lua_isfunction(L,-1) == 0)
	{
		lua_pop(L,1);
		return 0;
	}

	lua_pushinteger(L,value);
	lua_pushstring(L,(text == 0) ? "" : text);

	if(lua_pcall(L,2,1,0) != 0)
	{
		LogAdd(LOG_RED,"[Lua] %s error: %s",functionName,lua_tostring(L,-1));
		lua_pop(L,1);
		return 0;
	}

	int result = (int)lua_tointeger(L,-1);
	lua_pop(L,1);
	return result;
}

void CLuaScript::CallPacket(int aIndex,const char* name,const char* data)
{
	lua_State* L = LuaState(this->m_State);

	if(L == 0)
	{
		return;
	}

	lua_getglobal(L,"BridgeFunction_OnClientPacket");

	if(lua_isfunction(L,-1) == 0)
	{
		lua_pop(L,1);
		return;
	}

	lua_pushinteger(L,aIndex);
	lua_pushstring(L,(name == 0) ? "" : name);
	lua_pushstring(L,(data == 0) ? "" : data);

	if(lua_pcall(L,3,0,0) != 0)
	{
		LogAdd(LOG_RED,"[Lua] BridgeFunction_OnClientPacket error: %s",lua_tostring(L,-1));
		lua_pop(L,1);
	}
}

void CLuaScript::TimerProc()
{
	if(this->m_Loaded == false)
	{
		return;
	}

	DWORD tick = GetTickCount();

	if((tick-this->m_LastTimerTick) < 1000)
	{
		return;
	}

	this->m_LastTimerTick = tick;
	this->CallVoid("BridgeFunction_OnTimerThread");
}

int CLuaScript::OnCommandManager(int aIndex,const char* message)
{
	if(this->m_Loaded == false)
	{
		return 0;
	}

	return this->CallIntIntString("BridgeFunction_OnCommandManager",aIndex,message);
}

void CLuaScript::OnCommandDone(int aIndex)
{
	if(this->m_Loaded != false)
	{
		this->CallVoidInt("BridgeFunction_OnCommandDone",aIndex);
	}
}

void CLuaScript::OnCharacterEntry(int aIndex)
{
	if(LuaScriptIsAdmin(aIndex) != false)
	{
		this->SendToClient(aIndex,"__nce_lua_control","admin_load");
		LogAdd(LOG_BLUE,"[Lua] Client Lua enabled for admin: %s",gObj[aIndex].Name);
	}
	else
	{
		this->SendToClient(aIndex,"__nce_lua_control","admin_close");
	}

	if(this->m_Loaded != false)
	{
		this->CallVoidInt("BridgeFunction_OnCharacterEntry",aIndex);
	}
}

void CLuaScript::OnCharacterClose(int aIndex)
{
	if(this->m_Loaded != false)
	{
		this->CallVoidInt("BridgeFunction_OnCharacterClose",aIndex);
	}
}

void CLuaScript::CGPacketRecv(int aIndex,BYTE* lpMsg)
{
	int packetSize = LuaPacketSize(lpMsg);

	if(packetSize < (int)sizeof(PMSG_LUA_SCRIPT_PACKET))
	{
		return;
	}

	PMSG_LUA_SCRIPT_PACKET* lpPacket = (PMSG_LUA_SCRIPT_PACKET*)lpMsg;
	WORD nameLen = lpPacket->nameLen;
	WORD dataLen = lpPacket->dataLen;

	if(nameLen == 0 || nameLen > LUA_SCRIPT_PACKET_MAX_NAME || dataLen > LUA_SCRIPT_PACKET_MAX_DATA)
	{
		return;
	}

	if((int)(sizeof(PMSG_LUA_SCRIPT_PACKET)+nameLen+dataLen) > packetSize)
	{
		return;
	}

	char name[LUA_SCRIPT_PACKET_MAX_NAME+1] = {0};
	char data[LUA_SCRIPT_PACKET_MAX_DATA+1] = {0};
	BYTE* payload = lpMsg+sizeof(PMSG_LUA_SCRIPT_PACKET);

	memcpy(name,payload,nameLen);

	if(dataLen > 0)
	{
		memcpy(data,payload+nameLen,dataLen);
	}

	this->CallPacket(aIndex,name,data);
}

bool CLuaScript::SendToClient(int aIndex,const char* name,const char* data)
{
	if(OBJECT_USER_RANGE(aIndex) == 0 || gObj[aIndex].Connected != OBJECT_ONLINE)
	{
		return false;
	}

	if(name == 0)
	{
		return false;
	}

	int nameLen = (int)strlen(name);
	int dataLen = (data == 0) ? 0 : (int)strlen(data);

	if(nameLen <= 0 || nameLen > LUA_SCRIPT_PACKET_MAX_NAME || dataLen > LUA_SCRIPT_PACKET_MAX_DATA)
	{
		return false;
	}

	int packetSize = sizeof(PMSG_LUA_SCRIPT_PACKET)+nameLen+dataLen;
	BYTE send[sizeof(PMSG_LUA_SCRIPT_PACKET)+LUA_SCRIPT_PACKET_MAX_NAME+LUA_SCRIPT_PACKET_MAX_DATA] = {0};
	PMSG_LUA_SCRIPT_PACKET* lpPacket = (PMSG_LUA_SCRIPT_PACKET*)send;
	lpPacket->header.set(LUA_SCRIPT_PACKET_HEAD,LUA_SCRIPT_PACKET_SUB,(WORD)packetSize);
	lpPacket->nameLen = (WORD)nameLen;
	lpPacket->dataLen = (WORD)dataLen;

	memcpy(send+sizeof(PMSG_LUA_SCRIPT_PACKET),name,nameLen);

	if(dataLen > 0)
	{
		memcpy(send+sizeof(PMSG_LUA_SCRIPT_PACKET)+nameLen,data,dataLen);
	}

	return DataSend(aIndex,send,packetSize);
}

void CLuaScript::SendToAll(const char* name,const char* data)
{
	for(int n=OBJECT_START_USER;n < MAX_OBJECT;n++)
	{
		if(gObj[n].Connected == OBJECT_ONLINE)
		{
			this->SendToClient(n,name,data);
		}
	}
}

void CLuaScript::SendToMap(int map,const char* name,const char* data)
{
	for(int n=OBJECT_START_USER;n < MAX_OBJECT;n++)
	{
		if(gObj[n].Connected == OBJECT_ONLINE && gObj[n].Map == map)
		{
			this->SendToClient(n,name,data);
		}
	}
}
