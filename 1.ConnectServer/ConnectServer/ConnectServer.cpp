#include "stdafx.h"
#include "resource.h"
#include "ConnectServer.h"
#include "MiniDump.h"
#include "Protect.h"
#include "ServerDisplayer.h"
#include "ServerList.h"
#include "SocketManager.h"
#include "SocketManagerUdp.h"
#include "ThemidaSDK.h"
#include "Util.h"

HINSTANCE hInst;
TCHAR szTitle[MAX_LOADSTRING];
TCHAR szWindowClass[MAX_LOADSTRING];
HWND hWnd;
char CustomerName[32];
char CustomerHardwareId[36];
long MaxIpConnection;
CONNECT_SERVER_CONFIG gConnectServerConfig;

void LoadConnectServerConfig()
{
	memset(&gConnectServerConfig,0,sizeof(gConnectServerConfig));

	GetPrivateProfileString("ConnectServerInfo","CustomerName","",CustomerName,sizeof(CustomerName),".\\ConnectServer.ini");

	GetPrivateProfileString("ConnectServerInfo","CustomerHardwareId","",CustomerHardwareId,sizeof(CustomerHardwareId),".\\ConnectServer.ini");

	gConnectServerConfig.ConnectServerPortTCP = (WORD)GetPrivateProfileInt("ConnectServerInfo","ConnectServerPortTCP",44405,".\\ConnectServer.ini");

	gConnectServerConfig.ConnectServerPortUDP = (WORD)GetPrivateProfileInt("ConnectServerInfo","ConnectServerPortUDP",55552,".\\ConnectServer.ini");

	MaxIpConnection = GetPrivateProfileInt("ConnectServerInfo","MaxIpConnection",10,".\\ConnectServer.ini");

	gConnectServerConfig.MD5Encryption = GetPrivateProfileInt("ConnectServerInfo","MD5Encryption",0,".\\ConnectServer.ini");

	GetPrivateProfileString("ConnectServerInfo","GameVersion","1.00",gConnectServerConfig.GameVersion,sizeof(gConnectServerConfig.GameVersion),".\\ConnectServer.ini");

	GetPrivateProfileString("ConnectServerInfo","ConnectServerODBC","muonline",gConnectServerConfig.ConnectServerODBC,sizeof(gConnectServerConfig.ConnectServerODBC),".\\ConnectServer.ini");

	GetPrivateProfileString("ConnectServerInfo","ConnectServerUSER","sa",gConnectServerConfig.ConnectServerUSER,sizeof(gConnectServerConfig.ConnectServerUSER),".\\ConnectServer.ini");

	GetPrivateProfileString("ConnectServerInfo","ConnectServerPASS","",gConnectServerConfig.ConnectServerPASS,sizeof(gConnectServerConfig.ConnectServerPASS),".\\ConnectServer.ini");

	gConnectServerConfig.RegisterIngameEnable = GetPrivateProfileInt("RegisterIngame","Enable",1,".\\ConnectServer.ini");

	gConnectServerConfig.RegisterIngamePacketTime = GetPrivateProfileInt("RegisterIngame","PacketTime",5,".\\ConnectServer.ini");

	gConnectServerConfig.RegisterIngameShowLog = GetPrivateProfileInt("RegisterIngame","ShowLog",1,".\\ConnectServer.ini");

	gConnectServerConfig.AntifloodEnable = GetPrivateProfileInt("Antiflood","Enable",0,".\\ConnectServer.ini");

	gConnectServerConfig.AntifloodMinTimeForUnBanIP = GetPrivateProfileInt("Antiflood","MinTimeForUnBanIP",2,".\\ConnectServer.ini");

	gConnectServerConfig.AntifloodMinTimeForConnect = GetPrivateProfileInt("Antiflood","MinTimeForConnect",3,".\\ConnectServer.ini");

	gConnectServerConfig.ServerInfoEnable = GetPrivateProfileInt("ServerInfo","Enable",1,".\\ConnectServer.ini");

	gConnectServerConfig.ServerInfoShowGMCount = GetPrivateProfileInt("ServerInfo","ShowGMCount",1,".\\ConnectServer.ini");

	gConnectServerConfig.ServerInfoShowVipCount = GetPrivateProfileInt("ServerInfo","ShowVipCount",1,".\\ConnectServer.ini");

	gConnectServerConfig.ServerInfoFakePlayers = GetPrivateProfileInt("ServerInfo","FakePlayers",0,".\\ConnectServer.ini");

	gConnectServerConfig.ServerInfoFakeVip = GetPrivateProfileInt("ServerInfo","FakeVip",0,".\\ConnectServer.ini");

	gConnectServerConfig.ServerInfoFakeGM = GetPrivateProfileInt("ServerInfo","FakeGM",0,".\\ConnectServer.ini");
}

int APIENTRY WinMain(HINSTANCE hInstance,HINSTANCE hPrevInstance,LPSTR lpCmdLine,int nCmdShow) // OK
{
	VM_START

	CMiniDump::Start();

	LoadString(hInstance,IDS_APP_TITLE,szTitle,MAX_LOADSTRING);
	LoadString(hInstance,IDC_CONNECTSERVER,szWindowClass,MAX_LOADSTRING);

	MyRegisterClass(hInstance);

	if(InitInstance(hInstance,nCmdShow) == 0)
	{
		return 0;
	}

	LoadConnectServerConfig();

	#if(PROTECT_STATE==1)

	#if(CONNECTSERVER_UPDATE>=801)
	gProtect.StartAuth(AUTH_SERVER_TYPE_S8_CONNECT_SERVER);
	#elif(CONNECTSERVER_UPDATE>=601)
	gProtect.StartAuth(AUTH_SERVER_TYPE_S6_CONNECT_SERVER);
	#elif(CONNECTSERVER_UPDATE>=401)
	gProtect.StartAuth(AUTH_SERVER_TYPE_S4_CONNECT_SERVER);
	#else
	gProtect.StartAuth(AUTH_SERVER_TYPE_S2_CONNECT_SERVER);
	#endif

	#endif

	char buff[256];

	wsprintf(buff,"[%s] %s ConnectServer (QueueSize : %d)",CONNECTSERVER_VERSION,CONNECTSERVER_CLIENT,0);

	SetWindowText(hWnd,buff);

	gServerDisplayer.Init(hWnd);

	LogAdd(LOG_BLUE,"[ConnectServerInfo] TCP:%d UDP:%d MaxIp:%d Version:%s",gConnectServerConfig.ConnectServerPortTCP,gConnectServerConfig.ConnectServerPortUDP,MaxIpConnection,gConnectServerConfig.GameVersion);

	LogAdd(LOG_BLUE,"[RegisterIngame] Enable:%d PacketTime:%d ShowLog:%d",gConnectServerConfig.RegisterIngameEnable,gConnectServerConfig.RegisterIngamePacketTime,gConnectServerConfig.RegisterIngameShowLog);

	WSADATA wsa;

	if(WSAStartup(MAKEWORD(2,2),&wsa) == 0)
	{
		if(gSocketManager.Start(gConnectServerConfig.ConnectServerPortTCP) != 0)
		{
			if(gSocketManagerUdp.Start(gConnectServerConfig.ConnectServerPortUDP) != 0)
			{
				gServerList.Load("ServerList.dat");

				SetTimer(hWnd,TIMER_1000,1000,0);

				SetTimer(hWnd,TIMER_5000,5000,0);
			}
		}
	}
	else
	{
		LogAdd(LOG_RED,"WSAStartup() failed with error: %d",WSAGetLastError());
	}

	gServerDisplayer.PaintAllInfo();

	gServerDisplayer.PaintName();

	SetTimer(hWnd,TIMER_2000,2000,0);

	HACCEL hAccelTable = LoadAccelerators(hInstance,(LPCTSTR)IDC_CONNECTSERVER);

	MSG msg;

	while(GetMessage(&msg,0,0,0) != 0)
	{
		if(TranslateAccelerator(msg.hwnd,hAccelTable,&msg) == 0)
		{
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}
	}

	CMiniDump::Clean();

	VM_END

	return msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance) // OK
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX);

	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = (WNDPROC)WndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIcon(hInstance,(LPCTSTR)IDI_CONNECTSERVER);
	wcex.hCursor = LoadCursor(0,IDC_ARROW);
	wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName = (LPCSTR)IDC_CONNECTSERVER;
	wcex.lpszClassName = szWindowClass;
	wcex.hIconSm = LoadIcon(wcex.hInstance,(LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance,int nCmdShow) // OK
{
	hInst = hInstance;

	hWnd = CreateWindow(szWindowClass,szTitle,WS_OVERLAPPEDWINDOW | WS_THICKFRAME,CW_USEDEFAULT,0,600,600,0,0,hInstance,0);

	if(hWnd == 0)
	{
		return 0;
	}

	ShowWindow(hWnd,nCmdShow);
	UpdateWindow(hWnd);
	return 1;
}

LRESULT CALLBACK WndProc(HWND hWnd,UINT message,WPARAM wParam,LPARAM lParam) // OK
{
	switch(message)
	{
		case WM_COMMAND:
			switch(LOWORD(wParam))
			{
				case IDM_ABOUT:
					DialogBox(hInst,(LPCTSTR)IDD_ABOUTBOX,hWnd,(DLGPROC)About);
					break;
				case IDM_EXIT:
					if(MessageBox(0,"Are you sure to terminate ConnectServer?","Ask terminate server",MB_YESNO | MB_ICONQUESTION) == IDYES)
					{
						DestroyWindow(hWnd);
					}
					break;
				case IDM_RELOAD_RELOADSERVERLIST:
					gServerList.Load("ServerList.dat");
					break;
				default:
					return DefWindowProc(hWnd,message,wParam,lParam);
			}
			break;
		case WM_TIMER:
			switch(wParam)
			{
				case TIMER_1000:
					gServerList.MainProc();
					break;
				case TIMER_2000:
					gServerDisplayer.Run();
					break;
				case TIMER_5000:
					ConnectServerTimeoutProc();
					break;
				default:
					break;
			}
			break;
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		default:
			return DefWindowProc(hWnd,message,wParam,lParam);
	}

	return 0;
}

LRESULT CALLBACK About(HWND hDlg,UINT message,WPARAM wParam,LPARAM lParam) // OK
{
	switch(message)
	{
		case WM_INITDIALOG:
			return 1;
		case WM_COMMAND:
			if(LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
			{
				EndDialog(hDlg,LOWORD(wParam));
				return 1;
			}
			break;
	}

	return 0;
}
