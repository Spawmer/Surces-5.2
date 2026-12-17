#include "stdafx.h"
#include "CCRC32.H"
#include "CustomItem.h"
#include "CustomWing.h"
#include "CustomWIngEffect.h"
#include "DynamicEffect.h"
#include "ThemidaSDK.h"
#include "CustomMessage.h"
#include "CustomJewel.h"
#include "CustomCloak.h"
#include "CustomGloves.h"
#include "CustomCrossBow.h"
#include "CustomItemPosition.h"
#include "CustomMonster.h"
#include "CustomPet.h"
#include "UIMapName.h"
#include "TooltipBuff.h"
#include "CustomNpcName.h"
#include "ItemToolTip.h"
#include "CustomBuyVip.h"
#include "CustomPetEffect.h"
#include "CustomMonsterGlow.h"
#include "MonsterEffect.h"
#include "ItemStack.h"
#include "CustomRingPen.h"
#include "CustomLucChien.h"
#include "EventTimeInfo.h"
#include <fstream>
#include <string>
#include <sstream>
#include <vector>

#define MAX_CLIENT_PLUGIN 5

struct MAIN_FILE_INFO
{
	BYTE LauncherType;
	char CustomerName[32];
	char IpAddress[32];
	WORD IpAddressPort;
	char ClientVersion[8];
	char ClientSerial[17];
	char WindowName[32];
	char ScreenShotPath[50];
	char ClientName[32];
	DWORD TIME_GMT;
	char PluginName[MAX_CLIENT_PLUGIN][32];
	char CameraName[32];
	char PathItem[32];
	char PathSet[32];
	char PathWing[32];
	char PathPet[32];
	char PathGloves[32];
	char PathBow[32];
	DWORD ClientCRC32;
	DWORD PluginCRC32[MAX_CLIENT_PLUGIN];
	DWORD CameraCRC32;
	DWORD HelperActiveAlert;
	DWORD HelperActiveLevel;
	DWORD DWMaxAttackSpeed;
	DWORD DKMaxAttackSpeed;
	DWORD FEMaxAttackSpeed;
	DWORD MGMaxAttackSpeed;
	DWORD DLMaxAttackSpeed;
	DWORD SUMaxAttackSpeed;
	DWORD RFMaxAttackSpeed;
	DWORD ReconnectTime;
	DWORD ReconnectTimeCount;
	DWORD ReconnectTimeList[10];

	DWORD EnableCsSkillsAllMaps;
	DWORD PlayerShowName;
	DWORD PlayerShowGuildLogo;


	DWORD Menu[15];

	//===Nap Bank
	DWORD EnableNapBankButton;
	char Bank_NameBank[126];
	char Bank_STK[126];
	char Bank_ChuTK[126];
	char Bank_ChiNhanh[126];
	//===
	BOOL EnableButtonFB;
	char LinkFacbook[128];
	int ViTriFB[2];
	BOOL EnableButtonZL;
	char LinkZalo[128];
	int ViTriZL[2];
	BOOL EnableButtonRS;
	int ViTriRS[2];
	BOOL NewText;
	int EnableXShop;
	int EnableSkillTree;
	int HienPetTrongThanh;
	int ChoPetChayTrongThanh;
	BOOL EnableButtonPK;
	int ViTriPK[2];
	DWORD EnableAddStatsPanel;
	DWORD MenuRangoPersonaje_F1;
	DWORD MenuComprarVipTrain_F2;
	DWORD MenuRanking_F3;
	DWORD MenuCambioClase_F4;
	
	
	CUSTOM_MESSAGE_INFO EngCustomMessageInfo[MAX_CUSTOM_MESSAGE];
	CUSTOM_MESSAGE_INFO VtmCustomMessageInfo[MAX_CUSTOM_MESSAGE];
	CUSTOM_JEWEL_INFO CustomJewelInfo[MAX_CUSTOM_JEWEL];

	CUSTOM_WING_INFO CustomWingInfo[MAX_CUSTOM_WING];
	CUSTOMCLOAK_DATA m_CustomCloak[MAX_CUSTOMCLOAK];
	CEFFECT_DATA m_CustomCEffect[MAX_CUSTOMCEFFECT];
	CUSTOM_ITEM_INFO CustomItemInfo[MAX_CUSTOM_ITEM];
	CUSTOM_WING_EFFECT_INFO CustomWingEffectInfo[MAX_CUSTOM_WING_EFFECT];
	DYNAMIC_WING_EFFECT_INFO DynamicWingEffectInfo[MAX_DYNAMIC_WING_EFFECT];
	CUSTOM_BOW_INFO CustomBowInfo[MAX_CUSTOM_BOW];
	CUSTOM_RF_GLOVES CustomGloves[MAX_CUSTOM_GLOVES];
	CUSTOM_POSITION_INFO CustomPosition[MAX_POSITION_ITEM];
	DWORD IsVersion;
	BOOL  ShowInfoItemDrop;

	CUSTOMMONSTER_DATA CustomMonsters[MAX_CUSTOMMONSTER];
	BOSSCLASS_DATA	   CustomBossClass[MAX_BOSSCLASS]; //Boss Class
	NPCNAME_DATA CustomNPCName[MAX_CUSTOM_NPCNAME];

	CUSTOM_PET_INFO CustomPetInfo[MAX_PET_ITEM];
	PET_EFFECT_CUSTOM m_PetCEffectBMD[MAX_CUSTOPETEFFECT];
	RENDER_MESH RenderMeshPet[MAX_RENDER_MESH];

	PathMap m_MapInfo[MAX_MAP];

	CUSTOM_BUYVIP_INFO CustomBuyVipInfo[MAX_CUSTOM_BUYVIP];
	CUSTOM_MONSTERGLOW_INFO m_CustomMonsterGlow[MAX_CUSTOM_MONSTERGLOW];
	CUSTOM_GLOW_INFO m_CustomMonsterbrightness[MAX_CUSTOM_MONSTERGLOW];
	xMonsterEffect m_CustomMonsterEffect[MAX_EFFECT_MONSTER];
	ITEM_STACK_INFO ItemStackInfo[MAX_ITEM_STACK_INFO];
	CUSTOM_RING_INFO CustomRingPenInfo[MAX_CUSTOM_RP];
	ITEMDATA_LUCCHIEN m_LucChienDataItem[MAX_CUSTOM_LUCCHIEN];
};
struct TEXT_FILE_INFO
{
	RenderTooltipBuff m_TooltipTRSDataEng[256];
	RenderTooltipBuff m_TooltipTRSDataVTM[256];
	TOOLTIP_EXPANSION_INFO m_ToolTipExpansion[MAX_TOOLTIP_LANGUAGES][MAX_TOOLTIP_EXPANSION];
	TOOLTIP_COLOR_INFO m_ToolTipColors[MAX_TOOLTIP_COLORS];
	TOOLTIP_BORDER_INFO m_ToolTipBorders[MAX_TOOLTIP_BORDERS];
	int EventTimeNameCount;
	int EventTimePageCount;
	int EventTimeTooltipLinkCount;
	int EventTimeTooltipTextCount;
	EVENT_TIME_NAME_INFO EventTimeNameInfo[MAX_EVENT_TIME_NAME_INFO];
	EVENT_TIME_PAGE_INFO EventTimePageInfo[MAX_EVENT_TIME_PAGE_INFO];
	EVENT_TIME_TOOLTIP_LINK_INFO EventTimeTooltipLinkInfo[MAX_EVENT_TIME_TOOLTIP_LINK_INFO];
	EVENT_TIME_TOOLTIP_TEXT_INFO EventTimeTooltipTextInfo[MAX_EVENT_TIME_TOOLTIP_TEXT_INFO];
};

static const char* NCE_CONFIG_FILE = ".\\NCE.ini";
static const char* NCE_CLIENT_DIRECTORY = "..\\Cliente";

bool FileExists(const char* path)
{
	DWORD attributes = GetFileAttributesA(path);
	return (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0);
}

bool EnsureDirectory(const char* path)
{
	char fullPath[MAX_PATH] = { 0 };

	if(GetFullPathNameA(path,MAX_PATH,fullPath,0) == 0)
	{
		return false;
	}

	for(char* cursor=fullPath+3;*cursor != 0;cursor++)
	{
		if(*cursor == '\\' || *cursor == '/')
		{
			char separator = *cursor;
			*cursor = 0;

			if(CreateDirectoryA(fullPath,0) == 0 && GetLastError() != ERROR_ALREADY_EXISTS)
			{
				*cursor = separator;
				return false;
			}

			*cursor = separator;
		}
	}

	return (CreateDirectoryA(fullPath,0) != 0 || GetLastError() == ERROR_ALREADY_EXISTS);
}

void GetConfiguredPath(const char* key,const char* defaultValue,char* output,DWORD size)
{
	GetPrivateProfileStringA("NCEmulator",key,defaultValue,output,size,NCE_CONFIG_FILE);
}

bool BuildOutputFilePath(const char* fileName,char* output,DWORD size)
{
	char clientDirectory[MAX_PATH] = { 0 };
	char outputDirectory[MAX_PATH] = { 0 };

	GetConfiguredPath("ClientPath",NCE_CLIENT_DIRECTORY,clientDirectory,sizeof(clientDirectory));

	if(clientDirectory[0] == 0)
	{
		printf("[ERROR] ClientPath no esta configurado en NCE.ini\n");
		return false;
	}

	size_t clientLength = strlen(clientDirectory);

	while(clientLength > 0 && (clientDirectory[clientLength-1] == '\\' || clientDirectory[clientLength-1] == '/'))
	{
		clientDirectory[--clientLength] = 0;
	}

	sprintf_s(outputDirectory,"%s\\Data\\Custom\\Data",clientDirectory);

	if(EnsureDirectory(outputDirectory) == false)
	{
		printf("[ERROR] No se pudo crear la carpeta de salida: %s\n",outputDirectory);
		return false;
	}

	if(GetFullPathNameA(outputDirectory,MAX_PATH,output,0) == 0)
	{
		printf("[ERROR] Ruta de salida invalida: %s\n",outputDirectory);
		return false;
	}

	size_t length = strlen(output);

	if(length > 0 && output[length-1] != '\\')
	{
		strcat_s(output,size,"\\");
	}

	strcat_s(output,size,fileName);
	return true;
}

bool WriteOutputFile(const char* fileName,const void* data,DWORD size)
{
	char filePath[MAX_PATH] = { 0 };

	if(BuildOutputFilePath(fileName,filePath,sizeof(filePath)) == false)
	{
		return false;
	}

	HANDLE file = CreateFileA(filePath,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_ARCHIVE,0);

	if(file == INVALID_HANDLE_VALUE)
	{
		printf("[ERROR] No se pudo crear: %s\n",filePath);
		return false;
	}

	DWORD written = 0;
	bool result = (WriteFile(file,data,size,&written,0) != 0 && written == size);
	CloseHandle(file);

	printf(result ? "[OK] Generado: %s (%lu bytes)\n" : "[ERROR] Escritura incompleta: %s\n",filePath,(unsigned long)written);
	return result;
}

void PrintInputStatus(const char* path)
{
	printf(FileExists(path) ? "[APLICAR] %s\n" : "[OMITIDO] %s (no existe)\n",path);
}

bool BuildClientOutputPath(const char* relativePath,char* output,DWORD size)
{
	char clientDirectory[MAX_PATH] = { 0 };

	GetConfiguredPath("ClientPath",NCE_CLIENT_DIRECTORY,clientDirectory,sizeof(clientDirectory));

	if(clientDirectory[0] == 0)
	{
		printf("[ERROR] ClientPath no esta configurado en NCE.ini\n");
		return false;
	}

	size_t clientLength = strlen(clientDirectory);

	while(clientLength > 0 && (clientDirectory[clientLength-1] == '\\' || clientDirectory[clientLength-1] == '/'))
	{
		clientDirectory[--clientLength] = 0;
	}

	sprintf_s(output,size,"%s\\%s",clientDirectory,relativePath);

	char directory[MAX_PATH] = { 0 };
	strcpy_s(directory,output);

	for(int n=(int)strlen(directory)-1;n >= 0;n--)
	{
		if(directory[n] == '\\' || directory[n] == '/')
		{
			directory[n] = 0;
			break;
		}
	}

	if(directory[0] == 0 || EnsureDirectory(directory) == false)
	{
		printf("[ERROR] No se pudo crear la carpeta de salida: %s\n",directory);
		return false;
	}

	return true;
}

std::string StripLineComment(const std::string& line)
{
	bool quoted = false;

	for(size_t n=0;n < line.length();n++)
	{
		if(line[n] == '"')
		{
			quoted = !quoted;
		}

		if(quoted == false && line[n] == '/' && (n+1) < line.length() && line[n+1] == '/')
		{
			return line.substr(0,n);
		}
	}

	return line;
}

std::string TrimEventTimeText(const std::string& text)
{
	size_t first = text.find_first_not_of(" \t\r\n");

	if(first == std::string::npos)
	{
		return "";
	}

	size_t last = text.find_last_not_of(" \t\r\n");
	return text.substr(first,(last-first)+1);
}

bool ExtractQuotedText(const std::string& line,std::string& before,std::string& text,std::string& after)
{
	size_t begin = line.find('"');

	if(begin == std::string::npos)
	{
		return false;
	}

	size_t end = line.find('"',begin+1);

	if(end == std::string::npos)
	{
		return false;
	}

	before = TrimEventTimeText(line.substr(0,begin));
	text = line.substr(begin+1,end-begin-1);
	after = TrimEventTimeText(line.substr(end+1));
	return true;
}

void InitEventTimeInfo(TEXT_FILE_INFO* info)
{
	info->EventTimeNameCount = 0;
	info->EventTimePageCount = 0;
	info->EventTimeTooltipLinkCount = 0;
	info->EventTimeTooltipTextCount = 0;

	for(int n=0;n < MAX_EVENT_TIME_NAME_INFO;n++)
	{
		info->EventTimeNameInfo[n].Type = -1;
		info->EventTimeNameInfo[n].Index = -1;
	}

	for(int n=0;n < MAX_EVENT_TIME_PAGE_INFO;n++)
	{
		info->EventTimePageInfo[n].Page = -1;
	}

	for(int n=0;n < MAX_EVENT_TIME_TOOLTIP_LINK_INFO;n++)
	{
		info->EventTimeTooltipLinkInfo[n].Type = -1;
		info->EventTimeTooltipLinkInfo[n].Index = -1;
		info->EventTimeTooltipLinkInfo[n].TooltipIndex = -1;
	}

	for(int n=0;n < MAX_EVENT_TIME_TOOLTIP_TEXT_INFO;n++)
	{
		info->EventTimeTooltipTextInfo[n].TooltipIndex = -1;
	}
}

void LoadEventTimeName(TEXT_FILE_INFO* info,const char* path)
{
	InitEventTimeInfo(info);

	std::ifstream file(path);

	if(file.is_open() == false)
	{
		printf("[OMITIDO] Events\\EventTimeName.txt no existe\n");
		return;
	}

	int section = -1;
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
			section = -1;
			continue;
		}

		if(section == -1)
		{
			int value = -1;

			if(sscanf_s(line.c_str(),"%d",&value) == 1 && value >= 0 && value <= 3)
			{
				section = value;
			}

			continue;
		}

		if(section == 0)
		{
			if(info->EventTimeNameCount >= MAX_EVENT_TIME_NAME_INFO)
			{
				continue;
			}

			std::string before;
			std::string text;
			std::string after;

			if(ExtractQuotedText(line,before,text,after) == false)
			{
				continue;
			}

			EVENT_TIME_NAME_INFO item = { 0 };

			if(sscanf_s(before.c_str(),"%d %d",&item.Type,&item.Index) != 2)
			{
				continue;
			}

			strncpy_s(item.Name,text.c_str(),sizeof(item.Name)-1);
			info->EventTimeNameInfo[info->EventTimeNameCount++] = item;
		}
		else if(section == 1)
		{
			if(info->EventTimePageCount >= MAX_EVENT_TIME_PAGE_INFO)
			{
				continue;
			}

			std::string before;
			std::string text;
			std::string after;

			if(ExtractQuotedText(line,before,text,after) == false)
			{
				continue;
			}

			EVENT_TIME_PAGE_INFO item = { 0 };

			if(sscanf_s(before.c_str(),"%d",&item.Page) != 1)
			{
				continue;
			}

			sscanf_s(after.c_str(),"%f %f %f",&item.ColorR,&item.ColorG,&item.ColorB);
			strncpy_s(item.Title,text.c_str(),sizeof(item.Title)-1);
			info->EventTimePageInfo[info->EventTimePageCount++] = item;
		}
		else if(section == 2)
		{
			if(info->EventTimeTooltipLinkCount >= MAX_EVENT_TIME_TOOLTIP_LINK_INFO)
			{
				continue;
			}

			EVENT_TIME_TOOLTIP_LINK_INFO item = { 0 };

			if(sscanf_s(line.c_str(),"%d %d %d",&item.Type,&item.Index,&item.TooltipIndex) != 3)
			{
				continue;
			}

			info->EventTimeTooltipLinkInfo[info->EventTimeTooltipLinkCount++] = item;
		}
		else if(section == 3)
		{
			if(info->EventTimeTooltipTextCount >= MAX_EVENT_TIME_TOOLTIP_TEXT_INFO)
			{
				continue;
			}

			std::string before;
			std::string text;
			std::string after;

			if(ExtractQuotedText(line,before,text,after) == false)
			{
				continue;
			}

			EVENT_TIME_TOOLTIP_TEXT_INFO item = { 0 };

			if(sscanf_s(before.c_str(),"%d %d %d",&item.TooltipIndex,&item.Color,&item.Bold) != 3)
			{
				continue;
			}

			strncpy_s(item.Text,text.c_str(),sizeof(item.Text)-1);
			info->EventTimeTooltipTextInfo[info->EventTimeTooltipTextCount++] = item;
		}
	}

	printf("[OK] Events\\EventTimeName.txt aplicado: Names=%d Pages=%d Links=%d Texts=%d\n",
		info->EventTimeNameCount,
		info->EventTimePageCount,
		info->EventTimeTooltipLinkCount,
		info->EventTimeTooltipTextCount);
}

#pragma pack(push, 1)
struct MOVE_REQ_BMD_INFO
{
	int index;
	char szMainMapName[32];
	char szSubMapName[32];
	int iReqLevel;
	int m_iReqMaxLevel;
	int iReqZen;
	int iGateNum;
};
#pragma pack(pop)

struct MOVE_REQ_TEXT_INFO
{
	int Index;
	std::string ViewName;
	std::string TeleportName;
	int MinLevel;
	int MaxLevel;
	int MinReset;
	int MaxReset;
	int MinMasterReset;
	int MaxMasterReset;
	int MinAccountLevel;
	int Zen;
	int Gate;
};

int ReadMoveNumberToken(const std::string& token,int defaultValue)
{
	if(token.empty() != 0 || token == "*")
	{
		return defaultValue;
	}

	char* end = 0;
	long value = strtol(token.c_str(),&end,10);

	if(end == token.c_str())
	{
		return defaultValue;
	}

	return (int)value;
}

bool ExtractQuotedPair(const std::string& line,size_t start,std::string* text,size_t* next)
{
	size_t begin = line.find('"',start);

	if(begin == std::string::npos)
	{
		return false;
	}

	size_t end = line.find('"',begin+1);

	if(end == std::string::npos)
	{
		return false;
	}

	(*text) = line.substr(begin+1,end-begin-1);
	(*next) = end+1;
	return true;
}

bool ParseMoveReqLine(const std::string& sourceLine,MOVE_REQ_TEXT_INFO* info)
{
	std::string line = TrimEventTimeText(StripLineComment(sourceLine));

	if(line.empty() != 0)
	{
		return false;
	}

	char* end = 0;
	long index = strtol(line.c_str(),&end,10);

	if(end == line.c_str())
	{
		return false;
	}

	size_t next = (size_t)(end-line.c_str());
	std::string viewName;
	std::string teleportName;

	if(ExtractQuotedPair(line,next,&viewName,&next) == false)
	{
		return false;
	}

	if(ExtractQuotedPair(line,next,&teleportName,&next) == false)
	{
		return false;
	}

	std::stringstream stream(line.substr(next));

	info->Index = (int)index;
	info->ViewName = viewName;
	info->TeleportName = teleportName;

	if((stream >> info->MinLevel >> info->MaxLevel >> info->MinReset >> info->MaxReset >> info->MinMasterReset >> info->MaxMasterReset >> info->MinAccountLevel >> info->Zen).fail() != false)
	{
		return false;
	}

	if((stream >> info->Gate).fail() != false)
	{
		info->Gate = info->Index;
		printf("[WARN] MoveReq Index=%d no tiene Gate; se usara Index como fallback. Agregue la columna Gate al txt.\n",info->Index);
	}

	return true;
}

bool LoadMoveReqText(const char* path,std::vector<MOVE_REQ_TEXT_INFO>* moveReqList)
{
	std::ifstream file(path);

	if(file.is_open() == false)
	{
		printf("[ERROR] No se pudo abrir MoveReq: %s\n",path);
		return false;
	}

	moveReqList->clear();

	bool inMoveSection = false;
	std::string line;

	while(std::getline(file,line))
	{
		std::string text = TrimEventTimeText(StripLineComment(line));

		if(text.empty() != 0)
		{
			continue;
		}

		if(inMoveSection == false)
		{
			if(text == "0")
			{
				inMoveSection = true;
			}

			continue;
		}

		if(text == "end")
		{
			break;
		}

		MOVE_REQ_TEXT_INFO info;

		if(ParseMoveReqLine(line,&info) != false)
		{
			moveReqList->push_back(info);
		}
	}

	return true;
}

void BuxMoveReqBuffer(BYTE* buffer,int size)
{
	BYTE code[3] = {0xFC,0xCF,0xAB};

	for(int n=0;n < size;n++)
	{
		buffer[n] ^= code[n%3];
	}
}

bool WriteMoveReqBmd(const char* inputPath,const char* outputRelativePath)
{
	std::vector<MOVE_REQ_TEXT_INFO> moveReqList;

	if(LoadMoveReqText(inputPath,&moveReqList) == false)
	{
		return false;
	}

	std::vector<MOVE_REQ_BMD_INFO> outputList;

	for(size_t n=0;n < moveReqList.size();n++)
	{
		MOVE_REQ_BMD_INFO item;
		memset(&item,0,sizeof(item));

		item.index = moveReqList[n].Index;
		strncpy_s(item.szMainMapName,moveReqList[n].ViewName.c_str(),_TRUNCATE);
		strncpy_s(item.szSubMapName,moveReqList[n].TeleportName.c_str(),_TRUNCATE);
		item.iReqLevel = moveReqList[n].MinLevel;
		item.m_iReqMaxLevel = moveReqList[n].MaxLevel;
		item.iReqZen = moveReqList[n].Zen;
		item.iGateNum = moveReqList[n].Gate;

		outputList.push_back(item);
	}

	char outputPath[MAX_PATH] = { 0 };

	if(BuildClientOutputPath(outputRelativePath,outputPath,sizeof(outputPath)) == false)
	{
		return false;
	}

	std::ofstream file(outputPath,std::ios::binary | std::ios::trunc);

	if(file.is_open() == false)
	{
		printf("[ERROR] No se pudo crear MoveReq BMD: %s\n",outputPath);
		return false;
	}

	int count = (int)outputList.size();
	file.write((char*)&count,sizeof(count));

	for(size_t n=0;n < outputList.size();n++)
	{
		MOVE_REQ_BMD_INFO item = outputList[n];
		BuxMoveReqBuffer((BYTE*)&item,sizeof(item));
		file.write((char*)&item,sizeof(item));
	}

	file.close();

	printf("[OK] Generado MoveReq: %s (%d moves, %u bytes)\n",outputPath,count,(unsigned int)(sizeof(count)+(sizeof(MOVE_REQ_BMD_INFO)*outputList.size())));
	return true;
}

void BuildMoveReqFiles()
{
	struct MOVE_REQ_LANG
	{
		const char* Input;
		const char* Output;
	};

	MOVE_REQ_LANG languages[] =
	{
		{"UI\\MoveReq\\MoveReq_Eng.txt","Data\\Local\\Eng\\movereq_eng.bmd"},
		{"UI\\MoveReq\\MoveReq_Por.txt","Data\\Local\\Por\\movereq_por.bmd"},
		{"UI\\MoveReq\\MoveReq_Spn.txt","Data\\Local\\Spn\\movereq_spn.bmd"}
	};

	for(int n=0;n < (int)(sizeof(languages)/sizeof(languages[0]));n++)
	{
		PrintInputStatus(languages[n].Input);

		if(FileExists(languages[n].Input) != false)
		{
			WriteMoveReqBmd(languages[n].Input,languages[n].Output);
		}
	}
}

void BuildNCEData()
{
	MAIN_FILE_INFO info;

	memset(&info, 0, sizeof(info));

	info.LauncherType = GetPrivateProfileInt("NCEmulator", "LauncherType", 0, NCE_CONFIG_FILE);

	info.IpAddressPort = GetPrivateProfileInt("NCEmulator", "IpAddressPort", 44405, NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "CustomerName", "", info.CustomerName, sizeof(info.CustomerName), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "IpAddress", "", info.IpAddress, sizeof(info.IpAddress), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "ClientVersion", "", info.ClientVersion, sizeof(info.ClientVersion), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "ClientSerial", "", info.ClientSerial, sizeof(info.ClientSerial), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "WindowName", "", info.WindowName, sizeof(info.WindowName), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "ScreenShotPath", "", info.ScreenShotPath, sizeof(info.ScreenShotPath), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "ClientName", "", info.ClientName, sizeof(info.ClientName), NCE_CONFIG_FILE);

	for(int n=0;n < MAX_CLIENT_PLUGIN;n++)
	{
		char key[32] = { 0 };
		sprintf_s(key,"PluginName%d",n+1);
		GetPrivateProfileString("NCEmulator", key, "", info.PluginName[n], sizeof(info.PluginName[n]), NCE_CONFIG_FILE);
	}

	if(info.PluginName[0][0] == 0)
	{
		GetPrivateProfileString("NCEmulator", "PluginName", "", info.PluginName[0], sizeof(info.PluginName[0]), NCE_CONFIG_FILE);
	}

	GetPrivateProfileString("NCEmulator", "CameraName", "", info.CameraName, sizeof(info.CameraName), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "PathItem", "", info.PathItem, sizeof(info.PathItem), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "PathSet", "", info.PathSet, sizeof(info.PathSet), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "PathWing", "", info.PathWing, sizeof(info.PathWing), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "PathPet", "", info.PathPet, sizeof(info.PathPet), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "PathGloves", "", info.PathGloves, sizeof(info.PathGloves), NCE_CONFIG_FILE);

	GetPrivateProfileString("NCEmulator", "PathBow", "", info.PathBow, sizeof(info.PathBow), NCE_CONFIG_FILE);

	info.TIME_GMT = GetPrivateProfileInt("NCEmulator", "GTM", 0, NCE_CONFIG_FILE);

	info.HelperActiveAlert = GetPrivateProfileInt("HelperInfo", "HelperActiveAlert", 0, NCE_CONFIG_FILE);

	info.HelperActiveLevel = GetPrivateProfileInt("HelperInfo", "HelperActiveLevel", 80, NCE_CONFIG_FILE);

	info.DWMaxAttackSpeed = GetPrivateProfileInt("CharacterInfo", "DWMaxAttackSpeed", 65535, NCE_CONFIG_FILE);

	info.DKMaxAttackSpeed = GetPrivateProfileInt("CharacterInfo", "DKMaxAttackSpeed", 65535, NCE_CONFIG_FILE);

	info.FEMaxAttackSpeed = GetPrivateProfileInt("CharacterInfo", "FEMaxAttackSpeed", 65535, NCE_CONFIG_FILE);

	info.MGMaxAttackSpeed = GetPrivateProfileInt("CharacterInfo", "MGMaxAttackSpeed", 65535, NCE_CONFIG_FILE);

	info.DLMaxAttackSpeed = GetPrivateProfileInt("CharacterInfo", "DLMaxAttackSpeed", 65535, NCE_CONFIG_FILE);

	info.SUMaxAttackSpeed = GetPrivateProfileInt("CharacterInfo", "SUMaxAttackSpeed", 65535, NCE_CONFIG_FILE);

	info.RFMaxAttackSpeed = GetPrivateProfileInt("CharacterInfo", "RFMaxAttackSpeed", 65535, NCE_CONFIG_FILE);

	DWORD reconnectLegacyTime = GetPrivateProfileInt("ReconnectInfo", "ReconnectTime", 300000, NCE_CONFIG_FILE);
	DWORD reconnectMaxTimeSeconds = GetPrivateProfileInt("ReconnectInfo", "ReconnectMaxTime", 0, NCE_CONFIG_FILE);
	info.ReconnectTime = ((reconnectMaxTimeSeconds > 0) ? (reconnectMaxTimeSeconds * 1000) : reconnectLegacyTime);

	for (int n = 0; n < 10; n++)
	{
		char reconnectKey[32] = { 0 };
		wsprintf(reconnectKey, "ReconnectTime%d", n + 1);

		DWORD reconnectTimeSeconds = GetPrivateProfileInt("ReconnectInfo", reconnectKey, 0, NCE_CONFIG_FILE);

		if (reconnectTimeSeconds == 0)
		{
			continue;
		}

		info.ReconnectTimeList[info.ReconnectTimeCount++] = reconnectTimeSeconds * 1000;
	}

	if (info.ReconnectTimeCount == 0)
	{
		static const DWORD DefaultReconnectTimes[] = { 5, 10, 15, 30, 60 };

		for (int n = 0; n < (int)(sizeof(DefaultReconnectTimes) / sizeof(DefaultReconnectTimes[0])); n++)
		{
			info.ReconnectTimeList[info.ReconnectTimeCount++] = DefaultReconnectTimes[n] * 1000;
		}
	}

	info.IsVersion = GetPrivateProfileInt("NCEmulator", "IsSeason", 0, NCE_CONFIG_FILE);

	info.ShowInfoItemDrop = GetPrivateProfileInt("NCEmulator", "ShowInfoItemDrop", 0, NCE_CONFIG_FILE);

	info.EnableCsSkillsAllMaps = GetPrivateProfileInt("Custom", "EnableCsSkillsAllMaps", 0, NCE_CONFIG_FILE);
	info.PlayerShowGuildLogo = GetPrivateProfileInt("Custom", "PlayerShowGuildLogo", 0, NCE_CONFIG_FILE);


	//==Button Menu
	char GetFotText[55] = { 0 };
	for (int st = 0; st < 15; st++)
	{
		wsprintf(GetFotText, "Menu%d", st);
		info.Menu[st] = GetPrivateProfileInt("Custom", GetFotText, 0, NCE_CONFIG_FILE);
	}
	//===Nap Bank
	info.EnableNapBankButton = GetPrivateProfileInt("Custom", "EnableNapBankButton", 0, NCE_CONFIG_FILE);
	GetPrivateProfileString("Custom", "Bank_NameBank", "Bank_NameBank", info.Bank_NameBank, sizeof(info.Bank_NameBank), NCE_CONFIG_FILE);
	GetPrivateProfileString("Custom", "Bank_STK", "Bank_STK", info.Bank_STK, sizeof(info.Bank_STK), NCE_CONFIG_FILE);
	GetPrivateProfileString("Custom", "Bank_ChuTK", "Bank_ChuTK", info.Bank_ChuTK, sizeof(info.Bank_ChuTK), NCE_CONFIG_FILE);
	GetPrivateProfileString("Custom", "Bank_ChiNhanh", "Bank_ChiNhanh", info.Bank_ChiNhanh, sizeof(info.Bank_ChiNhanh), NCE_CONFIG_FILE);
	//=====
	info.EnableButtonFB = GetPrivateProfileInt("Custom", "EnableButtonFB", 0, NCE_CONFIG_FILE);
	GetPrivateProfileString("Custom", "LinkFacbook", "LinkFacbook", info.LinkFacbook, sizeof(info.LinkFacbook), NCE_CONFIG_FILE);
	info.ViTriFB[0] = GetPrivateProfileInt("Custom", "ViTriFB_X", 0, NCE_CONFIG_FILE);
	info.ViTriFB[1] = GetPrivateProfileInt("Custom", "ViTriFB_Y", 0, NCE_CONFIG_FILE);

	info.EnableButtonZL = GetPrivateProfileInt("Custom", "EnableButtonZL", 0, NCE_CONFIG_FILE);
	GetPrivateProfileString("Custom", "LinkZalo", "LinkZalo", info.LinkZalo, sizeof(info.LinkZalo), NCE_CONFIG_FILE);
	info.ViTriZL[0] = GetPrivateProfileInt("Custom", "ViTriZL_X", 0, NCE_CONFIG_FILE);
	info.ViTriZL[1] = GetPrivateProfileInt("Custom", "ViTriZL_Y", 0, NCE_CONFIG_FILE);

	info.EnableButtonRS = GetPrivateProfileInt("Custom", "EnableButtonRS", 0, NCE_CONFIG_FILE);
	info.ViTriRS[0] = GetPrivateProfileInt("Custom", "ViTriRS_X", 0, NCE_CONFIG_FILE);
	info.ViTriRS[1] = GetPrivateProfileInt("Custom", "ViTriRS_Y", 0, NCE_CONFIG_FILE);
	info.NewText = GetPrivateProfileInt("Custom", "RenderNewText", 0, NCE_CONFIG_FILE);
	info.EnableXShop = GetPrivateProfileInt("Custom", "EnableButtonXShop", 0, NCE_CONFIG_FILE);
	info.EnableSkillTree = GetPrivateProfileInt("Custom", "EnableSkillTree", 0, NCE_CONFIG_FILE);

	info.HienPetTrongThanh = GetPrivateProfileInt("Custom", "EnablePetInTower", 0, NCE_CONFIG_FILE);
	info.ChoPetChayTrongThanh = GetPrivateProfileInt("Custom", "EnablePetRunInTower", 0, NCE_CONFIG_FILE);

	info.EnableButtonPK = GetPrivateProfileInt("Custom", "EnableButtonPK", 0, NCE_CONFIG_FILE);
	info.ViTriPK[0] = GetPrivateProfileInt("Custom", "ViTriPK_X", 0, NCE_CONFIG_FILE);
	info.ViTriPK[1] = GetPrivateProfileInt("Custom", "ViTriPK_Y", 0, NCE_CONFIG_FILE);
	info.EnableAddStatsPanel = GetPrivateProfileInt("Custom", "EnableAddStatsPanel", 0, NCE_CONFIG_FILE);
	info.MenuRangoPersonaje_F1 = GetPrivateProfileInt("Custom", "MenuRangoPersonaje_F1", 1, NCE_CONFIG_FILE);
	info.MenuComprarVipTrain_F2 = GetPrivateProfileInt("Custom", "MenuComprarVipTrain_F2", 1, NCE_CONFIG_FILE);
	info.MenuRanking_F3 = GetPrivateProfileInt("Custom", "MenuRanking_F3", 1, NCE_CONFIG_FILE);
	info.MenuCambioClase_F4 = GetPrivateProfileInt("Custom", "MenuCambioClase_F4", 1, NCE_CONFIG_FILE);


	//===Effect
	gCustomWingEffect.Load("EffectManager\\CustomEffectStatic.txt");
	gDynamicWingEffect.Load("EffectManager\\CustomEffectDynamic.txt");
	gCloak.LoadCEffect("EffectManager\\CEffect.txt");
	gCustomMonsterGlow.Load("EffectManager\\CustomMonsterGlow.txt");
	memcpy(info.m_CustomMonsterGlow, gCustomMonsterGlow.m_CustomGlowInfo, sizeof(info.m_CustomMonsterGlow));
	memcpy(info.m_CustomMonsterbrightness, gCustomMonsterGlow.m_CustombrightnessInfo, sizeof(info.m_CustomMonsterbrightness));
	JCEffectMonster.Load("EffectManager\\CustomMonsterEffect.txt");
	memcpy(info.m_CustomMonsterEffect, JCEffectMonster.m_MonsterEffect, sizeof(info.m_CustomMonsterEffect));
	//===Item
	gCloak.Load("ItemManager\\CustomCape.txt");
	gCustomGloves.Load("ItemManager\\CustomClaws.txt");
	gCustomCrossBow.Load("ItemManager\\CustomCrossbow.txt");
	gCustomItem.Load("ItemManager\\Items.txt");
	gCustomPosition.Load("ItemManager\\CustomItemPosition.txt");
	gCustomJewel.Load("ItemManager\\CustomJewel.txt");
	gCustomWing.Load("ItemManager\\CustomWing.txt");

	gCustomLucChien.Load("ItemManager\\CustomLucChien.xml");

	gCustomMessage.Load("CommonManager\\CustomMessage.txt");

	if (gItemStack.Load("ItemManager\\ItemStack.txt") == 0) 
	{
		printf("[ERROR] No se pudo cargar ItemManager\\ItemStack.txt\n");
		return;
	}

	if (gCustomRingPen.Load("ItemManager\\CustomRingPen.txt") == 0)
	{
		printf("[ERROR] No se pudo cargar ItemManager\\CustomRingPen.txt\n");
		return;
	}
	memcpy(info.ItemStackInfo, gItemStack.m_ItemStackInfo, sizeof(info.ItemStackInfo));

	gMonsters.Load("CustomManager\\CustomMonster.txt");
	memcpy(info.CustomMonsters, gMonsters.m_Monsters, sizeof(info.CustomMonsters));
	memcpy(info.CustomBossClass, gMonsters.m_BossClass, sizeof(info.CustomBossClass)); //Custom Boss Class
	
	gNPCName.Load("CustomManager\\CustomNPCName.txt");
	memcpy(info.CustomNPCName, gNPCName.m_CustomNpcName, sizeof(info.CustomNPCName));

	//==Pet
	gCustomPet2.Load("CustomManager\\CustomPet.txt"); //CustomPets
	memcpy(info.CustomPetInfo, gCustomPet2.m_CustomPetInfo, sizeof(info.CustomPetInfo)); //Custom Pets
	gCustomCEffectPet.Load("EffectManager\\CustomPetEffect.txt");
	memcpy(info.m_PetCEffectBMD, gCustomCEffectPet.m_PetCEffect, sizeof(info.m_PetCEffectBMD));
	gCustomCEffectPet.LoadGlow("EffectManager\\CustomPetGlow.txt");
	memcpy(info.RenderMeshPet, gCustomCEffectPet.m_RenderMeshPet, sizeof(info.RenderMeshPet));



	g_pUIMapName.OpenScritp("CustomManager\\CustomMapList.txt");
	memcpy(info.m_MapInfo, g_pUIMapName.m_MapInfo, sizeof(info.m_MapInfo));

	gCustomBuyVip.Load("CommonManager\\CustomBuyVip.txt");
	memcpy(info.CustomBuyVipInfo, gCustomBuyVip.m_CustomBuyVipInfo, sizeof(info.CustomBuyVipInfo));

	memcpy(info.EngCustomMessageInfo, gCustomMessage.m_EngCustomMessageInfo, sizeof(info.EngCustomMessageInfo));

	memcpy(info.VtmCustomMessageInfo, gCustomMessage.m_VtmCustomMessageInfo, sizeof(info.VtmCustomMessageInfo));
	//
	memcpy(info.CustomJewelInfo, gCustomJewel.m_CustomJewelInfo, sizeof(info.CustomJewelInfo));
	//
	memcpy(info.m_LucChienDataItem, gCustomLucChien.mLucChienDataItem, sizeof(info.m_LucChienDataItem));
	//
	memcpy(info.CustomWingInfo, gCustomWing.m_CustomWingInfo, sizeof(info.CustomWingInfo));
	//
	memcpy(info.m_CustomCloak, gCloak.m_Cloak, sizeof(info.m_CustomCloak));

	//
	memcpy(info.CustomRingPenInfo, gCustomRingPen.m_CustomRingPenInfo, sizeof(info.CustomRingPenInfo));
	//
	memcpy(info.m_CustomCEffect, gCloak.m_CEffect, sizeof(info.m_CustomCEffect));
	//
	memcpy(info.CustomItemInfo, gCustomItem.m_CustomItemInfo, sizeof(info.CustomItemInfo));
	//
	memcpy(info.CustomWingEffectInfo, gCustomWingEffect.m_CustomWingEffectInfo, sizeof(info.CustomWingEffectInfo));
	//
	memcpy(info.DynamicWingEffectInfo, gDynamicWingEffect.m_DynamicWingEffectInfo, sizeof(info.DynamicWingEffectInfo));
	//
	memcpy(info.CustomGloves, gCustomGloves.m_CustomGlovesInfo, sizeof(info.CustomGloves));
	//
	memcpy(info.CustomBowInfo, gCustomCrossBow.m_CustomBowInfo, sizeof(info.CustomBowInfo));
	//
	memcpy(info.CustomPosition, gCustomPosition.m_CustomPositionInfo, sizeof(info.CustomPosition));

	CCRC32 CRC32;

	char clientDirectory[MAX_PATH] = { 0 };
	char clientPath[MAX_PATH] = { 0 };
	char cameraPath[MAX_PATH] = { 0 };

	GetConfiguredPath("ClientPath",NCE_CLIENT_DIRECTORY,clientDirectory,sizeof(clientDirectory));

	sprintf_s(clientPath,"%s\\%s",clientDirectory,info.ClientName);
	sprintf_s(cameraPath,"%s\\%s",clientDirectory,info.CameraName);

	if (CRC32.FileCRC(clientPath, &info.ClientCRC32, 1024) == 0)
	{
		info.ClientCRC32 = 0;
		printf("[OMITIDO] CRC del cliente: %s no existe todavia\n",clientPath);
	}
	else
	{
		printf("[OK] CRC del cliente aplicado: %s\n",clientPath);
	}

	for(int n=0;n < MAX_CLIENT_PLUGIN;n++)
	{
		char pluginPath[MAX_PATH] = { 0 };

		if(info.PluginName[n][0] == 0)
		{
			info.PluginCRC32[n] = 0;
			printf("[OMITIDO] Plugin %d sin nombre\n",n+1);
			continue;
		}

		sprintf_s(pluginPath,"%s\\%s",clientDirectory,info.PluginName[n]);

		if(CRC32.FileCRC(pluginPath,&info.PluginCRC32[n],1024) == 0)
		{
			info.PluginCRC32[n] = 0;
			printf("[OMITIDO] Plugin %d sin CRC: %s\n",n+1,info.PluginName[n]);
		}
		else
		{
			printf("[OK] CRC del plugin %d aplicado: %s\n",n+1,pluginPath);
		}
	}

	if (info.CameraName[0] == 0 || CRC32.FileCRC(cameraPath, &info.CameraCRC32, 1024) == 0)
	{
		info.CameraCRC32 = 0;
		printf("[OMITIDO] Camara externa sin CRC: %s\n",info.CameraName);
	}
	else
	{
		printf("[OK] CRC de camara aplicado: %s\n",cameraPath);
	}

	for (int n = 0; n <  sizeof(MAIN_FILE_INFO); n++)
	{
		((BYTE*)& info)[n] ^= (BYTE)(0xCA ^ LOBYTE(n));
		((BYTE*)& info)[n] += (BYTE)(0x95 ^ HIBYTE(n));
	}

	WriteOutputFile("NCE.bin",&info,sizeof(MAIN_FILE_INFO));
}

void GetTextInfo()
{
	//===Text Info
	TEXT_FILE_INFO info;
	memset(&info, 0, sizeof(info));
	gCBuffIcon.Load("CommonManager\\CustomBuffEffect_ENG.txt", 0);
	gCBuffIcon.Load("CommonManager\\CustomBuffEffect_VTM.txt", 1);
	memcpy(info.m_TooltipTRSDataEng, gCBuffIcon.m_TooltipENG, sizeof(info.m_TooltipTRSDataEng));
	memcpy(info.m_TooltipTRSDataVTM, gCBuffIcon.m_TooltipVTM, sizeof(info.m_TooltipTRSDataVTM));

	GInfo.Init();
	GInfo.LoadColors("ItemManager\\ToolTipExpansion_Colors.txt");
	GInfo.LoadBorders("ItemManager\\ToolTipExpansion_Borders.txt");
	GInfo.LoadExpansion("ItemManager\\ToolTipExpansion_ENG.txt",0);
	GInfo.LoadExpansion("ItemManager\\ToolTipExpansion_POR.txt",1);
	GInfo.LoadExpansion("ItemManager\\ToolTipExpansion_SPN.txt",2);

	memcpy(info.m_ToolTipExpansion,GInfo.m_ToolTipExpansion,sizeof(info.m_ToolTipExpansion));
	memcpy(info.m_ToolTipColors,GInfo.m_ToolTipColors,sizeof(info.m_ToolTipColors));
	memcpy(info.m_ToolTipBorders,GInfo.m_ToolTipBorders,sizeof(info.m_ToolTipBorders));

	LoadEventTimeName(&info,"Events\\EventTimeName.txt");

	for (int n = 0; n < sizeof(TEXT_FILE_INFO); n++)
	{
		((BYTE*)& info)[n] ^= (BYTE)(0xCA ^ LOBYTE(n));
		((BYTE*)& info)[n] += (BYTE)(0x95 ^ HIBYTE(n));
	}


	WriteOutputFile("NCEText.bin",&info,sizeof(TEXT_FILE_INFO));
}

int _tmain(int argc, _TCHAR* argv[]) // OK
{
	bool waitForKey = true;

	for(int n=1;n < argc;n++)
	{
		if(_stricmp(argv[n],"/nowait") == 0 || _stricmp(argv[n],"-nowait") == 0)
		{
			waitForKey = false;
		}
	}

	SetConsoleTitleA("NCEmulator - Generador NCE");

	printf("============================================================\n");
	printf("              NCEmulator - Generador NCE\n");
	printf("============================================================\n");
	printf("[CONFIG] %s\n\n",NCE_CONFIG_FILE);

	if(FileExists(NCE_CONFIG_FILE) == false)
	{
		printf("[ERROR] No se encontro NCE.ini en la carpeta del generador.\n");
		if(waitForKey != false)
		{
			printf("\nPresione cualquier tecla para cerrar...");
			_getch();
		}
		return 1;
	}

	char configuredClientPath[MAX_PATH] = { 0 };
	char configuredOutputPath[MAX_PATH] = { 0 };

	GetConfiguredPath("ClientPath",NCE_CLIENT_DIRECTORY,configuredClientPath,sizeof(configuredClientPath));

	size_t configuredClientLength = strlen(configuredClientPath);

	while(configuredClientLength > 0 && (configuredClientPath[configuredClientLength-1] == '\\' || configuredClientPath[configuredClientLength-1] == '/'))
	{
		configuredClientPath[--configuredClientLength] = 0;
	}

	sprintf_s(configuredOutputPath,"%s\\Data\\Custom\\Data",configuredClientPath);

	printf("[CLIENTE] %s\n",configuredClientPath);
	printf("[SALIDA AUTOMATICA] %s\n\n",configuredOutputPath);

	const char* inputFiles[] =
	{
		"EffectManager\\CustomEffectStatic.txt",
		"EffectManager\\CustomEffectDynamic.txt",
		"EffectManager\\CEffect.txt",
		"EffectManager\\CustomMonsterGlow.txt",
		"EffectManager\\CustomMonsterEffect.txt",
		"EffectManager\\CustomPetEffect.txt",
		"EffectManager\\CustomPetGlow.txt",
		"ItemManager\\CustomCape.txt",
		"ItemManager\\CustomClaws.txt",
		"ItemManager\\CustomCrossbow.txt",
		"ItemManager\\Items.txt",
		"ItemManager\\CustomItemPosition.txt",
		"ItemManager\\CustomJewel.txt",
		"ItemManager\\CustomWing.txt",
		"ItemManager\\CustomLucChien.xml",
		"ItemManager\\ItemStack.txt",
		"ItemManager\\CustomRingPen.txt",
		"ItemManager\\ToolTipExpansion_Borders.txt",
		"ItemManager\\ToolTipExpansion_Colors.txt",
		"ItemManager\\ToolTipExpansion_ENG.txt",
		"ItemManager\\ToolTipExpansion_POR.txt",
		"ItemManager\\ToolTipExpansion_SPN.txt",
		"CommonManager\\CustomMessage.txt",
		"CommonManager\\CustomBuyVip.txt",
		"CommonManager\\CustomBuffEffect_ENG.txt",
		"CommonManager\\CustomBuffEffect_VTM.txt",
		"CustomManager\\CustomMonster.txt",
		"CustomManager\\CustomNPCName.txt",
		"CustomManager\\CustomPet.txt",
		"CustomManager\\CustomMapList.txt",
		"Events\\EventTimeName.txt",
		"UI\\MoveReq\\MoveReq_Eng.txt",
		"UI\\MoveReq\\MoveReq_Por.txt",
		"UI\\MoveReq\\MoveReq_Spn.txt"
	};

	printf("Archivos que se intentaran aplicar:\n");

	for(int n=0;n < (sizeof(inputFiles)/sizeof(inputFiles[0]));n++)
	{
		PrintInputStatus(inputFiles[n]);
	}

	printf("\nGenerando configuracion cifrada del cliente...\n");

	CLEAR_START

	ENCODE_START
	
	BuildNCEData(); 
	GetTextInfo();
	BuildMoveReqFiles();

	ENCODE_END

	CLEAR_END
	
	printf("\n============================================================\n");
	printf("Proceso finalizado. Revise los estados [OK], [APLICAR],\n");
	printf("[OMITIDO] y [ERROR] mostrados arriba.\n");
	if(waitForKey != false)
	{
		printf("Presione cualquier tecla para cerrar...");
		_getch();
	}

	return 0;
}
