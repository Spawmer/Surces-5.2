#include "stdafx.h"
#include "Protect.h"
#include ".\\Utilities\\CCRC32.H"
#include "Util.h"
#include "MainLoad.h"
#include "BuffIcon.h"
#include "TrayMode.h"
#include "CustomEventTime.h"
#include "CustomItemStack.h"
#include "CustomRingPen.h"
#include "CustomLucChien.h"
#include "LuaClient.h"
MainLoad gMainLoad;

MainLoad::MainLoad()
{
	
}
MainLoad::~MainLoad()
{

}
void StartAddress(LPVOID lpThreadParameter)
{
	HANDLE v1;
	HANDLE v2;

	while (TRUE)
	{
		Sleep(5000);

		v1 = GetCurrentProcess();
		SetProcessWorkingSetSize(v1, 0xFFFFFFFF, 0xFFFFFFFF);

		v2 = GetCurrentProcess();
		SetThreadPriority(v2, -2);
	}
}

static void ApplyEncodedData(bool applyConnectionInfo)
{
	if(applyConnectionInfo != false)
	{
		szServerIpAddress = gProtect.m_MainInfo.IpAddress;
		g_ServerPort = gProtect.m_MainInfo.IpAddressPort;
		memcpy(Serial, gProtect.m_MainInfo.ClientSerial, sizeof(Serial));
		Version[0] = (BYTE)gProtect.m_MainInfo.ClientVersion[0] + 1;
		Version[1] = (BYTE)gProtect.m_MainInfo.ClientVersion[2] + 2;
		Version[2] = (BYTE)gProtect.m_MainInfo.ClientVersion[3] + 3;
		Version[3] = (BYTE)gProtect.m_MainInfo.ClientVersion[5] + 4;
		Version[4] = (BYTE)gProtect.m_MainInfo.ClientVersion[6] + 5;
	}

	gCustomMessage.LoadEng(gProtect.m_MainInfo.EngCustomMessageInfo);

	gCustomMessage.LoadVtm(gProtect.m_MainInfo.VtmCustomMessageInfo);

	gCustomBattleGloves.Load(gProtect.m_MainInfo.CustomGloves);
	gCustomJewel.Load(gProtect.m_MainInfo.CustomJewelInfo);
	
	gCustomWing.Load(gProtect.m_MainInfo.CustomWingInfo);
	gCustomItem.Load(gProtect.m_MainInfo.CustomItemInfo);

	gCustomLucChien.Load(gProtect.m_MainInfo.m_LucChienDataItem);

	gCloak.Load(gProtect.m_MainInfo.m_CustomCloak);
	gCloak.LoadCEffect(gProtect.m_MainInfo.m_CustomCEffect);

	gCustomWingEffect.Load(gProtect.m_MainInfo.CustomWingEffectInfo);
	gDynamicWingEffect.Load(gProtect.m_MainInfo.DynamicWingEffectInfo);

	gCustomItemStack.Load(gProtect.m_MainInfo.ItemStackInfo);

	gCustomBow.Load(gProtect.m_MainInfo.CustomBowInfo);
	ItemTRSData.Load(gProtect.m_MainInfo.CustomPosition);

	gCustomMonster.Load(gProtect.m_MainInfo.CustomMonsters);
	gCustomMonster.LoadBossClass(gProtect.m_MainInfo.CustomBossClass);
	gNPCName.Load(gProtect.m_MainInfo.CustomNPCName);
	gCustomMonsterGlow.LoadGlow(gProtect.m_MainInfo.m_CustomMonsterGlow);
	gCustomMonsterGlow.LoadBrightness(gProtect.m_MainInfo.m_CustomMonsterbrightness);
	gCustomRingPen.Load(gProtect.m_MainInfo.CustomRingPenInfo);
	gCustomMap.OpenScritp(gProtect.m_MainInfo.m_MapInfo);
	gCustomPet2.Load(gProtect.m_MainInfo.CustomPetInfo);
	gCustomCEffectPet.Load(gProtect.m_MainInfo.m_PetCEffectBMD);
	gCustomCEffectPet.LoadGlow(gProtect.m_MainInfo.RenderMeshPet);
	gggJCEffectMonster.Load(gProtect.m_MainInfo.m_CustomMonsterEffect);

	gIconBuff.LoadEng(gProtect.m_TextInfo.m_TooltipTRSDataEng);
	gIconBuff.LoadVTM(gProtect.m_TextInfo.m_TooltipTRSDataVTM);

	GInfo.LoadExpansion(gProtect.m_TextInfo.m_ToolTipExpansion[0],0);
	GInfo.LoadExpansion(gProtect.m_TextInfo.m_ToolTipExpansion[1],1);
	GInfo.LoadExpansion(gProtect.m_TextInfo.m_ToolTipExpansion[2],2);
	GInfo.LoadColors(gProtect.m_TextInfo.m_ToolTipColors);
	GInfo.LoadBorders(gProtect.m_TextInfo.m_ToolTipBorders);

	gSauEventTime.ReloadEncoded();
	gCustomBuyVip.Load(gProtect.m_MainInfo.CustomBuyVipInfo);
}

bool MainLoad::Load()
{
	CreateThread(0, 0, (LPTHREAD_START_ROUTINE)StartAddress, 0, 0, 0);

	//if (gProtect.ReadDllFile("SystemFPS.dll") == 0)
	//{
	//	MessageBoxA(0, "Failed to load FPS ! www.VuongTieuYen.com", "DLL Error", MB_OK | MB_ICONERROR);
	//	ExitProcess(0);
	//	return 0;
	//}

	if (gProtect.ReadMainFile(".\\Data\\Custom\\Data\\NCE.bin") == 0)
	{
		MessageBox(0, "No se pudo leer Data\\Custom\\Data\\NCE.bin", "NCEmulator", MB_OK | MB_ICONERROR);
		ExitProcess(0);
		return 0;
	}
	if (gProtect.ReadTextFile(".\\Data\\Custom\\Data\\NCEText.bin") == 0)
	{
		MessageBox(0, "No se pudo leer Data\\Custom\\Data\\NCEText.bin", "NCEmulator", MB_OK | MB_ICONERROR);
		ExitProcess(0);
		return 0;
	}
	gProtect.LoadEncDec();

	ApplyEncodedData(true);

	gLuaClient.Load();

	return 1;
}

bool MainLoad::ReloadEncodedData(int type)
{
	if(type != 0)
	{
		return false;
	}

	if(gProtect.ReadMainFile(".\\Data\\Custom\\Data\\NCE.bin") == 0)
	{
		return false;
	}

	if(gProtect.ReadTextFile(".\\Data\\Custom\\Data\\NCEText.bin") == 0)
	{
		return false;
	}

	ApplyEncodedData(false);

	gLuaClient.Reload();

	return true;
}
