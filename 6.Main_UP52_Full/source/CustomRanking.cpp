#include "stdafx.h"
#include "CustomRanking.h"
#include "Protocol.h"
#include "CustomMessage.h"
#include "CBInterface.h"
#include "Util.h"
#include "Protect.h"
#include "Other.h"
#include "NewUISystem.h"
#include "UIControls.h"
#include "wsclientinline.h"
#include "CharacterManager.h"
#include "NewUIMyInventory.h"
#include "NewUIItemMng.h"
#include "ZzzInventory.h"
#include "ZzzCharacter.h"
#include "ZzzInfomation.h"
#include "ZzzOpenglUtil.h"

int NextRanking = 0;
int PrevRanking = 0;

CustomRanking gCustomRanking;

// Implemented in ZzzScene.cpp. Keep global linkage (same pattern used by CharMakeWin.cpp).
void MoveCharacterCamera(vec3_t Origin, vec3_t Position, vec3_t Angle);

// -----------------------------------------------------------------
// Ranking System 2.0 detail panel (NCEm/MuDream-style)
// -----------------------------------------------------------------
namespace
{
    enum RANKING_IMAGE_ID
    {
        RANK_IMG_BG = 190500,
        RANK_IMG_PLATE_OWN,
        RANK_IMG_PLATE_GS,
        RANK_IMG_PLATE_ML,
        RANK_IMG_DROP,
        RANK_IMG_DROP_ARROW,
        RANK_IMG_HEADER,
        RANK_IMG_BOTTOM,
        RANK_IMG_PEDESTAL,
        RANK_IMG_GUILD_RIBBON,
        RANK_IMG_CLOSE,
        RANK_IMG_ROW_HOVER,
        RANK_IMG_ROW_SELECTED,
        RANK_IMG_RING_GOLD,
        RANK_IMG_RING_SILVER,
        RANK_IMG_RING_BRONZE,
        RANK_IMG_RING_NORMAL,
        RANK_IMG_SLOT,
        RANK_IMG_SLOT_HOVER,
        RANK_IMG_GUILD_ICON,
        RANK_IMG_PAGE_FIRST,
        RANK_IMG_PAGE_PREV,
        RANK_IMG_PAGE_NEXT,
        RANK_IMG_PAGE_LAST,
    };

    bool gRankingAssetsLoaded = false;
    ITEM* gRankingDetailItems[CustomRanking::RANKING_EQUIP_SLOTS] = {};
    CHARACTER gRankingPreviewCharacter = {};
    bool gRankingPreviewReady = false;
    float gRankingPreviewYaw = 0.0f;
    bool gRankingPreviewDragging = false;
    int gRankingPreviewLastMouseX = 0;

    void RankingLoadImage(const char* path, int id)
    {
        LoadBitmap((char*)path, id, GL_LINEAR);
    }

    void RankingEnsureAssets()
    {
        if (gRankingAssetsLoaded)
            return;

        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I160.tga", RANK_IMG_BG);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I32.tga", RANK_IMG_PLATE_OWN);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I33.tga", RANK_IMG_PLATE_GS);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I35.tga", RANK_IMG_PLATE_ML);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I58.tga", RANK_IMG_DROP);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I60.tga", RANK_IMG_DROP_ARROW);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I175.tga", RANK_IMG_ROW_SELECTED);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I113.tga", RANK_IMG_SLOT);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I15.tga", RANK_IMG_SLOT_HOVER);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I151.tga", RANK_IMG_GUILD_RIBBON);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_UI\\TournamentUI_I127.tga", RANK_IMG_HEADER);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_UI\\TournamentUI_I141.tga", RANK_IMG_ROW_HOVER);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I40.tga", RANK_IMG_BOTTOM);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I36.tga", RANK_IMG_PEDESTAL);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I11.tga", RANK_IMG_GUILD_ICON);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Character\\TournamentCharacter_I10.tga", RANK_IMG_RING_GOLD);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I3.tga", RANK_IMG_RING_SILVER);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I4.tga", RANK_IMG_RING_BRONZE);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I5.tga", RANK_IMG_RING_NORMAL);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I12.tga", RANK_IMG_PAGE_FIRST);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I13.tga", RANK_IMG_PAGE_PREV);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I18.tga", RANK_IMG_PAGE_NEXT);
        RankingLoadImage("Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I19.tga", RANK_IMG_PAGE_LAST);
        RankingLoadImage("Custom\\Interface\\UI_4\\UIPACK_DPI\\CloseX_01.tga", RANK_IMG_CLOSE);

        gRankingAssetsLoaded = true;
    }

    void RankingReleaseItems()
    {
        if (!gRankingAssetsLoaded || g_pNewItemMng == nullptr)
        {
            memset(gRankingDetailItems, 0, sizeof(gRankingDetailItems));
            return;
        }

        for (int i = 0; i < CustomRanking::RANKING_EQUIP_SLOTS; ++i)
        {
            if (gRankingDetailItems[i] != nullptr)
            {
                g_pNewItemMng->DeleteItem(gRankingDetailItems[i]);
                gRankingDetailItems[i] = nullptr;
            }
        }
    }

    void RankingBuildItems(const CustomRanking::RANKING_DETAIL_DATA& detail)
    {
        RankingReleaseItems();

        if (g_pNewItemMng == nullptr)
            return;

        for (int i = 0; i < CustomRanking::RANKING_EQUIP_SLOTS; ++i)
        {
            BYTE packet[CustomRanking::RANKING_ITEM_PACKET_SIZE];
            memcpy(packet, detail.Item[i], sizeof(packet));

            if (ConvertItemType(packet) == 0x1FFF)
                continue;

            gRankingDetailItems[i] = g_pNewItemMng->CreateItem(packet);
        }
    }

    void RankingBuildPreview(const CustomRanking::RANKING_DETAIL_DATA& detail)
    {
        if (!detail.result)
        {
            gRankingPreviewReady = false;
            return;
        }

        if (gRankingPreviewReady)
            DeleteCloth(&gRankingPreviewCharacter, &gRankingPreviewCharacter.Object);

        memset(&gRankingPreviewCharacter, 0, sizeof(gRankingPreviewCharacter));
        CreateCharacterPointer(&gRankingPreviewCharacter, MODEL_PLAYER, 0, 0, 0.0f);
        gRankingPreviewCharacter.Class = gCharacterManager.ChangeServerClassTypeToClientClassType(detail.Class);
        gRankingPreviewCharacter.Skin = 0;
        gRankingPreviewCharacter.Object.Kind = KIND_PLAYER;
        gRankingPreviewCharacter.Object.Visible = true;
        gRankingPreviewCharacter.Object.EnableShadow = false;
        ChangeCharacterExt(0, (BYTE*)detail.CharSet, &gRankingPreviewCharacter, nullptr);
        SetPlayerStop(&gRankingPreviewCharacter);
        gRankingPreviewYaw = 0.0f;
        gRankingPreviewReady = true;
    }

    const char* RankingTitleForPosition(int position)
    {
        if (position == 0) return "Archmage";
        if (position == 1) return "Fenrir Rider";
        return "Novice";
    }

    DWORD RankingTitleColor(int position)
    {
        if (position == 0) return eRed;
        if (position == 1) return eRed;
        return eGray100;
    }

    bool RankingMouseIn(float x, float y, float w, float h)
    {
        return SEASON3B::CheckMouseIn(x, y, w, h) == 1;
    }

    void RankingDrawImage(int id, float x, float y, float w, float h)
    {
        RenderBitmap(id, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, 1, 1, 0.0f);
    }

    struct RankingSlotRect
    {
        int slot;
        float x;
        float y;
        float w;
        float h;
    };

    void RankingRenderCharacterPreview(float x, float y, float w, float h)
    {
        if (!gRankingPreviewReady)
            return;

        const bool mouseIn = RankingMouseIn(x, y, w, h);
        const bool mouseDown = (GetKeyState(VK_LBUTTON) & 0x8000) != 0;

        if (mouseIn && mouseDown)
        {
            if (!gRankingPreviewDragging)
            {
                gRankingPreviewDragging = true;
                gRankingPreviewLastMouseX = MouseX;
            }
            else
            {
                const int delta = MouseX - gRankingPreviewLastMouseX;
                gRankingPreviewYaw += (float)delta * 0.75f;
                gRankingPreviewLastMouseX = MouseX;
            }
            pSetCursorFocus = true;
        }
        else if (!mouseDown)
        {
            gRankingPreviewDragging = false;
        }

        CHARACTER* c = &gRankingPreviewCharacter;
        OBJECT* o = &c->Object;

        if (!CharacterAnimation(c, o))
            SetPlayerStop(c);

        vec3_t oldCameraPos, oldCameraAngle;
        VectorCopy(CameraPosition, oldCameraPos);
        VectorCopy(CameraAngle, oldCameraAngle);
        const float oldFOV = CameraFOV;

        vec3_t cameraPosition, cameraAngle;
        Vector(10.0f, -500.0f, 50.0f, cameraPosition);
        Vector(-90.0f, 0.0f, 0.0f, cameraAngle);

        Vector(1.0f, 1.0f, 1.0f, o->Light);
        Vector(0.0f, 0.0f, gRankingPreviewYaw, o->Angle);
        o->Scale = 4.8f;

        CameraFOV = 11.0f;
        MoveCharacterCamera(o->Position, cameraPosition, cameraAngle);

        BeginOpengl(
            (int)(x / g_fScreenRate_x),
            (int)(y / g_fScreenRate_y),
            (int)(w / g_fScreenRate_x),
            (int)(h / g_fScreenRate_y));

        RenderCharacter(c, o);

        glViewport2(0, 0, WindowWidth, WindowHeight);
        EndOpengl();

        CameraFOV = oldFOV;
        VectorCopy(oldCameraPos, CameraPosition);
        VectorCopy(oldCameraAngle, CameraAngle);
    }
}

CustomRanking::CustomRanking() // OK
{
    this->SelectedRankIndex = -1;
    this->DetailRequestTick = 0;
    this->DetailPending = false;
    this->WindowX = -1.0f;
    this->WindowY = -1.0f;
    this->WindowDragging = false;
    this->WindowDragOffsetX = 0;
    this->WindowDragOffsetY = 0;
    memset(&this->Detail, 0, sizeof(this->Detail));
	this->ClearCustomRanking();
}

CustomRanking::~CustomRanking() // OK
{

}
void CustomRanking::ClearCustomRanking() // OK
{
	for (int n = 0; n < MAX_RANK; n++)
	{
		memset(gCustomRanking[n].Value1, 0, sizeof(gCustomRanking[n].Value1));
		memset(gCustomRanking[n].Value2, 0, sizeof(gCustomRanking[n].Value2));
		memset(gCustomRanking[n].Value3, 0, sizeof(gCustomRanking[n].Value3));
		memset(gCustomRanking[n].Value4, 0, sizeof(gCustomRanking[n].Value4));

	}
	this->RankEnable = 0;
    this->SelectedRankIndex = -1;
    this->DetailPending = false;
    memset(&this->Detail, 0, sizeof(this->Detail));

}

void CustomRanking::RequestDetail(const char* name)
{
    if (name == nullptr || name[0] == 0)
        return;

    PMSG_RANKING_DETAIL_REQ pMsg = {};
    pMsg.header.set(0xF3, 0xE8, sizeof(pMsg));
    strncpy_s(pMsg.name, name, _TRUNCATE);
    DataSend((BYTE*)&pMsg, pMsg.header.size);

    this->DetailRequestTick = GetTickCount();
    this->DetailPending = true;
}

void CustomRanking::GCRecvDetail(PMSG_RANKING_DETAIL_RECV* lpMsg)
{
    if (lpMsg == nullptr)
        return;

    memset(&this->Detail, 0, sizeof(this->Detail));
    this->Detail.result = lpMsg->result;
    this->Detail.online = lpMsg->online;
    memcpy(this->Detail.name, lpMsg->name, sizeof(this->Detail.name));
    memcpy(this->Detail.guild, lpMsg->guild, sizeof(this->Detail.guild));
    this->Detail.Class = lpMsg->Class;
    this->Detail.Level = lpMsg->Level;
    this->Detail.Reset = lpMsg->Reset;
    this->Detail.MasterReset = lpMsg->MasterReset;
    this->Detail.MasterLevel = lpMsg->MasterLevel;
    memcpy(this->Detail.CharSet, lpMsg->CharSet, sizeof(this->Detail.CharSet));
    memcpy(this->Detail.Item, lpMsg->Item, sizeof(this->Detail.Item));

    this->DetailPending = false;
    RankingBuildItems(this->Detail);
    RankingBuildPreview(this->Detail);
}

void CustomRanking::GCReqRanking(CustomRanking::PMSG_CUSTOM_RANKING_RECV* lpMsg) // OK
{
	memcpy(this->rankname, lpMsg->rankname, sizeof(this->rankname));
	memcpy(this->col1, lpMsg->col1, sizeof(this->col1));
	memcpy(this->col2, lpMsg->col2, sizeof(this->col2));
	memcpy(this->col3, lpMsg->col3, sizeof(this->col3));
	memcpy(this->col4, lpMsg->col4, sizeof(this->col4));

	this->RankEnable = 1;


	mListRanking.clear();

	this->count = lpMsg->count;

	for (int n = 0; n < lpMsg->count; n++)
	{
		CUSTOM_RANKING_DATA* lpInfo = (CUSTOM_RANKING_DATA*)(((BYTE*)lpMsg) + sizeof(PMSG_CUSTOM_RANKING_RECV) + (sizeof(CUSTOM_RANKING_DATA) * n));

		memcpy(gCustomRanking[n].Value1, lpInfo->Value1, sizeof(gCustomRanking[n].Value1));
		memcpy(gCustomRanking[n].Value2, lpInfo->Value2, sizeof(gCustomRanking[n].Value2));
		memcpy(gCustomRanking[n].Value3, lpInfo->Value3, sizeof(gCustomRanking[n].Value3));
		memcpy(gCustomRanking[n].Value4, lpInfo->Value4, sizeof(gCustomRanking[n].Value4));

	}

    if (lpMsg->count > 0)
    {
        this->SelectedRankIndex = 0;
        this->RequestDetail(this->gCustomRanking[0].Value1);
    }
}

void CustomRanking::OpenWindow()
{
	if (gProtect.m_MainInfo.MenuRanking_F3 != 1)
	{
		gInterface.Data[eRankPANEL_MAIN].Close();
		return;
	}

	if ((GetTickCount() - gInterface.Data[eRankPANEL_MAIN].EventTick) < 1500)
	{
		gInterface.Data[eRankPANEL_MAIN].OnShow = false;
		return;
	}

	gInterface.Data[eRankPANEL_MAIN].EventTick = GetTickCount();

	if (gInterface.Data[eRankPANEL_MAIN].OnShow == true)
	{
		gInterface.Data[eRankPANEL_MAIN].OnShow = false;

		return;
	}

	this->ClearCustomRanking();

	this->RankingCount = 0;

	this->SelectBarRankingNumber = 0;
    this->SelectedRankIndex = -1;
    this->DetailPending = false;
    memset(&this->Detail, 0, sizeof(this->Detail));
    RankingReleaseItems();
    gRankingPreviewReady = false;

	PMSG_CUSTOM_RANKING_COUNT_SEND pMsg1;

	pMsg1.header.set(0xF3, 0xE7, sizeof(pMsg1));

	DataSend((BYTE*)& pMsg1, pMsg1.header.size);

	PMSG_CUSTOM_RANKING_SEND pMsg;

	pMsg.header.set(0xF3, 0xE6, sizeof(pMsg));

	this->RankingType = 0;

	pMsg.type = 0;

	DataSend((BYTE*)& pMsg, pMsg.header.size);

	gInterface.Data[eRankPANEL_MAIN].OnShow = true;

}


void CustomRanking::RankNameRev(PMSG_RANK_INFO* lpMsg)
{
	this->ranknamecount = 0;
	memset(this->m_RankInfo, 0, sizeof(this->m_RankInfo));
	for (int i = 0; i < MAX_RANK; i++)
	{

		memcpy(this->m_RankInfo[i].NameRank, lpMsg->Info[i].NameRank, 32);
		if (strlen(this->m_RankInfo[i].NameRank) != 0)
		{
			this->ranknamecount++;
		}
	}
}

void CustomRanking::GCReqRankingCount(PMSG_CUSTOM_RANKING_COUNT_RECV* lpMsg) // OK
{

	this->RankingCount = (lpMsg->count > 0) ? lpMsg->count : 0;
}

int PageBank = 0;
int MaxPerPageBank = 10;

static void BPagePrevAction(LPVOID pClass)
{
	if (GetTickCount() < gInterface.Data[eRankPANEL_MAIN].EventTick + 300) return;
	gInterface.Data[eRankPANEL_MAIN].EventTick = GetTickCount();

	if (PageBank > 0)
	{
		PageBank--;
	}
}
static void BPageNextAction(LPVOID pClass)
{
	if (GetTickCount() < gInterface.Data[eRankPANEL_MAIN].EventTick + 300) return;
	gInterface.Data[eRankPANEL_MAIN].EventTick = GetTickCount();

	if (PageBank < (gCustomRanking.count / MaxPerPageBank) - 1)
	{
		PageBank++;
	}
}


bool top1RequestSent = true;
void CustomRanking::DrawRankPanelWindow()
{
    if (gProtect.m_MainInfo.MenuRanking_F3 != 1)
    {
        gInterface.Data[eRankPANEL_MAIN].Close();
        return;
    }

    if (!gInterface.Data[eRankPANEL_MAIN].OnShow)
        return;

    if (gInterface.CheckWindow(Interface::Inventory)
        || gInterface.CheckWindow(Interface::Character)
        || gInterface.CheckWindow(Interface::Warehouse)
        || gInterface.CheckWindow(Interface::Shop)
        || gInterface.CheckWindow(Interface::ChaosBox)
        || gInterface.CheckWindow(Interface::Trade)
        || gInterface.CheckWindow(Interface::Store)
        || gInterface.CheckWindow(Interface::OtherStore)
        || gInterface.CheckWindow(Interface::LuckyCoin1)
        || gInterface.CheckWindow(Interface::NPC_ChaosMix)
        || gInterface.CheckWindow(Interface::MoveList))
    {
        gInterface.Data[eRankPANEL_MAIN].OnShow = false;
        return;
    }

    RankingEnsureAssets();

    const float W = 620.0f;
    const float H = 455.0f;

    if (this->WindowX < 0.0f || this->WindowY < 0.0f)
    {
        this->WindowX = (MAX_WIN_WIDTH - W) * 0.5f;
        this->WindowY = ((MAX_WIN_HEIGHT - 51.0f) - H) * 0.5f;
        if (this->WindowX < 2.0f) this->WindowX = 2.0f;
        if (this->WindowY < 2.0f) this->WindowY = 2.0f;
    }

    float StartX = this->WindowX;
    float StartY = this->WindowY;

    const bool mouseDown = (GetKeyState(VK_LBUTTON) & 0x8000) != 0;
    const float closeX = StartX + 592.0f;
    const float closeY = StartY + 2.0f;

    // Drag the full window from the title bar.
    if (mouseDown && RankingMouseIn(StartX + 28.0f, StartY, 555.0f, 30.0f)
        && !RankingMouseIn(closeX, closeY, 26.0f, 26.0f))
    {
        if (!this->WindowDragging)
        {
            this->WindowDragging = true;
            this->WindowDragOffsetX = MouseX - (int)StartX;
            this->WindowDragOffsetY = MouseY - (int)StartY;
        }

        this->WindowX = (float)(MouseX - this->WindowDragOffsetX);
        this->WindowY = (float)(MouseY - this->WindowDragOffsetY);

        this->WindowX = max(0.0f, min(this->WindowX, MAX_WIN_WIDTH - W));
        this->WindowY = max(0.0f, min(this->WindowY, MAX_WIN_HEIGHT - H));

        StartX = this->WindowX;
        StartY = this->WindowY;
        pSetCursorFocus = true;
    }
    else if (!mouseDown)
    {
        this->WindowDragging = false;
    }

    EnableAlphaTest();
    glColor4f(1.f, 1.f, 1.f, 1.f);

    RankingDrawImage(RANK_IMG_BG, StartX, StartY, W, H);

    // Remove Hall of Fame / Rewards visually: this build is RANKING only.
    g_pBCustomMenuInfo->RenderRanking(StartX + 10.0f, StartY + 32.0f, 608.0f, 27.0f, 0x071018F0, 0, 0);
    g_pBCustomMenuInfo->RenderRanking(StartX + 12.0f, StartY + 35.0f, 306.0f, 21.0f, 0x0A5C90D0, 0, 0);
    gInterface.DrawFormat(eYellow, StartX + 12.0f, StartY + 40.0f, 306, 3, "RANKING");

    // Top plates.
    RankingDrawImage(RANK_IMG_PLATE_OWN, StartX + 2, StartY + 2, 208, 24);
    RankingDrawImage(RANK_IMG_PLATE_GS, StartX + 214, StartY + 2, 170, 24);
    RankingDrawImage(RANK_IMG_PLATE_ML, StartX + 388, StartY + 2, 170, 24);

    gInterface.DrawFormat(eYellow, StartX + 34, StartY + 9, 80, 1, "%s", CharacterAttribute->Name);
    gInterface.DrawFormat(eWhite, StartX + 108, StartY + 9, 48, 3, "%d LVL", CharacterAttribute->Level);
    gInterface.DrawFormat(eYellow, StartX + 214, StartY + 9, 170, 3, "Gear Score: --");
    gInterface.DrawFormat(eWhite, StartX + 388, StartY + 9, 170, 3, "Ranking Top");

    RankingDrawImage(RANK_IMG_CLOSE, StartX + 592, StartY + 2, 24, 24);
    if (RankingMouseIn(StartX + 592, StartY + 2, 24, 24) && mouseDown
        && GetTickCount() - gInterface.Data[eRankPANEL_MAIN].EventTick > 250)
    {
        gInterface.Data[eRankPANEL_MAIN].EventTick = GetTickCount();
        gInterface.Data[eRankPANEL_MAIN].Close();
        PlayBuffer(SOUND_CLICK01);
        DisableAlphaBlend();
        return;
    }

    if (SEASON3B::IsPress(VK_ESCAPE) == true)
    {
        gInterface.Data[eRankPANEL_MAIN].OnShow = false;
        PlayBuffer(SOUND_CLICK01);
        DisableAlphaBlend();
        return;
    }

    // Ranking category selector + table header.
    RankingDrawImage(RANK_IMG_DROP, StartX + 60, StartY + 62, 210, 26);
    RankingDrawImage(RANK_IMG_DROP_ARROW, StartX + 246, StartY + 68, 16, 14);
    gInterface.DrawFormat(eWhite, StartX + 60, StartY + 70, 210, 3,
        this->rankname[0] ? this->rankname : "Ranking");

    RankingDrawImage(RANK_IMG_HEADER, StartX + 10, StartY + 94, 310, 22);
    gInterface.DrawFormat(eYellow, StartX + 14, StartY + 101, 20, 3, "#");
    gInterface.DrawFormat(eYellow, StartX + 38, StartY + 101, 82, 3, "TITLE");
    gInterface.DrawFormat(eYellow, StartX + 120, StartY + 101, 92, 3, "PLAYER");
    gInterface.DrawFormat(eYellow, StartX + 212, StartY + 101, 54, 3, "SCORE");
    gInterface.DrawFormat(eYellow, StartX + 266, StartY + 101, 52, 3, "OTHER");

    const int totalPages = max(1, (this->count + MaxPerPageBank - 1) / MaxPerPageBank);
    if (PageBank >= totalPages) PageBank = totalPages - 1;
    if (PageBank < 0) PageBank = 0;

    int first = PageBank * MaxPerPageBank;
    int visible = min(MaxPerPageBank, max(0, this->count - first));

    for (int n = 0; n < visible; ++n)
    {
        const int i = first + n;
        const float rowX = StartX + 12.0f;
        const float rowY = StartY + 120.0f + 27.0f * n;
        const bool hover = RankingMouseIn(rowX, rowY, 306.0f, 27.0f);
        const bool selected = (i == this->SelectedRankIndex);

        if (selected)
            RankingDrawImage(RANK_IMG_ROW_SELECTED, rowX, rowY, 306, 27);
        else if (hover)
            RankingDrawImage(RANK_IMG_ROW_HOVER, rowX, rowY, 306, 27);

        int ringImage = RANK_IMG_RING_NORMAL;
        if (i == 0) ringImage = RANK_IMG_RING_GOLD;
        else if (i == 1) ringImage = RANK_IMG_RING_SILVER;
        else if (i == 2) ringImage = RANK_IMG_RING_BRONZE;
        RankingDrawImage(ringImage, rowX + 56, rowY + 2, 24, 24);

        gInterface.DrawFormat(eYellow, rowX + 2, rowY + 8, 20, 3, "%d", i + 1);
        gInterface.DrawFormat(RankingTitleColor(i), rowX + 22, rowY + 8, 82, 3, "%s", RankingTitleForPosition(i));
        gInterface.DrawFormat(eYellow, rowX + 78, rowY + 8, 128, 3, "%s", this->gCustomRanking[i].Value1);
        gInterface.DrawFormat(eYellow, rowX + 198, rowY + 8, 62, 3, "%s", this->gCustomRanking[i].Value2);
        gInterface.DrawFormat(eRed, rowX + 246, rowY + 8, 58, 3, "%s", this->gCustomRanking[i].Value4);

        if (hover && mouseDown && GetTickCount() - gInterface.Data[eRankPANEL_MAIN].EventTick > 250)
        {
            gInterface.Data[eRankPANEL_MAIN].EventTick = GetTickCount();
            this->SelectedRankIndex = i;
            this->RequestDetail(this->gCustomRanking[i].Value1);
            PlayBuffer(SOUND_CLICK01);
        }
    }

    // Pagination.
    RankingDrawImage(RANK_IMG_PAGE_FIRST, StartX + 104, StartY + 424, 16, 16);
    RankingDrawImage(RANK_IMG_PAGE_PREV, StartX + 124, StartY + 424, 16, 16);
    RankingDrawImage(RANK_IMG_PAGE_NEXT, StartX + 190, StartY + 424, 16, 16);
    RankingDrawImage(RANK_IMG_PAGE_LAST, StartX + 210, StartY + 424, 16, 16);
    gInterface.DrawFormat(eWhite, StartX + 142, StartY + 428, 46, 3, "%d / %d", PageBank + 1, totalPages);

    if (mouseDown && GetTickCount() - gInterface.Data[eRankPANEL_MAIN].EventTick > 220)
    {
        int newPage = PageBank;
        if (RankingMouseIn(StartX + 104, StartY + 424, 16, 16)) newPage = 0;
        else if (RankingMouseIn(StartX + 124, StartY + 424, 16, 16)) newPage--;
        else if (RankingMouseIn(StartX + 190, StartY + 424, 16, 16)) newPage++;
        else if (RankingMouseIn(StartX + 210, StartY + 424, 16, 16)) newPage = totalPages - 1;

        newPage = max(0, min(newPage, totalPages - 1));
        if (newPage != PageBank)
        {
            PageBank = newPage;
            gInterface.Data[eRankPANEL_MAIN].EventTick = GetTickCount();
            PlayBuffer(SOUND_CLICK01);
        }
    }

    // Right panel: selected character details.
    const float rightX = StartX + 336.0f;
    g_pBCustomMenuInfo->RenderRanking(rightX, StartY + 60, 280, 360, 0x081018C8, 0, 0);

    if (!this->Detail.result)
    {
        gInterface.DrawFormat(eGray100, rightX + 10, StartY + 210, 260, 3,
            this->DetailPending ? "Loading character..." : "Select a player");
    }
    else
    {
        gInterface.DrawFormat(eYellow, rightX + 8, StartY + 38, 264, 3, "%s", this->Detail.name);
        gInterface.DrawFormat(eWhite, rightX + 8, StartY + 50, 264, 3,
            "LVL %u   Reset %u   Master %u", this->Detail.Level, this->Detail.Reset, this->Detail.MasterLevel);

        const RankingSlotRect slots[12] =
        {
            {8, 346, 58, 40, 40},   // helper/pet
            {2, 422, 58, 40, 40},   // helm
            {7, 494, 54, 48, 44},   // wings
            {0, 346,104, 40, 46},   // weapon right
            {9, 392,104, 24, 24},   // pendant
            {3, 422,104, 40, 46},   // armor
            {10,468,104, 24, 24},   // ring 1
            {1, 498,104, 40, 46},   // weapon left
            {5, 346,156, 40, 40},   // gloves
            {11,392,134, 24, 24},   // ring 2
            {4, 422,156, 40, 40},   // pants
            {6, 498,156, 40, 40},   // boots
        };

        ITEM* hoverItem = nullptr;
        float hoverX = 0.0f, hoverY = 0.0f;

        for (int s = 0; s < 12; ++s)
        {
            const float sx = StartX + slots[s].x;
            const float sy = StartY + slots[s].y;
            const float sw = slots[s].w;
            const float sh = slots[s].h;

            RankingDrawImage(RANK_IMG_SLOT, sx, sy, sw, sh);

            ITEM* item = gRankingDetailItems[slots[s].slot];
            if (item != nullptr)
            {
                glColor4f(1.f, 1.f, 1.f, 1.f);
                g_pNewUISystem->RenderItem3DFree(sx + 2.0f, sy + 2.0f, sw - 4.0f, sh - 4.0f,
                    item->Type, item->Level, item->Option1, item->ExtOption, false, 0.86f);
            }

            if (RankingMouseIn(sx, sy, sw, sh))
            {
                RankingDrawImage(RANK_IMG_SLOT_HOVER, sx, sy, sw, sh);
                if (item != nullptr)
                {
                    hoverItem = item;
                    hoverX = sx;
                    hoverY = sy;
                }
            }
        }

        if (this->Detail.guild[0] != 0)
        {
            RankingDrawImage(RANK_IMG_GUILD_RIBBON, StartX + 386, StartY + 200, 150, 24);
            RankingDrawImage(RANK_IMG_GUILD_ICON, StartX + 372, StartY + 204, 16, 14);
            gInterface.DrawFormat(eWhite, StartX + 386, StartY + 208, 150, 3, "%s", this->Detail.guild);
        }
        else
        {
            gInterface.DrawFormat(eGray100, StartX + 386, StartY + 208, 150, 3, "No guild");
        }

        RankingDrawImage(RANK_IMG_PEDESTAL, StartX + 388, StartY + 340, 144, 64);
        RankingRenderCharacterPreview(StartX + 366, StartY + 224, 188, 184);

        gInterface.DrawFormat(this->Detail.online ? eExcellent : eGray100,
            StartX + 386, StartY + 408, 150, 3,
            this->Detail.online ? "Online" : "Offline");

        if (hoverItem != nullptr)
        {
            // Full native MU tooltip: level/excellent/ancient/harmony/sockets.
            RenderItemInfo((int)(hoverX + 18.0f), (int)(hoverY + 18.0f), hoverItem, false);
        }

        // Fresh request while the panel remains open: live gear changes appear
        // without closing/reopening the ranking.
        if (this->SelectedRankIndex >= 0 && this->SelectedRankIndex < this->count)
        {
            const DWORD now = GetTickCount();
            if ((!this->DetailPending && now - this->DetailRequestTick > 2500)
                || (this->DetailPending && now - this->DetailRequestTick > 6000))
            {
                this->RequestDetail(this->gCustomRanking[this->SelectedRankIndex].Value1);
            }
        }
    }

    DisableAlphaBlend();
}
