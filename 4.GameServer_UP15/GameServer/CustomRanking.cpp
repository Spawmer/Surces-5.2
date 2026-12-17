#include "stdafx.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "Util.h"
#include "Message.h"
#include "User.h"
#include "Path.h"
#include "ServerInfo.h"
#include "MemScript.h"
#include "CustomRanking.h"
#include "Notice.h"
#include "ItemManager.h"
#include "ObjectManager.h"
#include "CustomWing.h"

CCustomRanking gCustomRanking;

void CCustomRanking::Load(char* path)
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

	for(int n=0;n < MAX_RANK;n++)
	{
		this->r_Data[n];
	}

	this->m_count = 0;

	try
	{
		while(true)
		{
			if(lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			int section = lpMemScript->GetNumber();

			while(true)
			{
				if(section == 0)
				{
					if(strcmp("end",lpMemScript->GetAsString()) == 0)
					{
						break;
					}

					int index = lpMemScript->GetNumber();

					strcpy_s(this->r_Data[index].Name, lpMemScript->GetAsString());

					strcpy_s(this->r_Data[index].Col1, lpMemScript->GetAsString());

					strcpy_s(this->r_Data[index].Col2, lpMemScript->GetAsString());

					strcpy_s(this->r_Data[index].Col3, lpMemScript->GetAsString());

					strcpy_s(this->r_Data[index].Col4, lpMemScript->GetAsString());

					this->m_count++;
				}
			}
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;

	//LogAdd(LOG_BLUE, "[ServerInfo] CustomRanking Info loaded successfully");
}

void CCustomRanking::GCReqRankingCount(int Index,PMSG_CUSTOM_RANKING_COUNT_RECV* lpMsg)
{

#if (GAMESERVER_CLIENTE_UPDATE >= 6)

	if(gServerInfo.m_CustomRankingSwitch == 0)
	{
		return;
	}

	PMSG_CUSTOM_RANKING_COUNT_SEND pMsg;

    pMsg.header.set(0xF3,0xE7, sizeof(pMsg)); 

	pMsg.count = (this->m_count > MAX_RANK) ? MAX_RANK : this->m_count;

	DataSend(Index, (LPBYTE)&pMsg, pMsg.header.size);

#endif

}

void CCustomRanking::GCReqRanking(int Index,PMSG_CUSTOM_RANKING_RECV* lpMsg)
{

#if (GAMESERVER_CLIENTE_UPDATE >= 6)

	if(gServerInfo.m_CustomRankingSwitch == 0)
	{
		return;
	}

	if(gObjIsConnected(Index) == false)
	{
		return;
	}

	if (this->m_count <= 0 )
	{
		return;
	}

	if (lpMsg->type < 0 || lpMsg->type >= this->m_count)
	{
		return;
	}

	if (this->m_count == 0)
	{
		return;
	}

	SDHP_CUSTOM_RANKING_SEND pMsg;

    pMsg.header.set(0xF4, sizeof(pMsg)); 

	pMsg.index = Index;

	pMsg.type = lpMsg->type;

	gDataServerConnection.DataSend((BYTE*)&pMsg,pMsg.header.size);

#endif
}

void CCustomRanking::GDCustomRankingRecv(SDHP_CUSTOM_RANKING_RECV* lpMsg)
{
#if (GAMESERVER_CLIENTE_UPDATE >= 6)

	if( lpMsg == NULL )
	{
		return;
	}

	// Top can contain 50 rows (5500 bytes); the previous 4096-byte stack buffer overflowed.
    const int packetSize=MAKE_NUMBERW(lpMsg->header.size[0],lpMsg->header.size[1]);
    if(lpMsg->type<0 || lpMsg->type>=this->m_count || lpMsg->count<0 || lpMsg->count>50
        || packetSize<sizeof(*lpMsg) || lpMsg->count>(packetSize-sizeof(*lpMsg))/sizeof(CUSTOM_RANKING_DATA))return;
    BYTE send[sizeof(PMSG_CUSTOM_RANKING_SEND)+50*sizeof(CUSTOM_RANKING_DATA)] = {};

	PMSG_CUSTOM_RANKING_SEND pMsg = {};

	pMsg.header.set(0xF3,0xE6,0);

	int size = sizeof(pMsg);

	memcpy(pMsg.rankname, this->r_Data[lpMsg->type].Name, sizeof(pMsg.rankname));
	memcpy(pMsg.col1, this->r_Data[lpMsg->type].Col1, sizeof(pMsg.col1));
	memcpy(pMsg.col2, this->r_Data[lpMsg->type].Col2, sizeof(pMsg.col2));
	memcpy(pMsg.col3, this->r_Data[lpMsg->type].Col3, sizeof(pMsg.col3));
	memcpy(pMsg.col4, this->r_Data[lpMsg->type].Col4, sizeof(pMsg.col4));

	pMsg.count = 0;

	CUSTOM_RANKING_DATA info;

	for (int n = 0; n < lpMsg->count; n++)
	{
		CUSTOM_RANKING_DATA* lpInfo = (CUSTOM_RANKING_DATA*)(((BYTE*)lpMsg) + sizeof(SDHP_CUSTOM_RANKING_RECV) + (sizeof(CUSTOM_RANKING_DATA) * n));
		memcpy(info.Value1, lpInfo->Value1, sizeof(info.Value1));
		memcpy(info.Value2, lpInfo->Value2, sizeof(info.Value2));
		memcpy(info.Value3, lpInfo->Value3, sizeof(info.Value3));
		memcpy(info.Value4, lpInfo->Value4, sizeof(info.Value4));

		pMsg.count++;

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send,&pMsg,sizeof(pMsg));

	DataSend(lpMsg->index,send,size);

#endif
}

// ============================================================================
// Ranking System 2.0 - selected character equipment / 3D preview
// ============================================================================
namespace
{
    int RankingFindOnlineCharacter(const char* name)
    {
        if (name == 0 || name[0] == 0)
            return -1;

        for (int n = OBJECT_START_USER; n < MAX_OBJECT; ++n)
        {
            if (gObjIsConnected(n) == 0)
                continue;

            if (gObj[n].Type != OBJECT_USER)
                continue;

            if (_stricmp(gObj[n].Name, name) == 0)
                return n;
        }

        return -1;
    }

    void RankingBuildCharSet(BYTE dbClass, CItem inventory[RANKING_DETAIL_EQUIP_SLOTS], BYTE out[18])
    {
        memset(out, 0, 18);
        out[0] = (BYTE)gObjectManager.gObjFixClassPacket(dbClass);

        WORD temp[RANKING_DETAIL_EQUIP_SLOTS];
        for (int i = 0; i < RANKING_DETAIL_EQUIP_SLOTS; ++i)
        {
            if (i == 0 || i == 1)
                temp[i] = inventory[i].IsItem() ? inventory[i].m_Index : 0xFFFF;
            else
                temp[i] = inventory[i].IsItem() ? (inventory[i].m_Index % MAX_ITEM_TYPE) : 0x1FF;
        }

        out[1] = temp[0] % 256;
        out[12] |= (temp[0] / 16) & 0xF0;
        out[2] = temp[1] % 256;
        out[13] |= (temp[1] / 16) & 0xF0;

        out[3] |= (temp[2] & 0x0F) << 4;
        out[9] |= (temp[2] & 0x10) << 3;
        out[13] |= (temp[2] & 0x1E0) >> 5;

        out[3] |= (temp[3] & 0x0F);
        out[9] |= (temp[3] & 0x10) << 2;
        out[14] |= (temp[3] & 0x1E0) >> 1;

        out[4] |= (temp[4] & 0x0F) << 4;
        out[9] |= (temp[4] & 0x10) << 1;
        out[14] |= (temp[4] & 0x1E0) >> 5;

        out[4] |= (temp[5] & 0x0F);
        out[9] |= (temp[5] & 0x10);
        out[15] |= (temp[5] & 0x1E0) >> 1;

        out[5] |= (temp[6] & 0x0F) << 4;
        out[9] |= (temp[6] & 0x10) >> 1;
        out[15] |= (temp[6] & 0x1E0) >> 5;

        int level = 0;
        BYTE table[7] = { 1,0,6,5,4,3,2 };
        for (int i = 0; i < 7; ++i)
        {
            if (temp[i] == 0x1FF || temp[i] == 0xFFFF)
                continue;

            int encodedLevel = ((inventory[i].m_Level - 1) / 2);
            if (encodedLevel < 0) encodedLevel = 0;
            level |= (encodedLevel & 7) << (i * 3);
            out[10] |= ((inventory[i].m_NewOption & 0x3F) ? 2 : 0) << table[i];
            out[11] |= ((inventory[i].m_SetOption & 0x03) ? 2 : 0) << table[i];
        }

        out[6] = level >> 16;
        out[7] = level >> 8;
        out[8] = level;

#if(GAMESERVER_UPDATE>=601)
        if (temp[7] >= 0 && temp[7] <= 2) { out[5] |= 4; out[9] |= temp[7] + 1; }
        else if (temp[7] >= 3 && temp[7] <= 6) { out[5] |= 8; out[9] |= temp[7] - 2; }
        else if (temp[7] == 30) { out[5] |= 8; out[9] |= 5; }
        else if (temp[7] >= 36 && temp[7] <= 40) { out[5] |= 12; out[9] |= temp[7] - 35; }
        else if (temp[7] == 41) { out[5] |= 4; out[9] |= 4; }
        else if (temp[7] == 42) { out[5] |= 8; out[9] |= 6; }
        else if (temp[7] == 43) { out[5] |= 12; out[9] |= 6; }
        else if (temp[7] == 49) { out[5] |= 8; out[9] |= 7; }
        else if (temp[7] == 50) { out[5] |= 12; out[9] |= 7; }
        else if (temp[7] >= 130 && temp[7] <= 135) { out[5] |= 12; out[17] |= (temp[7] - 129) << 5; }
        else if (temp[7] >= 262 && temp[7] <= 265) { out[5] |= 8; out[16] |= (temp[7] - 261) << 2; }
        else if (temp[7] == 266) { out[5] |= 4; out[9] |= 5; }
        else if (temp[7] == 267) { out[5] |= 4; out[9] |= 6; }
        else if (temp[7] != 0x1FF && gCustomWing.CheckCustomWingByItem(GET_ITEM(12, temp[7])) != 0)
        {
            out[5] |= 12;
            out[17] |= (gCustomWing.GetCustomWingIndex(GET_ITEM(12, temp[7])) + 1) << 1;
        }
#else
        if (temp[7] == 0x1FF) out[5] |= 12;
        else if (temp[7] >= 0 && temp[7] <= 2) out[5] |= temp[7] << 2;
        else if (temp[7] >= 3 && temp[7] <= 6) { out[5] |= 12; out[9] |= temp[7] - 2; }
        else if (temp[7] == 30) { out[5] |= 12; out[9] |= 5; }
        else if (temp[7] >= 36 && temp[7] <= 40) { out[5] |= 12; out[16] |= (temp[7] - 35) << 2; }
        else if (temp[7] == 41) { out[5] |= 12; out[9] |= 6; }
        else if (temp[7] == 42) { out[5] |= 12; out[16] |= 28; }
        else if (temp[7] == 43) { out[5] |= 12; out[16] |= 24; }
        else if (temp[7] >= 130 && temp[7] <= 135) { out[5] |= 12; out[17] |= (temp[7] - 129) << 5; }
        else if (temp[7] != 0x1FF && gCustomWing.CheckCustomWingByItem(GET_ITEM(12, temp[7])) != 0)
        {
            out[5] |= 12;
            out[17] |= (gCustomWing.GetCustomWingIndex(GET_ITEM(12, temp[7])) + 1) << 1;
        }
#endif

        if (temp[8] == 0x1FF) out[5] |= 3;
        else if (temp[8] >= 0 && temp[8] <= 2) out[5] |= temp[8];
        else if (temp[8] == 3) { out[5] |= 3; out[10] |= 1; }
        else if (temp[8] == 4) { out[5] |= 3; out[12] |= 1; }
        else if (temp[8] == 37)
        {
            out[5] |= 3;
            out[10] &= 0xFE;
            out[12] &= 0xFE;
            out[12] |= 4;
            if ((inventory[8].m_NewOption & 1) != 0) out[16] |= 1;
            else if ((inventory[8].m_NewOption & 2) != 0) out[16] |= 2;
            else if ((inventory[8].m_NewOption & 4) != 0) out[17] |= 1;
        }
        else if (temp[8] == 64 || temp[8] == 65 || temp[8] == 67) out[16] |= (temp[8] - 63) << 5;
        else if (temp[8] == 80) out[16] |= 0xE0;
        else if (temp[8] == 106) out[16] |= 0xA0;
        else if (temp[8] == 123) out[16] |= 0x60;
    }

    void RankingFillClientItems(CItem inventory[RANKING_DETAIL_EQUIP_SLOTS], BYTE out[RANKING_DETAIL_EQUIP_SLOTS][RANKING_DETAIL_NET_ITEM_SIZE])
    {
        for (int i = 0; i < RANKING_DETAIL_EQUIP_SLOTS; ++i)
        {
            if (inventory[i].IsItem() == 0)
            {
                memset(out[i], 0xFF, RANKING_DETAIL_NET_ITEM_SIZE);
                continue;
            }

            memset(out[i], 0, RANKING_DETAIL_NET_ITEM_SIZE);
            gItemManager.ItemByteConvert(out[i], inventory[i]);
        }
    }

    void RankingSendDetailToClient(int index, BYTE online, const char* name, const char* guild,
        BYTE dbClass, WORD level, DWORD reset, DWORD masterReset, DWORD masterLevel,
        CItem inventory[RANKING_DETAIL_EQUIP_SLOTS])
    {
        if (gObjIsConnected(index) == 0)
            return;

        PMSG_RANKING_DETAIL_SEND pMsg = {};
        pMsg.header.set(0xF3, 0xE8, sizeof(pMsg));
        pMsg.result = 1;
        pMsg.online = online;
        strncpy_s(pMsg.name, name, _TRUNCATE);
        if (guild != 0) strncpy_s(pMsg.guild, guild, _TRUNCATE);
        pMsg.Class = (BYTE)gObjectManager.gObjFixClassPacket(dbClass);
        pMsg.Level = level;
        pMsg.Reset = reset;
        pMsg.MasterReset = masterReset;
        pMsg.MasterLevel = masterLevel;

        RankingBuildCharSet(dbClass, inventory, pMsg.CharSet);
        RankingFillClientItems(inventory, pMsg.Item);

        DataSend(index, (BYTE*)&pMsg, sizeof(pMsg));
    }
}

void CCustomRanking::CGReqDetail(int Index, PMSG_RANKING_DETAIL_RECV* lpMsg)
{
#if (GAMESERVER_CLIENTE_UPDATE >= 6)
    if (lpMsg == 0 || gObjIsConnected(Index) == 0)
        return;

    char name[11] = {};
    memcpy(name, lpMsg->name, 10);
    name[10] = 0;

    if (name[0] == 0)
        return;

    const int target = RankingFindOnlineCharacter(name);
    if (target >= 0)
    {
        LPOBJ lpTarget = &gObj[target];
        CItem equip[RANKING_DETAIL_EQUIP_SLOTS];
        for (int i = 0; i < RANKING_DETAIL_EQUIP_SLOTS; ++i)
            equip[i] = lpTarget->Inventory[i];

        RankingSendDetailToClient(Index, 1, lpTarget->Name, lpTarget->GuildName,
            lpTarget->DBClass, lpTarget->Level, lpTarget->Reset, lpTarget->MasterReset,
            lpTarget->MasterLevel, equip);
        return;
    }

    SDHP_RANKING_DETAIL_SEND pMsg = {};
    pMsg.header.set(0xFE, sizeof(pMsg));
    pMsg.index = Index;
    strncpy_s(pMsg.name, name, _TRUNCATE);
    gDataServerConnection.DataSend((BYTE*)&pMsg, sizeof(pMsg));
#endif
}

void CCustomRanking::DGDetailRecv(SDHP_RANKING_DETAIL_RECV* lpMsg)
{
#if (GAMESERVER_CLIENTE_UPDATE >= 6)
    if (lpMsg == 0 || gObjIsConnected(lpMsg->index) == 0)
        return;

    if (lpMsg->result == 0)
    {
        PMSG_RANKING_DETAIL_SEND pMsg = {};
        pMsg.header.set(0xF3, 0xE8, sizeof(pMsg));
        pMsg.result = 0;
        strncpy_s(pMsg.name, lpMsg->name, _TRUNCATE);
        DataSend(lpMsg->index, (BYTE*)&pMsg, sizeof(pMsg));
        return;
    }

    // If the player became online while the DB query was in flight, prefer
    // the live GameServer inventory so the panel is truly real-time.
    const int target = RankingFindOnlineCharacter(lpMsg->name);
    if (target >= 0)
    {
        LPOBJ lpTarget = &gObj[target];
        CItem equip[RANKING_DETAIL_EQUIP_SLOTS];
        for (int i = 0; i < RANKING_DETAIL_EQUIP_SLOTS; ++i)
            equip[i] = lpTarget->Inventory[i];

        RankingSendDetailToClient(lpMsg->index, 1, lpTarget->Name, lpTarget->GuildName,
            lpTarget->DBClass, lpTarget->Level, lpTarget->Reset, lpTarget->MasterReset,
            lpTarget->MasterLevel, equip);
        return;
    }

    CItem equip[RANKING_DETAIL_EQUIP_SLOTS];
    for (int i = 0; i < RANKING_DETAIL_EQUIP_SLOTS; ++i)
    {
        equip[i].Clear();
        gItemManager.ConvertItemByte(&equip[i], lpMsg->Inventory[i]);
    }

    RankingSendDetailToClient(lpMsg->index, 0, lpMsg->name, lpMsg->guild,
        lpMsg->DBClass, lpMsg->Level, lpMsg->Reset, lpMsg->MasterReset,
        lpMsg->MasterLevel, equip);
#endif
}

