#pragma once

#define MAX_RANK 50
#include "Protocol.h"

class CustomRanking
{
public:

	struct PMSG_CUSTOM_RANKING_RECV
	{
		PSWMSG_HEAD h;
		int index;
		char rankname[60];
		char col1[20];
		char col2[20];
		char col3[20];
		char col4[20];
		int count;
	};

	struct PMSG_CUSTOM_RANKING_COUNT_RECV
	{
		PSBMSG_HEAD header; // C1:BF:51
		int count;
	};

	struct PMSG_CUSTOM_RANKING_COUNT_SEND
	{
		PSBMSG_HEAD header; // C1:BF:51
	};

	struct PMSG_CUSTOM_RANKING_SEND
	{
		PSBMSG_HEAD header; // C1:BF:51
		BYTE type;
	};

	struct CUSTOM_RANKING_DATA
	{
		char Value1[20];
		char Value2[30];
		char Value3[30];
		char Value4[30];

	};

	struct RANK_INFO_SEND
	{
		char NameRank[128];
	};

	struct PMSG_RANK_INFO
	{
		PWMSG_HEAD2 h;
		RANK_INFO_SEND Info[MAX_RANK];
	};

    enum
    {
        RANKING_EQUIP_SLOTS = 12,
        RANKING_ITEM_PACKET_SIZE = 12,
    };

    struct PMSG_RANKING_DETAIL_REQ
    {
        PSBMSG_HEAD header; // C1:F3:E8
        char name[11];
    };

    struct PMSG_RANKING_DETAIL_RECV
    {
        PSWMSG_HEAD header; // C2:F3:E8
        BYTE result;
        BYTE online;
        char name[11];
        char guild[11];
        BYTE Class;          // protocol class code
        WORD Level;
        DWORD Reset;
        DWORD MasterReset;
        DWORD MasterLevel;
        BYTE CharSet[18];
        BYTE Item[RANKING_EQUIP_SLOTS][RANKING_ITEM_PACKET_SIZE];
    };

    struct RANKING_DETAIL_DATA
    {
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
        BYTE Item[RANKING_EQUIP_SLOTS][RANKING_ITEM_PACKET_SIZE];
    };
	CustomRanking();
	virtual ~CustomRanking();
	void OpenWindow();
	bool IsOpen() const;
	void ClearCustomRanking();
	void GCReqRanking(PMSG_CUSTOM_RANKING_RECV* lpMsg, int size);
	void GCReqRankingCount(PMSG_CUSTOM_RANKING_COUNT_RECV* lpMsg);
	void DrawRankPanelWindow();
	void RequestDetail(const char* name);
	void GCRecvDetail(PMSG_RANKING_DETAIL_RECV* lpMsg, int size);
	int RankingType;
	int RankEnable;
	int RankingCount;
	int count;
	std::vector<std::string> mListRanking;
	void RankNameRev(PMSG_RANK_INFO* lpMsg);
	RANK_INFO_SEND m_RankInfo[MAX_RANK];
	int SelectBarRankingNumber;
	int SelectedRankIndex;
	RANKING_DETAIL_DATA Detail;
	DWORD DetailRequestTick;
	bool DetailPending;
	float WindowX;
	float WindowY;
	bool WindowDragging;
	int WindowDragOffsetX;
	int WindowDragOffsetY;
private:
	char rankname[60];
	char col1[20];
	char col2[20];
	char col3[20];
	char col4[20];
	CUSTOM_RANKING_DATA gCustomRanking[MAX_RANK];
	int RankLoad;
	int ranknamecount;
};
extern CustomRanking gCustomRanking;