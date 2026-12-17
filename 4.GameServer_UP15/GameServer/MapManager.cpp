// MapManager.cpp: implementation of the CMapManager class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "MapManager.h"
#include "MemScript.h"
#include "ServerInfo.h"
#include "Util.h"
#include "CustomPKFree.h"
#include <fstream>
#include <string>

CMapManager gMapManager;

static std::string TrimMapManagerText(const std::string& text)
{
	size_t first = text.find_first_not_of(" \t\r\n");

	if(first == std::string::npos)
	{
		return "";
	}

	size_t last = text.find_last_not_of(" \t\r\n");
	return text.substr(first,(last-first)+1);
}

static std::string StripMapManagerComment(const std::string& line)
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

static std::string UnquoteMapManagerText(const std::string& text)
{
	std::string value = TrimMapManagerText(text);

	if(value.length() >= 2 && value[0] == '"' && value[value.length()-1] == '"')
	{
		return value.substr(1,value.length()-2);
	}

	return value;
}

static int ReadMapManagerNumber(const std::string& text,int defaultValue)
{
	std::string value = UnquoteMapManagerText(text);

	if(value.empty() != 0 || value == "*")
	{
		return defaultValue;
	}

	char* end = 0;
	long number = strtol(value.c_str(),&end,10);

	if(end == value.c_str())
	{
		return defaultValue;
	}

	return (int)number;
}

static bool ReadMapManagerSection(const std::string& line,int* index)
{
	std::string text = TrimMapManagerText(line);

	if(text.length() < 3 || text[0] != '[')
	{
		return false;
	}

	size_t close = text.find(']');

	if(close == std::string::npos)
	{
		return false;
	}

	(*index) = ReadMapManagerNumber(text.substr(1,close-1),-1);
	return ((*index) >= 0);
}

static void InitMapManagerInfo(MAP_MANAGER_INFO* info,int index)
{
	memset(info,0,sizeof(MAP_MANAGER_INFO));

	info->Index = index;
	info->NonPK = -1;
	info->PKItemDrop = 0;
	info->ViewRange = 15;
	info->DeathGate = -1;
	info->LoginGate = -1;
	info->ExperienceRate = 100;
	info->MasterExperienceRate = 100;
	info->ItemDropRate = 100;
	info->ExcItemDropRate = 1000;
	info->SetItemDropRate = 0;
	info->SocketItemDrop = 0;
	info->HelperEnable = 1;
	info->PartyEnable = 1;
	info->TradeEnable = 1;
	info->ResetEnable = 1;
	info->GensBattle = 0;
	info->CustomStore = 0;
	info->CustomAttack = 1;
	info->CustomPick = 1;
	info->ZenType = 0;
	info->ZenRate = 100;
	info->PartyControlEnable = 1;
	info->MoneyDropRate = 100;
	info->MoneyDropAmount = 100;
	info->DisableCustomAttack = 0;
	strcpy_s(info->Name,"NoName");
}

static void ApplyMapManagerKey(MAP_MANAGER_INFO* info,const std::string& key,const std::string& value)
{
	if(_stricmp(key.c_str(),"Name") == 0)
	{
		strncpy_s(info->Name,UnquoteMapManagerText(value).c_str(),_TRUNCATE);
	}
	else if(_stricmp(key.c_str(),"NonPK") == 0)
	{
		info->NonPK = ReadMapManagerNumber(value,-1);
	}
	else if(_stricmp(key.c_str(),"PKItemDrop") == 0)
	{
		info->PKItemDrop = ReadMapManagerNumber(value,0);
	}
	else if(_stricmp(key.c_str(),"ViewRange") == 0)
	{
		info->ViewRange = ReadMapManagerNumber(value,15);
	}
	else if(_stricmp(key.c_str(),"DeathGate") == 0)
	{
		info->DeathGate = ReadMapManagerNumber(value,-1);
	}
	else if(_stricmp(key.c_str(),"LoginGate") == 0)
	{
		info->LoginGate = ReadMapManagerNumber(value,-1);
	}
	else if(_stricmp(key.c_str(),"ExpRate") == 0 || _stricmp(key.c_str(),"ExperienceRate") == 0)
	{
		info->ExperienceRate = ReadMapManagerNumber(value,100);
	}
	else if(_stricmp(key.c_str(),"MasterExpRate") == 0 || _stricmp(key.c_str(),"MasterExperienceRate") == 0)
	{
		info->MasterExperienceRate = ReadMapManagerNumber(value,100);
	}
	else if(_stricmp(key.c_str(),"DropRate") == 0 || _stricmp(key.c_str(),"ItemDropRate") == 0)
	{
		info->ItemDropRate = ReadMapManagerNumber(value,100);
	}
	else if(_stricmp(key.c_str(),"ExeDropRate") == 0 || _stricmp(key.c_str(),"ExcItemDropRate") == 0)
	{
		info->ExcItemDropRate = ReadMapManagerNumber(value,1000);
	}
	else if(_stricmp(key.c_str(),"SetItemDropRate") == 0)
	{
		info->SetItemDropRate = ReadMapManagerNumber(value,0);
	}
	else if(_stricmp(key.c_str(),"SocketItemDropRate") == 0 || _stricmp(key.c_str(),"SocketItemDrop") == 0)
	{
		info->SocketItemDrop = ReadMapManagerNumber(value,0);
	}
	else if(_stricmp(key.c_str(),"HelperEnable") == 0)
	{
		info->HelperEnable = ReadMapManagerNumber(value,1);
	}
	else if(_stricmp(key.c_str(),"PartyEnable") == 0)
	{
		info->PartyEnable = ReadMapManagerNumber(value,1);
	}
	else if(_stricmp(key.c_str(),"TradeEnable") == 0)
	{
		info->TradeEnable = ReadMapManagerNumber(value,1);
	}
	else if(_stricmp(key.c_str(),"ResetEnable") == 0)
	{
		info->ResetEnable = ReadMapManagerNumber(value,1);
	}
	else if(_stricmp(key.c_str(),"GensBattle") == 0)
	{
		info->GensBattle = ReadMapManagerNumber(value,0);
	}
	else if(_stricmp(key.c_str(),"CustomStore") == 0)
	{
		info->CustomStore = ReadMapManagerNumber(value,0);
	}
	else if(_stricmp(key.c_str(),"CustomAttack") == 0)
	{
		info->CustomAttack = ReadMapManagerNumber(value,1);
		info->DisableCustomAttack = ((info->CustomAttack == 0)?1:0);
	}
	else if(_stricmp(key.c_str(),"DisableCustomAttack") == 0)
	{
		info->DisableCustomAttack = ReadMapManagerNumber(value,0);
		info->CustomAttack = ((info->DisableCustomAttack == 0)?1:0);
	}
	else if(_stricmp(key.c_str(),"CustomPick") == 0)
	{
		info->CustomPick = ReadMapManagerNumber(value,1);
	}
	else if(_stricmp(key.c_str(),"ZenType") == 0)
	{
		info->ZenType = ReadMapManagerNumber(value,0);
	}
	else if(_stricmp(key.c_str(),"ZenRate") == 0)
	{
		info->ZenRate = ReadMapManagerNumber(value,100);
	}
	else if(_stricmp(key.c_str(),"PartyControlEnable") == 0)
	{
		info->PartyControlEnable = ReadMapManagerNumber(value,1);
	}
	else if(_stricmp(key.c_str(),"MoneyDropRate") == 0)
	{
		info->MoneyDropRate = ReadMapManagerNumber(value,100);
	}
	else if(_stricmp(key.c_str(),"MoneyDropAmount") == 0)
	{
		info->MoneyDropAmount = ReadMapManagerNumber(value,100);
	}
}

static bool IsMsProMapManagerFormat(char* path)
{
	std::ifstream file(path);

	if(file.is_open() == false)
	{
		return false;
	}

	std::string line;

	while(std::getline(file,line))
	{
		line = TrimMapManagerText(StripMapManagerComment(line));

		if(line.empty() != 0)
		{
			continue;
		}

		return (line[0] == '[');
	}

	return false;
}

static void LoadMsProMapManagerFormat(CMapManager* manager,char* path)
{
	std::ifstream file(path);

	if(file.is_open() == false)
	{
		ErrorMessageBox(path);
		return;
	}

	manager->m_MapManagerInfo.clear();

	MAP_MANAGER_INFO info;
	bool hasInfo = false;
	std::string line;

	while(std::getline(file,line))
	{
		line = TrimMapManagerText(StripMapManagerComment(line));

		if(line.empty() != 0)
		{
			continue;
		}

		if(_stricmp(line.c_str(),"end") == 0)
		{
			break;
		}

		int index = -1;

		if(ReadMapManagerSection(line,&index) != false)
		{
			if(hasInfo != false)
			{
				manager->m_MapManagerInfo[info.Index] = info;
			}

			InitMapManagerInfo(&info,index);
			hasInfo = true;
			continue;
		}

		if(hasInfo == false)
		{
			continue;
		}

		size_t separator = line.find('=');

		if(separator == std::string::npos)
		{
			continue;
		}

		ApplyMapManagerKey(&info,TrimMapManagerText(line.substr(0,separator)),TrimMapManagerText(line.substr(separator+1)));
	}

	if(hasInfo != false)
	{
		manager->m_MapManagerInfo[info.Index] = info;
	}
}

static void LoadLegacyMapManagerFormat(CMapManager* manager,char* path)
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

	manager->m_MapManagerInfo.clear();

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

			MAP_MANAGER_INFO info;
			InitMapManagerInfo(&info,lpMemScript->GetNumber());

			info.NonPK = lpMemScript->GetAsNumber();

			info.ViewRange = lpMemScript->GetAsNumber();

			info.ExperienceRate = lpMemScript->GetAsNumber();
			info.MasterExperienceRate = info.ExperienceRate;

			info.ItemDropRate = lpMemScript->GetAsNumber();

			info.ExcItemDropRate = lpMemScript->GetAsNumber();

			info.SetItemDropRate = lpMemScript->GetAsNumber();

			info.SocketItemDrop = lpMemScript->GetAsNumber();

			#if(GAMESERVER_UPDATE>=603)

			info.HelperEnable = lpMemScript->GetAsNumber();

			#else

			info.HelperEnable = 0;

			#endif

			#if(GAMESERVER_UPDATE>=501)

			info.GensBattle = lpMemScript->GetAsNumber();

			#else

			info.GensBattle = 0;

			#endif

			info.DisableCustomAttack = lpMemScript->GetAsNumber();
			info.CustomAttack = ((info.DisableCustomAttack == 0)?1:0);

			strcpy_s(info.Name,lpMemScript->GetAsString());

			manager->m_MapManagerInfo[info.Index] = info;
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMapManager::CMapManager() // OK
{
	this->m_MapManagerInfo.clear();
}

CMapManager::~CMapManager() // OK
{

}

void CMapManager::Load(char* path) // OK
{
	if(IsMsProMapManagerFormat(path) != false)
	{
		LoadMsProMapManagerFormat(this,path);
	}
	else
	{
		LoadLegacyMapManagerFormat(this,path);
	}
}

int CMapManager::GetMapNonPK(int index,LPOBJ lpObj,LPOBJ lpTarget) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		//pkfree
		if(!gPKFree.CheckPKZona(index,lpObj->X,lpObj->Y) && !gPKFree.CheckPKZona(index,lpTarget->X,lpTarget->Y)){
			return gServerInfo.m_NonPK;
		}else {
			return 0;
		}
	}
	else
	{
		//pkfree
		if(!gPKFree.CheckPKZona(index,lpObj->X,lpObj->Y) && !gPKFree.CheckPKZona(index,lpTarget->X,lpTarget->Y)){
			return ((it->second.NonPK==-1)?gServerInfo.m_NonPK:((it->second.NonPK==1)?1:0));
		}else {
			return 0;
		}
		
	}
}

int CMapManager::GetMapNonPK(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return gServerInfo.m_NonPK;
	}
	else
	{
		return ((it->second.NonPK==-1)?gServerInfo.m_NonPK:((it->second.NonPK==1)?1:0));
	}
}

int CMapManager::GetMapNonOutlaw(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 0;
	}
	else
	{
		return ((it->second.NonPK==-1)?0:((it->second.NonPK==2)?1:0));
	}
}

int CMapManager::GetMapPKItemDrop(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 0;
	}
	else
	{
		return ((it->second.PKItemDrop==-1)?0:it->second.PKItemDrop);
	}
}

int CMapManager::GetMapViewRange(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 15;
	}
	else
	{
		return ((it->second.ViewRange==-1)?15:it->second.ViewRange);
	}
}

int CMapManager::GetMapDeathGate(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return -1;
	}
	else
	{
		return ((it->second.DeathGate==-1)?-1:it->second.DeathGate);
	}
}

int CMapManager::GetMapLoginGate(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return -1;
	}
	else
	{
		return ((it->second.LoginGate==-1)?-1:it->second.LoginGate);
	}
}

int CMapManager::GetMapExperienceRate(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 100;
	}
	else
	{
		return ((it->second.ExperienceRate==-1)?100:it->second.ExperienceRate);
	}
}

int CMapManager::GetMapMasterExperienceRate(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 100;
	}
	else
	{
		return ((it->second.MasterExperienceRate==-1)?100:it->second.MasterExperienceRate);
	}
}

int CMapManager::GetMapItemDropRate(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 100;
	}
	else
	{
		return ((it->second.ItemDropRate==-1)?100:it->second.ItemDropRate);
	}
}

int CMapManager::GetMapExcItemDropRate(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 1000;
	}
	else
	{
		return ((it->second.ExcItemDropRate==-1)?1000:it->second.ExcItemDropRate);
	}
}

int CMapManager::GetMapSetItemDropRate(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 0;
	}
	else
	{
		return ((it->second.SetItemDropRate==-1)?0:it->second.SetItemDropRate);
	}
}

int CMapManager::GetMapSocketItemDrop(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 0;
	}
	else
	{
		return ((it->second.SocketItemDrop==-1)?0:it->second.SocketItemDrop);
	}
}

int CMapManager::GetMapHelperEnable(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 1;
	}
	else
	{
		return ((it->second.HelperEnable==-1)?1:it->second.HelperEnable);
	}
}

int CMapManager::GetMapPartyEnable(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 1;
	}
	else
	{
		return ((it->second.PartyEnable==-1)?1:it->second.PartyEnable);
	}
}

int CMapManager::GetMapTradeEnable(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 1;
	}
	else
	{
		return ((it->second.TradeEnable==-1)?1:it->second.TradeEnable);
	}
}

int CMapManager::GetMapResetEnable(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 1;
	}
	else
	{
		return ((it->second.ResetEnable==-1)?1:it->second.ResetEnable);
	}
}

int CMapManager::GetMapGensBattle(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 0;
	}
	else
	{
		return ((it->second.GensBattle==-1)?0:it->second.GensBattle);
	}
}

int CMapManager::GetMapCustomStore(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 0;
	}
	else
	{
		return ((it->second.CustomStore==-1)?0:it->second.CustomStore);
	}
}

int CMapManager::GetMapCustomPick(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 1;
	}
	else
	{
		return ((it->second.CustomPick==-1)?1:it->second.CustomPick);
	}
}

int CMapManager::GetMapZenType(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 0;
	}
	else
	{
		return ((it->second.ZenType==-1)?0:it->second.ZenType);
	}
}

int CMapManager::GetMapZenRate(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 100;
	}
	else
	{
		return ((it->second.ZenRate==-1)?100:it->second.ZenRate);
	}
}

int CMapManager::GetMapPartyControlEnable(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 1;
	}
	else
	{
		return ((it->second.PartyControlEnable==-1)?1:it->second.PartyControlEnable);
	}
}

int CMapManager::GetMapMoneyDropRate(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 100;
	}
	else
	{
		return ((it->second.MoneyDropRate==-1)?100:it->second.MoneyDropRate);
	}
}

int CMapManager::GetMapMoneyDropAmount(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 100;
	}
	else
	{
		return ((it->second.MoneyDropAmount==-1)?100:it->second.MoneyDropAmount);
	}
}

int CMapManager::GetMapDisableCustomAttack(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return 0;
	}
	else
	{
		return ((it->second.DisableCustomAttack==-1)?0:it->second.DisableCustomAttack);
	}
}


char* CMapManager::GetMapName(int index) // OK
{
	std::map<int,MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if(it == this->m_MapManagerInfo.end())
	{
		return "NoName";
	}
	else
	{
		return it->second.Name;
	}
}
int CMapManager::IsValidMap(int index) // OK
{
	std::map<int, MAP_MANAGER_INFO>::iterator it = this->m_MapManagerInfo.find(index);

	if (it != this->m_MapManagerInfo.end())
	{
		return 1;
	}

	return 0;
}
