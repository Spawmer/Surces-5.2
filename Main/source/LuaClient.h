#pragma once

#include "Protocol.h"

#define LUA_CLIENT_PACKET_HEAD 0xFA
#define LUA_CLIENT_PACKET_SUB  0x30
#define LUA_CLIENT_PACKET_MAX_NAME 64
#define LUA_CLIENT_PACKET_MAX_DATA 900

struct PMSG_LUA_CLIENT_PACKET
{
	PSWMSG_HEAD header;
	WORD nameLen;
	WORD dataLen;
};

class CLuaClient
{
public:
	CLuaClient();
	virtual ~CLuaClient();

	bool Load();
	bool Reload();
	void Close();
	bool IsLoaded() const { return this->m_Loaded; }
	bool IsAdminMode() const { return this->m_AdminMode; }
	void SetAdminMode(bool enabled) { this->m_AdminMode = enabled; }
	void TimerProc();
	void OnRender();
	void GCPacketRecv(BYTE* lpMsg,int size);
	bool SendToServer(const char* name,const char* data);

private:
	void* m_State;
	bool m_Loaded;
	bool m_AdminMode;
	DWORD m_LastTimerTick;

	void RegisterFunctions();
	void SetPackagePath();
	bool DoFile(const char* path);
	bool CallVoid(const char* functionName);
	bool CallVoidIntString(const char* functionName,int value,const char* text);
	void CallPacket(const char* name,const char* data);
};

extern CLuaClient gLuaClient;
