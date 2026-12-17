// ---
#include "Protocol.h"
// ---
#define MAX_RANK  10
// ---
struct CUSTOM_RANKING
{
	int index;
	char Name[60];
	char Col1[20];
	char Col2[20];
	char Col3[20];
	char Col4[20];
};
// ---
struct CUSTOM_RANKING_DATA
{
	char Value1[20];
	char Value2[30];
	char Value3[30];
	char Value4[30];
};

//**********************************************//
//********** GameServer -> DataServer **********//
//**********************************************//
struct SDHP_CUSTOM_RANKING_SEND 
{
    PBMSG_HEAD header;
	WORD index;
	WORD type;
};

//**********************************************//
//********** DataServer -> GameServer **********//
//**********************************************//
struct SDHP_CUSTOM_RANKING_RECV
{
	PWMSG_HEAD header; 
	int index;
	int type;
	int count;
};

//**********************************************//
//********** GameServer -> Cliente    **********//
//**********************************************//

struct PMSG_CUSTOM_RANKING_SEND
{

	PSWMSG_HEAD header;
	int index;
	char rankname[60];
	char col1[20];
	char col2[20];
	char col3[20];
	char col4[20];

	int count;
};

struct PMSG_CUSTOM_RANKING_COUNT_SEND
{
	PSBMSG_HEAD header; // C1:BF:51
	int count;
};

//**********************************************//
//********** Cliente -> GameServer    **********//
//**********************************************//

struct PMSG_CUSTOM_RANKING_COUNT_RECV
{
	PSBMSG_HEAD header; // C1:BF:51
};

struct PMSG_CUSTOM_RANKING_RECV
{
	PSBMSG_HEAD header; // C1:BF:51
	BYTE type;
};


#define RANKING_DETAIL_EQUIP_SLOTS 12
#define RANKING_DETAIL_DB_ITEM_SIZE 16
#define RANKING_DETAIL_NET_ITEM_SIZE 12

// Client -> GameServer (C1:F3:E8)
struct PMSG_RANKING_DETAIL_RECV
{
    PSBMSG_HEAD header;
    char name[11];
};

// GameServer -> Client (C2:F3:E8)
struct PMSG_RANKING_DETAIL_SEND
{
    PSWMSG_HEAD header;
    BYTE result;
    BYTE online;
    char name[11];
    char guild[11];
    BYTE Class;
    WORD Level;
    DWORD Reset;
    DWORD MasterReset;
    DWORD MasterLevel;
    BYTE CharSet[18];
    BYTE Item[RANKING_DETAIL_EQUIP_SLOTS][RANKING_DETAIL_NET_ITEM_SIZE];
};

// GameServer -> DataServer (C1:FE)
struct SDHP_RANKING_DETAIL_SEND
{
    PBMSG_HEAD header;
    WORD index;
    char name[11];
};

// DataServer -> GameServer (C2:FE)
struct SDHP_RANKING_DETAIL_RECV
{
    PWMSG_HEAD header;
    WORD index;
    BYTE result;
    char name[11];
    char guild[11];
    BYTE DBClass;
    WORD Level;
    DWORD Reset;
    DWORD MasterReset;
    DWORD MasterLevel;
    BYTE Inventory[RANKING_DETAIL_EQUIP_SLOTS][RANKING_DETAIL_DB_ITEM_SIZE];
};

struct RANK_INFO_SEND
{
	char NameRank[128];
};

// ---
class CCustomRanking
{
public:
	void Load(char* path);
	void GCReqRanking(int Index,PMSG_CUSTOM_RANKING_RECV* pMsg);
	void GCReqRankingCount(int Index,PMSG_CUSTOM_RANKING_COUNT_RECV* lpMsg);
	void CGReqDetail(int Index, PMSG_RANKING_DETAIL_RECV* lpMsg);
	void DGDetailRecv(SDHP_RANKING_DETAIL_RECV* lpMsg);
	// ---
	int GetRankIndex(int aIndex);
	void CheckUpdate(LPOBJ lpObj);
	void GDCustomRankingRecv(SDHP_CUSTOM_RANKING_RECV* lpMsg);

private:
	int m_count;
	// ---
	CUSTOM_RANKING r_Data[MAX_RANK];
};
extern CCustomRanking gCustomRanking;
// ---
