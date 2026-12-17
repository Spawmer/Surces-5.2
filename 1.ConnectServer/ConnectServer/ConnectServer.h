#pragma once

#define MAX_LOADSTRING 100

#define TIMER_1000 100
#define TIMER_2000 101
#define TIMER_5000 102

struct CONNECT_SERVER_CONFIG
{
	WORD ConnectServerPortTCP;
	WORD ConnectServerPortUDP;
	BOOL MD5Encryption;
	char GameVersion[16];
	char ConnectServerODBC[64];
	char ConnectServerUSER[64];
	char ConnectServerPASS[64];
	BOOL RegisterIngameEnable;
	DWORD RegisterIngamePacketTime;
	BOOL RegisterIngameShowLog;
	BOOL AntifloodEnable;
	DWORD AntifloodMinTimeForUnBanIP;
	DWORD AntifloodMinTimeForConnect;
	BOOL ServerInfoEnable;
	BOOL ServerInfoShowGMCount;
	BOOL ServerInfoShowVipCount;
	int ServerInfoFakePlayers;
	int ServerInfoFakeVip;
	int ServerInfoFakeGM;
};

extern CONNECT_SERVER_CONFIG gConnectServerConfig;

ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE hInstance,int nCmdShow);
LRESULT CALLBACK WndProc(HWND hWnd,UINT message,WPARAM wParam,LPARAM lParam);
LRESULT CALLBACK About(HWND hDlg,UINT message,WPARAM wParam,LPARAM lParam);
void LoadConnectServerConfig();
