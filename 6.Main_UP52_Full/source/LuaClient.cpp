#include "stdafx.h"
#include "LuaClient.h"
#include "CBInterface.h"
#include "Protocol.h"
#include "ZzzOpenglUtil.h"
#include "..\\..\\Util\\lua\\include\\lua.hpp"

#include <string>
#include <stdio.h>
#include <vector>
#include <algorithm>

#pragma comment(lib,"..\\Util\\lua\\lib\\lua52.lib")
#pragma comment(lib,"legacy_stdio_definitions.lib")

CLuaClient gLuaClient;

#if _MSC_VER >= 1900
extern "C" FILE* __cdecl __iob_func(void)
{
	static FILE iob[] = { *stdin, *stdout, *stderr };
	return iob;
}
#endif

static lua_State* ClientLuaState(void* state)
{
	return reinterpret_cast<lua_State*>(state);
}

static int ClientPushBool(lua_State* L,bool value)
{
	lua_pushboolean(L,(value != false));
	return 1;
}

static int ClientPushInt(lua_State* L,int value)
{
	lua_pushinteger(L,value);
	return 1;
}

static int ClientPushString(lua_State* L,const char* value)
{
	lua_pushstring(L,(value == 0) ? "" : value);
	return 1;
}

static float LuaColorFloat(lua_State* L,int index,float def)
{
	if(lua_isnoneornil(L,index) != 0)
	{
		return def;
	}

	float value = (float)lua_tonumber(L,index);

	if(value > 1.0f)
	{
		value /= 255.0f;
	}

	if(value < 0.0f)
	{
		value = 0.0f;
	}

	if(value > 1.0f)
	{
		value = 1.0f;
	}

	return value;
}

static void LuaDebugLog(const char* text)
{
	OutputDebugStringA((text == 0) ? "" : text);
}

static bool LuaDirectoryExists(const char* path)
{
	DWORD attr = GetFileAttributesA(path);
	return (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0);
}

static int Lua_LoadFolder(lua_State* L,const char* path)
{
	char search[MAX_PATH] = {0};
	_snprintf_s(search,sizeof(search),_TRUNCATE,"%s\\*.lua",path);

	WIN32_FIND_DATAA data;
	HANDLE handle = FindFirstFileA(search,&data);

	if(handle == INVALID_HANDLE_VALUE)
	{
		return 0;
	}

	std::vector<std::string> files;

	do
	{
		if((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
		{
			continue;
		}

		char file[MAX_PATH] = {0};
		_snprintf_s(file,sizeof(file),_TRUNCATE,"%s\\%s",path,data.cFileName);
		files.push_back(file);
	}
	while(FindNextFileA(handle,&data) != 0);

	FindClose(handle);
	std::sort(files.begin(),files.end());

	int loaded = 0;

	for(std::vector<std::string>::iterator it = files.begin(); it != files.end(); ++it)
	{
		if(luaL_dofile(L,it->c_str()) != 0)
		{
			const char* error = lua_tostring(L,-1);
			char buff[1024];
			_snprintf_s(buff,sizeof(buff),_TRUNCATE,"[LuaClient] Error loading %s: %s\r\n",it->c_str(),(error == 0) ? "" : error);
			LuaDebugLog(buff);
			lua_pop(L,1);
			continue;
		}

		loaded++;
	}

	return loaded;
}

static int Lua_OpenFolder(lua_State* L)
{
	const char* folder = luaL_checkstring(L,1);

	if(folder == 0 || folder[0] == 0)
	{
		return ClientPushInt(L,0);
	}

	char path[MAX_PATH] = {0};
	const char* candidates[] =
	{
		"Data\\KGData\\Lua\\Manager\\%s",
		"Data\\KGData\\Lua\\%s",
		"Data\\KGData\\Lua\\Controller\\%s",
		"Data\\Custom\\Script\\%s"
	};

	for(int n=0;n < (int)(sizeof(candidates)/sizeof(candidates[0]));n++)
	{
		_snprintf_s(path,sizeof(path),_TRUNCATE,candidates[n],folder);

		if(LuaDirectoryExists(path) == false)
		{
			continue;
		}

		return ClientPushInt(L,Lua_LoadFolder(L,path));
	}

	char buff[512];
	_snprintf_s(buff,sizeof(buff),_TRUNCATE,"[LuaClient] OpenFolder could not find '%s'\r\n",folder);
	LuaDebugLog(buff);
	return ClientPushInt(L,0);
}

static int Lua_ClientLog(lua_State* L)
{
	const char* text = luaL_optstring(L,1,"");
	char buff[1024];
	_snprintf_s(buff,sizeof(buff),_TRUNCATE,"[LuaClient] %s\r\n",text);
	OutputDebugStringA(buff);
	return 0;
}

static int Lua_DrawText(lua_State* L)
{
	int x = (int)luaL_checkinteger(L,1);
	int y = (int)luaL_checkinteger(L,2);
	const char* text = luaL_checkstring(L,3);
	int width = (int)luaL_optinteger(L,4,200);
	int align = (int)luaL_optinteger(L,5,0);
	DWORD color = (DWORD)luaL_optinteger(L,6,eWhite);

	return ClientPushInt(L,gInterface.DrawFormat(color,x,y,width,align,"%s",text));
}

static int Lua_DrawBox(lua_State* L)
{
	float x = (float)luaL_checknumber(L,1);
	float y = (float)luaL_checknumber(L,2);
	float w = (float)luaL_checknumber(L,3);
	float h = (float)luaL_checknumber(L,4);
	float r = LuaColorFloat(L,5,0.0f);
	float g = LuaColorFloat(L,6,0.0f);
	float b = LuaColorFloat(L,7,0.0f);
	float a = LuaColorFloat(L,8,0.65f);

	gInterface.DrawBarForm(x,y,w,h,r,g,b,a);
	return 0;
}

static int Lua_KGERenderText(lua_State* L)
{
	int x = (int)luaL_checkinteger(L,1);
	int y = (int)luaL_checkinteger(L,2);
	const char* text = luaL_checkstring(L,3);
	int width = (int)luaL_optinteger(L,4,200);
	int align = (int)luaL_optinteger(L,5,0);
	DWORD color = (DWORD)luaL_optinteger(L,6,eWhite);

	return ClientPushInt(L,gInterface.DrawFormat(color,x,y,width,align,"%s",text));
}

static int Lua_KGEDrawBar(lua_State* L)
{
	float x = (float)luaL_checknumber(L,1);
	float y = (float)luaL_checknumber(L,2);
	float w = (float)luaL_checknumber(L,3);
	float h = (float)luaL_checknumber(L,4);
	float r = LuaColorFloat(L,5,0.0f);
	float g = LuaColorFloat(L,6,0.0f);
	float b = LuaColorFloat(L,7,0.0f);
	float a = LuaColorFloat(L,8,0.65f);

	gInterface.DrawBarForm(x,y,w,h,r,g,b,a);
	return 0;
}

static int Lua_KGENoop(lua_State* L)
{
	return 0;
}

static int Lua_KGENoopOne(lua_State* L)
{
	lua_pushinteger(L,0);
	return 1;
}

static int Lua_ClientMessage(lua_State* L)
{
	int mode = (int)luaL_optinteger(L,1,1);
	const char* text = luaL_optstring(L,2,"");
	return ClientPushInt(L,gInterface.DrawMessage(mode,"%s",text));
}

static int Lua_OpenMessageBox(lua_State* L)
{
	const char* caption = luaL_optstring(L,1,"NCEmulator");
	const char* text = luaL_optstring(L,2,"");
	gInterface.OpenMessageBox((char*)caption,(char*)"%s",text);
	return 0;
}

static int Lua_GetScreenWidth(lua_State* L) { return ClientPushInt(L,DisplayWin); }
static int Lua_GetScreenHeight(lua_State* L) { return ClientPushInt(L,DisplayHeight); }
static int Lua_GetMouseX(lua_State* L) { return ClientPushInt(L,MouseX); }
static int Lua_GetMouseY(lua_State* L) { return ClientPushInt(L,MouseY); }
static int Lua_MousePosX(lua_State* L) { return ClientPushInt(L,MouseX); }
static int Lua_MousePosY(lua_State* L) { return ClientPushInt(L,MouseY); }
static int Lua_IsMouseLeftDown(lua_State* L) { return ClientPushBool(L,MouseLButton); }
static int Lua_IsMouseLeftPush(lua_State* L) { return ClientPushBool(L,MouseLButtonPush); }
static int Lua_IsMouseLeftPop(lua_State* L) { return ClientPushBool(L,MouseLButtonPop); }
static int Lua_IsKeyPressed(lua_State* L)
{
	int vk = (int)luaL_checkinteger(L,1);
	return ClientPushBool(L,((GetAsyncKeyState(vk)&0x8000) != 0));
}

static int Lua_LuaSendToServer(lua_State* L)
{
	const char* name = luaL_checkstring(L,1);
	const char* data = luaL_optstring(L,2,"");
	return ClientPushBool(L,gLuaClient.SendToServer(name,data));
}

static int Lua_ReloadClientScripts(lua_State* L)
{
	return ClientPushBool(L,gLuaClient.Reload());
}

static int Lua_IsClientLuaAdmin(lua_State* L)
{
	return ClientPushBool(L,gLuaClient.IsAdminMode());
}

CLuaClient::CLuaClient()
{
	this->m_State = 0;
	this->m_Loaded = false;
	this->m_AdminMode = false;
	this->m_LastTimerTick = 0;
}

CLuaClient::~CLuaClient()
{
	this->Close();
}

void CLuaClient::SetPackagePath()
{
	lua_State* L = ClientLuaState(this->m_State);

	if(L == 0)
	{
		return;
	}

	lua_getglobal(L,"package");
	lua_pushstring(L,
		"Data\\KGData\\Lua\\?.lua;"
		"Data\\KGData\\Lua\\?\\init.lua;"
		"Data\\KGData\\Lua\\Controller\\?.lua;"
		"Data\\KGData\\Lua\\Manager\\?.lua;"
		"Data\\KGData\\Lua\\Manager\\Definitions\\?.lua;"
		"Data\\KGData\\Lua\\Manager\\Interface\\?.lua;"
		"Data\\KGData\\Lua\\Configs\\?.lua;"
		"Data\\KGData\\Lua\\CharacterSystem\\?.lua;"
		"Data\\KGData\\Lua\\EffectSystem\\?.lua;"
		"Data\\KGData\\Lua\\MiniMap\\?.lua;"
		"Data\\Custom\\Script\\?.lua;"
		"Data\\Custom\\Script\\System\\?.lua;"
		"Data\\Custom\\Script\\Custom\\?.lua;"
		"Data\\Custom\\Script\\Admin\\?.lua");
	lua_setfield(L,-2,"path");
	lua_pop(L,1);
}

void CLuaClient::RegisterFunctions()
{
	lua_State* L = ClientLuaState(this->m_State);

	lua_register(L,"OpenFolder",Lua_OpenFolder);
	lua_register(L,"ClientLog",Lua_ClientLog);
	lua_register(L,"DrawText",Lua_DrawText);
	lua_register(L,"DrawBox",Lua_DrawBox);
	lua_register(L,"ClientMessage",Lua_ClientMessage);
	lua_register(L,"OpenMessageBox",Lua_OpenMessageBox);
	lua_register(L,"GetScreenWidth",Lua_GetScreenWidth);
	lua_register(L,"GetScreenHeight",Lua_GetScreenHeight);
	lua_register(L,"GetMouseX",Lua_GetMouseX);
	lua_register(L,"GetMouseY",Lua_GetMouseY);
	lua_register(L,"MousePosX",Lua_MousePosX);
	lua_register(L,"MousePosY",Lua_MousePosY);
	lua_register(L,"IsMouseLeftDown",Lua_IsMouseLeftDown);
	lua_register(L,"IsMouseLeftPush",Lua_IsMouseLeftPush);
	lua_register(L,"IsMouseLeftPop",Lua_IsMouseLeftPop);
	lua_register(L,"IsKeyPressed",Lua_IsKeyPressed);
	lua_register(L,"LuaSendToServer",Lua_LuaSendToServer);
	lua_register(L,"ReloadClientScripts",Lua_ReloadClientScripts);
	lua_register(L,"IsClientLuaAdmin",Lua_IsClientLuaAdmin);

	// Aliases compatibles con scripts armados al estilo KGE.
	lua_register(L,"RenderText",Lua_KGERenderText);
	lua_register(L,"DrawBar",Lua_KGEDrawBar);
	lua_register(L,"ClearPacket",Lua_KGENoop);
	lua_register(L,"EnableAlphaTest",Lua_KGENoop);
	lua_register(L,"DisableAlphaBlend",Lua_KGENoop);
	lua_register(L,"glColor4f",Lua_KGENoop);
	lua_register(L,"LoadImage",Lua_KGENoopOne);
	lua_register(L,"LoadImageByDir",Lua_KGENoopOne);
	lua_register(L,"RenderImage",Lua_KGENoop);

	lua_pushinteger(L,eWhite); lua_setglobal(L,"COLOR_WHITE");
	lua_pushinteger(L,eYellow); lua_setglobal(L,"COLOR_YELLOW");
	lua_pushinteger(L,eGold); lua_setglobal(L,"COLOR_GOLD");
	lua_pushinteger(L,eRed); lua_setglobal(L,"COLOR_RED");
	lua_pushinteger(L,eBlue); lua_setglobal(L,"COLOR_BLUE");
	lua_pushinteger(L,eExcellent); lua_setglobal(L,"COLOR_GREEN");
}

bool CLuaClient::DoFile(const char* path)
{
	lua_State* L = ClientLuaState(this->m_State);

	if(luaL_dofile(L,path) != 0)
	{
		const char* error = lua_tostring(L,-1);
		char buff[1024];
		_snprintf_s(buff,sizeof(buff),_TRUNCATE,"[LuaClient] Error loading %s: %s\r\n",path,(error == 0) ? "" : error);
		OutputDebugStringA(buff);
		lua_pop(L,1);
		return false;
	}

	return true;
}

bool CLuaClient::Load()
{
	this->Close();

	this->m_State = luaL_newstate();

	if(this->m_State == 0)
	{
		OutputDebugStringA("[LuaClient] Could not create Lua state\r\n");
		return false;
	}

	lua_State* L = ClientLuaState(this->m_State);
	luaL_openlibs(L);

	this->RegisterFunctions();
	this->SetPackagePath();

	if(this->DoFile("Data\\KGData\\Lua\\Controller\\Interface.lua") == false)
	{
		this->Close();
		return false;
	}

	this->m_Loaded = true;
	this->m_LastTimerTick = GetTickCount();
	this->CallVoid("BridgeFunction_OnLoad");
	this->CallVoid("FinalBoot");
	this->CallVoid("LoadImages");
	OutputDebugStringA("[LuaClient] Scripts loaded\r\n");
	return true;
}

bool CLuaClient::Reload()
{
	return this->Load();
}

void CLuaClient::Close()
{
	lua_State* L = ClientLuaState(this->m_State);

	if(L != 0)
	{
		if(this->m_Loaded != false)
		{
			this->CallVoid("BridgeFunction_OnUnload");
		}

		lua_close(L);
	}

	this->m_State = 0;
	this->m_Loaded = false;
}

bool CLuaClient::CallVoid(const char* functionName)
{
	lua_State* L = ClientLuaState(this->m_State);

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
		OutputDebugStringA(lua_tostring(L,-1));
		OutputDebugStringA("\r\n");
		lua_pop(L,1);
		return false;
	}

	return true;
}

bool CLuaClient::CallVoidIntString(const char* functionName,int value,const char* text)
{
	lua_State* L = ClientLuaState(this->m_State);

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
	lua_pushstring(L,(text == 0) ? "" : text);

	if(lua_pcall(L,2,0,0) != 0)
	{
		OutputDebugStringA(lua_tostring(L,-1));
		OutputDebugStringA("\r\n");
		lua_pop(L,1);
		return false;
	}

	return true;
}

void CLuaClient::TimerProc()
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

void CLuaClient::OnRender()
{
	if(this->m_Loaded == false)
	{
		return;
	}

	this->CallVoid("BeforeMainProc");
	this->CallVoid("MainProc");
	this->CallVoid("UpdateMouse");
	this->CallVoid("UpdateKey");
	this->CallVoid("UpdateProc");
	this->CallVoid("BridgeFunction_OnRender");
}

void CLuaClient::CallPacket(const char* name,const char* data)
{
	lua_State* L = ClientLuaState(this->m_State);

	if(L == 0)
	{
		return;
	}

	lua_pushstring(L,(name == 0) ? "" : name);
	lua_setglobal(L,"NCE_PACKET_CHANNEL");
	lua_pushstring(L,(data == 0) ? "" : data);
	lua_setglobal(L,"NCE_PACKET_DATA");

	this->CallVoidIntString("ClientProtocol",LUA_CLIENT_PACKET_SUB,name);

	lua_getglobal(L,"BridgeFunction_OnServerPacket");

	if(lua_isfunction(L,-1) == 0)
	{
		lua_pop(L,1);
		return;
	}

	lua_pushstring(L,(name == 0) ? "" : name);
	lua_pushstring(L,(data == 0) ? "" : data);

	if(lua_pcall(L,2,0,0) != 0)
	{
		OutputDebugStringA(lua_tostring(L,-1));
		OutputDebugStringA("\r\n");
		lua_pop(L,1);
	}
}

void CLuaClient::GCPacketRecv(BYTE* lpMsg,int size)
{
	if(size < (int)sizeof(PMSG_LUA_CLIENT_PACKET))
	{
		return;
	}

	PMSG_LUA_CLIENT_PACKET* lpPacket = (PMSG_LUA_CLIENT_PACKET*)lpMsg;
	WORD nameLen = lpPacket->nameLen;
	WORD dataLen = lpPacket->dataLen;

	if(nameLen == 0 || nameLen > LUA_CLIENT_PACKET_MAX_NAME || dataLen > LUA_CLIENT_PACKET_MAX_DATA)
	{
		return;
	}

	if((int)(sizeof(PMSG_LUA_CLIENT_PACKET)+nameLen+dataLen) > size)
	{
		return;
	}

	char name[LUA_CLIENT_PACKET_MAX_NAME+1] = {0};
	char data[LUA_CLIENT_PACKET_MAX_DATA+1] = {0};
	BYTE* payload = lpMsg+sizeof(PMSG_LUA_CLIENT_PACKET);

	memcpy(name,payload,nameLen);

	if(dataLen > 0)
	{
		memcpy(data,payload+nameLen,dataLen);
	}

	if(_stricmp(name,"__nce_lua_control") == 0)
	{
		if(_stricmp(data,"admin_load") == 0)
		{
			this->SetAdminMode(true);
			this->Reload();
		}
		else if(_stricmp(data,"admin_reload") == 0)
		{
			this->SetAdminMode(true);
			this->Reload();
		}
		else if(_stricmp(data,"admin_close") == 0)
		{
			this->SetAdminMode(false);
			this->Reload();
		}

		return;
	}

	if(this->m_Loaded == false)
	{
		return;
	}

	this->CallPacket(name,data);
}

bool CLuaClient::SendToServer(const char* name,const char* data)
{
	if(name == 0)
	{
		return false;
	}

	int nameLen = (int)strlen(name);
	int dataLen = (data == 0) ? 0 : (int)strlen(data);

	if(nameLen <= 0 || nameLen > LUA_CLIENT_PACKET_MAX_NAME || dataLen > LUA_CLIENT_PACKET_MAX_DATA)
	{
		return false;
	}

	int packetSize = sizeof(PMSG_LUA_CLIENT_PACKET)+nameLen+dataLen;
	BYTE send[sizeof(PMSG_LUA_CLIENT_PACKET)+LUA_CLIENT_PACKET_MAX_NAME+LUA_CLIENT_PACKET_MAX_DATA] = {0};
	PMSG_LUA_CLIENT_PACKET* lpPacket = (PMSG_LUA_CLIENT_PACKET*)send;
	lpPacket->header.set(LUA_CLIENT_PACKET_HEAD,LUA_CLIENT_PACKET_SUB,(WORD)packetSize);
	lpPacket->nameLen = (WORD)nameLen;
	lpPacket->dataLen = (WORD)dataLen;

	memcpy(send+sizeof(PMSG_LUA_CLIENT_PACKET),name,nameLen);

	if(dataLen > 0)
	{
		memcpy(send+sizeof(PMSG_LUA_CLIENT_PACKET)+nameLen,data,dataLen);
	}

	DataSend(send,packetSize);
	return true;
}
