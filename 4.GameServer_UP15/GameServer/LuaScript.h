#pragma once

#include "Protocol.h"
#include "User.h"

#define LUA_SCRIPT_PACKET_HEAD 0xFA
#define LUA_SCRIPT_PACKET_SUB  0x30
#define LUA_SCRIPT_PACKET_MAX_NAME 64
#define LUA_SCRIPT_PACKET_MAX_DATA 900

struct PMSG_LUA_SCRIPT_PACKET
{
	PSWMSG_HEAD header;
	WORD nameLen;
	WORD dataLen;
};

class CLuaScript
{
public:
	CLuaScript();
	virtual ~CLuaScript();

	bool Load();
	bool Reload();
	void Close();
	void TimerProc();

	int OnCommandManager(int aIndex, const char* message);
	void OnCommandDone(int aIndex);
	void OnCharacterEntry(int aIndex);
	void OnCharacterClose(int aIndex);
	void CGPacketRecv(int aIndex, BYTE* lpMsg);

	bool SendToClient(int aIndex, const char* name, const char* data);
	void SendToAll(const char* name, const char* data);
	void SendToMap(int map, const char* name, const char* data);

	bool IsLoaded() const { return this->m_Loaded; }

private:
	void* m_State;
	bool m_Loaded;
	DWORD m_LastTimerTick;

	void RegisterFunctions();
	bool DoFile(const char* path);
	bool CallVoid(const char* functionName);
	bool CallVoidInt(const char* functionName, int value);
	int CallIntIntString(const char* functionName, int value, const char* text);
	void CallPacket(int aIndex, const char* name, const char* data);
	void SetPackagePath();
};

extern CLuaScript gLuaScript;
