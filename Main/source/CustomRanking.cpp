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
#include "UIWindows.h"
#include "wsclientinline.h"
#include "CharacterManager.h"
#include "NewUIMyInventory.h"
#include "NewUIItemMng.h"
#include "ZzzInventory.h"
#include "ZzzCharacter.h"
#include "ZzzInfomation.h"
#include "ZzzOpenglUtil.h"
#include "ZzzTexture.h"
#include "ZzzInterface.h"
#include <new>
#include "ZzzAI.h"
#include "GOBoid.h"
float ConvertX(float x);
float ConvertY(float y);
#include "ZzzLodTerrain.h"
#include "ZzzBMD.h"
#include "SummonSystem.h"
#include "Graphics/OGL330/OGL330Context.h"

extern int CachTexture, AlphaBlendType, OpenglWindowX, OpenglWindowY;
extern int ScreenCenterX, ScreenCenterY, ScreenCenterYFlip;
extern bool AlphaTestEnable;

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
        RANK_IMG_PAGE_FIRST_HOVER,
        RANK_IMG_PAGE_PREV_HOVER,
        RANK_IMG_PAGE_NEXT_HOVER,
        RANK_IMG_PAGE_LAST_HOVER,
        RANK_IMG_COUNT,
    };

    bool gRankingAssetsLoaded = false;
    bool gRankingAssetLoaded[RANK_IMG_COUNT - RANK_IMG_BG] = {};

    // Isolated value snapshots. Do not keep Ranking items registered in
    // the global CNewUIItemMng used by the normal inventory.
    ITEM* gRankingDetailItems[CustomRanking::RANKING_EQUIP_SLOTS] = {};
    ITEM gRankingItemStorage[CustomRanking::RANKING_EQUIP_SLOTS] = {};

    // IMPORTANT: use Pegasus' native photo viewer instead of owning a raw
    // CHARACTER/OBJECT preview. CUIPhotoViewer already handles character
    // lifetime, equipment, helper, animation, viewport and mouse rotation.
    CUIPhotoViewer* gRankingPhotoViewer = nullptr;
    bool gRankingPreviewReady = false;

    bool gRankingDetailDirty = false;
    char gRankingRequestedName[11] = {};

    int RankingAssetIndex(int id)
    {
        const int index = id - RANK_IMG_BG;
        return (index >= 0 && index < (RANK_IMG_COUNT - RANK_IMG_BG)) ? index : -1;
    }

    bool RankingHasAsset(int id)
    {
        const int index = RankingAssetIndex(id);
        return index >= 0 && gRankingAssetLoaded[index];
    }

    bool RankingLoadAsset(int id, const char* path)
    {
        const bool loaded = LoadBitmap(path, id, GL_LINEAR, GL_CLAMP_TO_EDGE, false);

        const int index = RankingAssetIndex(id);
        if (index >= 0)
            gRankingAssetLoaded[index] = loaded;

        if (!loaded)
            OGL330_Log("Ranking asset FAILED id=%d path=%s", id, path);

        return loaded;
    }

    void RankingEnsureAssets()
    {
        if (gRankingAssetsLoaded)
            return;

        gRankingAssetsLoaded = true;
        memset(gRankingAssetLoaded, 0, sizeof(gRankingAssetLoaded));

        RankingLoadAsset(RANK_IMG_BG,
            "Custom\\Interface\\UI_4\\UIPACK_DPI\\MainBG_QuestSystem.tga");

        RankingLoadAsset(RANK_IMG_PLATE_OWN,
            "Custom\\Interface\\UI_4\\inner_border.tga");
        RankingLoadAsset(RANK_IMG_PLATE_GS,
            "Custom\\Interface\\UI_4\\inner_border.tga");
        RankingLoadAsset(RANK_IMG_PLATE_ML,
            "Custom\\Interface\\UI_4\\inner_border.tga");

        RankingLoadAsset(RANK_IMG_DROP,
            "Custom\\Interface\\UI_4\\inner_border.tga");
        RankingLoadAsset(RANK_IMG_DROP_ARROW,
            "Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I60.tga");

        RankingLoadAsset(RANK_IMG_HEADER,
            "Custom\\Interface\\UI_4\\inner_border.tga");
        RankingLoadAsset(RANK_IMG_ROW_HOVER,
            "Custom\\Interface\\UI_4\\UIPACK_DPI\\Button.tga");

        RankingLoadAsset(RANK_IMG_BOTTOM,
            "Custom\\Interface\\UI_4\\inner_border.tga");
        RankingLoadAsset(RANK_IMG_PEDESTAL,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I36.tga");
        RankingLoadAsset(RANK_IMG_GUILD_ICON,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I11.tga");

        RankingLoadAsset(RANK_IMG_ROW_SELECTED,
            "Custom\\Interface\\UI_4\\UIPACK_DPI\\Button_01.tga");
        RankingLoadAsset(RANK_IMG_GUILD_RIBBON,
            "Custom\\Interface\\UI_4\\inner_border.tga");
        RankingLoadAsset(RANK_IMG_SLOT,
            "Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I113.tga");
        RankingLoadAsset(RANK_IMG_SLOT_HOVER,
            "Interface\\Pegasus\\Pegasus_Main\\TournamentMain_I15.tga");

        RankingLoadAsset(RANK_IMG_RING_GOLD,
            "Interface\\Pegasus\\Pegasus_Character\\TournamentCharacter_I10.tga");
        RankingLoadAsset(RANK_IMG_RING_SILVER,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I3.tga");
        RankingLoadAsset(RANK_IMG_RING_BRONZE,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I4.tga");
        RankingLoadAsset(RANK_IMG_RING_NORMAL,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I5.tga");

        RankingLoadAsset(RANK_IMG_PAGE_FIRST,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I12.tga");
        RankingLoadAsset(RANK_IMG_PAGE_PREV,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I13.tga");
        RankingLoadAsset(RANK_IMG_PAGE_NEXT,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I18.tga");
        RankingLoadAsset(RANK_IMG_PAGE_LAST,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I19.tga");

        RankingLoadAsset(RANK_IMG_PAGE_FIRST_HOVER,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I14.tga");
        RankingLoadAsset(RANK_IMG_PAGE_PREV_HOVER,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I14.tga");
        RankingLoadAsset(RANK_IMG_PAGE_NEXT_HOVER,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I20.tga");
        RankingLoadAsset(RANK_IMG_PAGE_LAST_HOVER,
            "Interface\\Pegasus\\Pegasus_Rankings\\TournamentRanking_I20.tga");

        RankingLoadAsset(RANK_IMG_CLOSE,
            "Custom\\Interface\\UI_4\\UIPACK_DPI\\CloseX_01.tga");

        int loadedCount = 0;
        const int totalCount = RANK_IMG_COUNT - RANK_IMG_BG;

        for (int i = 0; i < totalCount; ++i)
        {
            if (gRankingAssetLoaded[i])
                ++loadedCount;
        }

        OGL330_Log("Ranking NCEm assets loaded: %d/%d. Missing assets use individual fallback.",
            loadedCount, totalCount);
    }

    // Save both actual GL state and the software caches used by Pegasus wrappers.
    struct RankingRenderState {
        GLint matrixMode, program, activeTexture;
        GLfloat projection[16], modelview[16];
        int cache=CachTexture, blend=AlphaBlendType;
        bool texture=TextureEnable, depth=DepthTestEnable, mask=DepthMaskEnable,
            cull=CullFaceEnable, alpha=AlphaTestEnable, fog=FogEnable, top=CameraTopViewEnable;
        int ox=OpenglWindowX, oy=OpenglWindowY, ow=OpenglWindowWidth, oh=OpenglWindowHeight;
        int cx=ScreenCenterX, cy=ScreenCenterY, cyf=ScreenCenterYFlip;
        float px=PerspectiveX, py=PerspectiveY, fov=CameraFOV;
        float camera[3][4]; vec3_t position, angle, mouse;
        RankingRenderState() {
            memcpy(camera,CameraMatrix,sizeof(camera));VectorCopy(CameraPosition,position);
            VectorCopy(CameraAngle,angle);VectorCopy(MousePosition,mouse);
            glGetIntegerv(GL_MATRIX_MODE,&matrixMode);glGetIntegerv(GL_CURRENT_PROGRAM,&program);
            glGetIntegerv(GL_ACTIVE_TEXTURE,&activeTexture);glPushAttrib(GL_ALL_ATTRIB_BITS);
            glUseProgram(0);glActiveTexture(GL_TEXTURE0);
            glGetFloatv(GL_PROJECTION_MATRIX,projection);glGetFloatv(GL_MODELVIEW_MATRIX,modelview);
        }
        ~RankingRenderState() {
            glMatrixMode(GL_MODELVIEW);glLoadMatrixf(modelview);glMatrixMode(GL_PROJECTION);glLoadMatrixf(projection);
            glPopAttrib();glUseProgram(program);glActiveTexture(activeTexture);glMatrixMode(matrixMode);
            CachTexture=cache;AlphaBlendType=blend;TextureEnable=texture;DepthTestEnable=depth;
            DepthMaskEnable=mask;CullFaceEnable=cull;AlphaTestEnable=alpha;FogEnable=fog;CameraTopViewEnable=top;
            OpenglWindowX=ox;OpenglWindowY=oy;OpenglWindowWidth=ow;OpenglWindowHeight=oh;
            ScreenCenterX=cx;ScreenCenterY=cy;ScreenCenterYFlip=cyf;PerspectiveX=px;PerspectiveY=py;CameraFOV=fov;
            memcpy(CameraMatrix,camera,sizeof(camera));VectorCopy(position,CameraPosition);
            VectorCopy(angle,CameraAngle);VectorCopy(mouse,MousePosition);
        }
    };
    void RankingClip(float x,float y,float w,float h) {
        glEnable(GL_SCISSOR_TEST);
        glScissor((int)ConvertX(x),(int)(WindowHeight-ConvertY(y+h)),(int)ConvertX(w),(int)ConvertY(h));
    }
    void RankingPanel(float x,float y,float w,float h,float r=.10f,float g=.11f,float b=.13f) {
        EnableAlphaTest(false);glColor4f(.42f,.34f,.18f,1.f);RenderColor(x,y,w,h);EndRenderColor();
        EnableAlphaTest(false);glColor4f(r,g,b,.97f);RenderColor(x+1,y+1,w-2,h-2);EndRenderColor();
        EnableAlphaTest(false);glColor4f(1.f,1.f,1.f,1.f);
    }
    void RankingReleasePreview()
    {
        // Do NOT manually DeleteCharacter/DeleteCloth here.
        // That was the remaining heap-corruption risk: DeleteCharacter already
        // performs character/cloth cleanup and the old code then deleted wing
        // cloth a second time.
        //
        // CUIPhotoViewer owns the preview CHARACTER and its destructor performs
        // the native cleanup exactly once.
        if (gRankingPhotoViewer != nullptr)
        {
            delete gRankingPhotoViewer;
            gRankingPhotoViewer = nullptr;
        }

        gRankingPreviewReady = false;
    }
    void RankingReleaseItems()
    {
        for (int i = 0; i < CustomRanking::RANKING_EQUIP_SLOTS; ++i)
        {
            gRankingDetailItems[i] = nullptr;
            memset(&gRankingItemStorage[i], 0, sizeof(ITEM));
            gRankingItemStorage[i].Type = -1;
            gRankingItemStorage[i].Number = -1;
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

            const int rawType = ConvertItemType(packet);

            if (rawType == 0x1FFF || rawType < 0 || rawType >= MAX_ITEM)
                continue;

            if (ItemAttribute[rawType].Width == 0 ||
                ItemAttribute[rawType].Height == 0)
                continue;

            ITEM* decoded = g_pNewItemMng->CreateItem(packet);

            if (decoded == nullptr)
                continue;

            if (decoded->Type < 0 || decoded->Type >= MAX_ITEM ||
                ItemAttribute[decoded->Type].Width == 0 ||
                ItemAttribute[decoded->Type].Height == 0)
            {
                g_pNewItemMng->DeleteItem(decoded);
                continue;
            }

            // Mirror CNewUIMyInventory::EquipItem exactly:
            // metadata -> copy by value -> delete temporary manager item.
            decoded->lineal_pos = static_cast<BYTE>(i);
            decoded->ex_src_type = ITEM_EX_SRC_EQUIPMENT;
            decoded->bySelectedSlotIndex = static_cast<BYTE>(i);
            decoded->Number = 1;

            gRankingItemStorage[i] = *decoded;
            g_pNewItemMng->DeleteItem(decoded);

            gRankingDetailItems[i] = &gRankingItemStorage[i];
        }
    }

    void RankingBuildPreview(const CustomRanking::RANKING_DETAIL_DATA& detail)
    {
        gRankingPreviewReady=false;

        if (!detail.result || Hero == nullptr)
            return;

        CUIPhotoViewer* viewer = gRankingPhotoViewer;
        const bool first = viewer == nullptr;
        if(first) viewer = new (std::nothrow) CUIPhotoViewer();

        if (viewer == nullptr)
            return;

        if(first) viewer->Init(0);
        viewer->SetOption(UIPHOTOVIEWER_CANCONTROL);

        // Detail.Class is the same server/protocol class byte used by normal
        // character packets.
        viewer->SetClass(
            gCharacterManager.ChangeServerClassTypeToClientClassType(detail.Class));

        viewer->ClearItem();

        // Ranking CharSet is [Class][17 equipment bytes].
        // ChangeCharacterExt / CUIPhotoViewer expects ONLY the 17 equipment
        // bytes, therefore the +1 is mandatory.
        viewer->SetEquipmentPacket(
            const_cast<BYTE*>(&detail.CharSet[1]));

        viewer->SetID(detail.name);
        viewer->SetAnimation(AT_STAND1);
        viewer->SetAngle(90.0f);
        viewer->SetZoom(0.84f);

        gRankingPhotoViewer = viewer;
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

    void RankingGetAssetUV(int id, float& uWidth, float& vHeight)
    {
        // OZT is uploaded into a power-of-two GL texture by the legacy loader.
        // Sample only the real image area.
        uWidth = 1.0f;
        vHeight = 1.0f;

        switch (id)
        {
        // UI_4 / NCEm visual shell
        case RANK_IMG_BG:
            uWidth = 860.0f / 1024.0f;
            vHeight = 830.0f / 1024.0f;
            break;

        case RANK_IMG_PLATE_OWN:
        case RANK_IMG_PLATE_GS:
        case RANK_IMG_PLATE_ML:
        case RANK_IMG_DROP:
        case RANK_IMG_HEADER:
        case RANK_IMG_BOTTOM:
        case RANK_IMG_GUILD_RIBBON:
            uWidth = 118.0f / 128.0f;
            vHeight = 54.0f / 64.0f;
            break;

        case RANK_IMG_ROW_HOVER:
        case RANK_IMG_ROW_SELECTED:
            uWidth = 121.0f / 128.0f;
            vHeight = 59.0f / 64.0f;
            break;

        case RANK_IMG_CLOSE:
            uWidth = 67.0f / 128.0f;
            vHeight = 62.0f / 64.0f;
            break;

        // Pegasus ranking details
        case RANK_IMG_DROP_ARROW:
            uWidth = 40.0f / 64.0f;
            vHeight = 36.0f / 64.0f;
            break;
        case RANK_IMG_PEDESTAL:
            uWidth = 600.0f / 1024.0f;
            vHeight = 400.0f / 512.0f;
            break;
        case RANK_IMG_SLOT:
            uWidth = 68.0f / 128.0f;
            vHeight = 68.0f / 128.0f;
            break;
        case RANK_IMG_SLOT_HOVER:
            uWidth = 52.0f / 64.0f;
            vHeight = 52.0f / 64.0f;
            break;
        case RANK_IMG_RING_GOLD:
            uWidth = 359.0f / 512.0f;
            vHeight = 263.0f / 512.0f;
            break;
        case RANK_IMG_RING_SILVER:
            uWidth = 337.0f / 512.0f;
            vHeight = 263.0f / 512.0f;
            break;
        case RANK_IMG_RING_BRONZE:
        case RANK_IMG_RING_NORMAL:
            uWidth = 243.0f / 256.0f;
            vHeight = 263.0f / 512.0f;
            break;
        case RANK_IMG_GUILD_ICON:
            uWidth = 20.0f / 32.0f;
            vHeight = 1.0f;
            break;
        case RANK_IMG_PAGE_FIRST:
        case RANK_IMG_PAGE_PREV:
        case RANK_IMG_PAGE_NEXT:
        case RANK_IMG_PAGE_LAST:
        case RANK_IMG_PAGE_FIRST_HOVER:
        case RANK_IMG_PAGE_PREV_HOVER:
        case RANK_IMG_PAGE_NEXT_HOVER:
        case RANK_IMG_PAGE_LAST_HOVER:
            uWidth = 28.0f / 32.0f;
            vHeight = 28.0f / 32.0f;
            break;
        default:
            break;
        }
    }

    void RankingDrawImage(int id, float x, float y, float w, float h)
    {
        if (RankingHasAsset(id))
        {
            float uWidth = 1.0f;
            float vHeight = 1.0f;
            RankingGetAssetUV(id, uWidth, vHeight);

            EnableAlphaTest();
            glColor4f(1.f, 1.f, 1.f, 1.f);
            RenderBitmap(id, x, y, w, h, 0.f, 0.f, uWidth, vHeight, true, true, 0.f);
            return;
        }

        // Fail-safe if the user forgot the OZT assets. Keep the ranking usable
        // instead of crashing or drawing invalid texture IDs.
        RankingPanel(x, y, w, h,
            id == RANK_IMG_ROW_SELECTED ? .20f : .08f,
            id == RANK_IMG_ROW_SELECTED ? .18f : .09f,
            .10f);

        const char* label = nullptr;
        if (id == RANK_IMG_CLOSE) label = "X";
        if (id == RANK_IMG_PAGE_FIRST || id == RANK_IMG_PAGE_FIRST_HOVER) label = "|<";
        if (id == RANK_IMG_PAGE_PREV || id == RANK_IMG_PAGE_PREV_HOVER) label = "<";
        if (id == RANK_IMG_PAGE_NEXT || id == RANK_IMG_PAGE_NEXT_HOVER) label = ">";
        if (id == RANK_IMG_PAGE_LAST || id == RANK_IMG_PAGE_LAST_HOVER) label = ">|";
        if (id == RANK_IMG_DROP_ARROW) label = ">";

        if (label)
            gInterface.DrawFormat(eYellow, x, y + (h - 10) * .5f, w, 3, "%s", label);
    }

    struct RankingSlotRect
    {
        int slot;
        float x;
        float y;
        float w;
        float h;
    };

    bool RankingCanShowTooltip(const ITEM* item)
    {
        if (item == nullptr)
            return false;

        if (item->Type < 0 || item->Type >= MAX_ITEM)
            return false;

        const ITEM_ATTRIBUTE* attr = &ItemAttribute[item->Type];

        if (attr->Width <= 0 || attr->Height <= 0)
            return false;

        if (item->bySelectedSlotIndex >= MAX_EQUIPMENT)
            return false;

        return true;
    }

    void RankingRenderCharacterPreview(float x, float y, float w, float h)
    {
        if (!gRankingPreviewReady || gRankingPhotoViewer == nullptr)
            return;

        // Use CUIPhotoViewer exactly like Pegasus' native mail/photo windows.
        // Do not wrap it in RankingRenderState: that wrapper restored the
        // renderer software caches independently from the real texture binding
        // and could leave the character preview using the wrong texture/light.
        gRankingPhotoViewer->SetPosition((int)x, (int)y);
        gRankingPhotoViewer->SetSize((int)w, (int)h);
        gRankingPhotoViewer->DoMouseAction();

        CachTexture = -1;
        gRankingPhotoViewer->Render();
        CachTexture = -1;
    }

    void RankingRenderItem(float x,float y,float w,float h,ITEM* item) {
        RankingRenderState state;
        RankingClip(x,y,w,h);
        glMatrixMode(GL_PROJECTION);glLoadIdentity();glViewport2(0,0,WindowWidth,WindowHeight);
        gluPerspective2(m_Resolution>=3?1.30f:1.f,(float)WindowWidth/WindowHeight,RENDER_ITEMVIEW_NEAR,RENDER_ITEMVIEW_FAR);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();GetOpenGLMatrix(CameraMatrix);
        EnableDepthTest();EnableDepthMask();glClear(GL_DEPTH_BUFFER_BIT);glDisable(GL_FOG);
        glColor4f(1.f,1.f,1.f,1.f);
        RenderItem3D(x+1,y,w-2,h-2,item->Type,item->Level,item->Option1,item->ExtOption,false);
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

    strncpy_s(gRankingRequestedName,name,_TRUNCATE);
    PMSG_RANKING_DETAIL_REQ pMsg = {};
    pMsg.header.set(0xF3, 0xE8, sizeof(pMsg));
    strncpy_s(pMsg.name, name, _TRUNCATE);
    DataSend((BYTE*)&pMsg, pMsg.header.size);

    this->DetailRequestTick = GetTickCount();
    this->DetailPending = true;
}

void CustomRanking::GCRecvDetail(PMSG_RANKING_DETAIL_RECV* lpMsg, int size)
{
    if (!lpMsg || size != sizeof(*lpMsg) || MAKE_NUMBERW(lpMsg->header.size[0],lpMsg->header.size[1]) != size
        || !gInterface.Data[eRankPANEL_MAIN].OnShow || lpMsg->name[10]!=0 || lpMsg->guild[10]!=0
        || strncmp(lpMsg->name,gRankingRequestedName,11)!=0 || lpMsg->result>1 || lpMsg->online>1
        || (lpMsg->result && (lpMsg->Class>>5)>6)) return;
    const bool changed=this->Detail.result!=lpMsg->result || this->Detail.Class!=lpMsg->Class
        || strcmp(this->Detail.name,lpMsg->name)!=0 || memcmp(this->Detail.Item,lpMsg->Item,sizeof(this->Detail.Item))!=0;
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
    gRankingDetailDirty = gRankingDetailDirty || changed;
}

void CustomRanking::GCReqRanking(CustomRanking::PMSG_CUSTOM_RANKING_RECV* lpMsg, int size) // OK
{
    if(!lpMsg || size<sizeof(*lpMsg) || lpMsg->count<0 || lpMsg->count>MAX_RANK
        || MAKE_NUMBERW(lpMsg->h.size[0],lpMsg->h.size[1])!=size
        || lpMsg->count>(size-sizeof(*lpMsg))/sizeof(CUSTOM_RANKING_DATA))return;
	memcpy(this->rankname, lpMsg->rankname, sizeof(this->rankname));
	memcpy(this->col1, lpMsg->col1, sizeof(this->col1));
	memcpy(this->col2, lpMsg->col2, sizeof(this->col2));
	memcpy(this->col3, lpMsg->col3, sizeof(this->col3));
	memcpy(this->col4, lpMsg->col4, sizeof(this->col4));

    this->rankname[sizeof(this->rankname)-1]=0;
    this->col1[19]=this->col2[19]=this->col3[19]=this->col4[19]=0;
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
        gCustomRanking[n].Value1[19]=0;gCustomRanking[n].Value2[29]=0;gCustomRanking[n].Value3[29]=0;gCustomRanking[n].Value4[29]=0;

	}

    if (lpMsg->count > 0)
    {
        this->SelectedRankIndex = 0;
        this->RequestDetail(this->gCustomRanking[0].Value1);
    }
}

bool CustomRanking::IsOpen() const
{
    return gInterface.Data[eRankPANEL_MAIN].OnShow;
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
    RankingReleasePreview();
    gRankingDetailDirty=false;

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

	this->RankingCount = max(0,min(lpMsg->count,MAX_RANK));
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


static_assert(sizeof(CustomRanking::PMSG_RANKING_DETAIL_RECV)==208,"Ranking detail wire ABI");
static_assert(offsetof(CustomRanking::PMSG_RANKING_DETAIL_RECV,Item)==62,"Ranking item wire offset");
static_assert(sizeof(CustomRanking::PMSG_CUSTOM_RANKING_RECV)==156,"Ranking list wire ABI");
bool top1RequestSent = true;
void CustomRanking::DrawRankPanelWindow()
{
    if (gProtect.m_MainInfo.MenuRanking_F3 != 1)
    {
        gInterface.Data[eRankPANEL_MAIN].Close();
        return;
    }

    if (!gInterface.Data[eRankPANEL_MAIN].OnShow) {RankingReleasePreview();RankingReleaseItems();return;}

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

    RankingRenderState panelState;
    RankingEnsureAssets();
    if(gRankingDetailDirty){RankingBuildItems(this->Detail);RankingBuildPreview(this->Detail);gRankingDetailDirty=false;
        OGL330_Log("Ranking detail ready name=%s online=%u class=%u packet=%u",Detail.name,Detail.online,Detail.Class,(unsigned)sizeof(PMSG_RANKING_DETAIL_RECV));}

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
    if (RankingMouseIn(StartX, StartY, W, H) || WindowDragging) MouseOnWindow = true;

    const bool mouseDown = (GetKeyState(VK_LBUTTON) & 0x8000) != 0;
    const float closeX = StartX + 590.0f;
    const float closeY = StartY + 7.0f;

    // Drag the full window from the title bar.
    if (mouseDown && (this->WindowDragging || RankingMouseIn(StartX + 28.0f, StartY, 555.0f, 30.0f))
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
        MouseOnWindow = true;
    }
    else if (!mouseDown)
    {
        this->WindowDragging = false;
    }

    EnableAlphaTest();
    glColor4f(1.f, 1.f, 1.f, 1.f);

    RankingDrawImage(RANK_IMG_BG, StartX, StartY, W, H);

    // NCEm-style silver/blue shell. The supplied UI_4 background matches the
    // dark ornate frame from the reference screenshots much more closely than
    // the amber TournamentMain_I160 skin.
    gInterface.DrawFormat(eYellow, StartX + 180.0f, StartY + 11.0f, 260, 3, "Ranking Top");

    // Player summary plates.
    RankingDrawImage(RANK_IMG_PLATE_OWN, StartX + 14, StartY + 38, 200, 28);
    RankingDrawImage(RANK_IMG_PLATE_GS,  StartX + 218, StartY + 38, 160, 28);
    RankingDrawImage(RANK_IMG_PLATE_ML,  StartX + 382, StartY + 38, 174, 28);

    gInterface.DrawFormat(eYellow, StartX + 24, StartY + 47, 90, 1, "%s", CharacterAttribute->Name);
    gInterface.DrawFormat(eWhite,  StartX + 112, StartY + 47, 92, 3, "%d LVL", CharacterAttribute->Level);
    gInterface.DrawFormat(eYellow, StartX + 218, StartY + 47, 160, 3, "Gear Score: --");
    gInterface.DrawFormat(eWhite,  StartX + 382, StartY + 47, 174, 3, "Master LVL: --");

    // Only the Ranking tab is kept, as requested.
    RankingDrawImage(RANK_IMG_ROW_SELECTED, StartX + 14, StartY + 74, 306, 28);
    gInterface.DrawFormat(eYellow, StartX + 14, StartY + 83, 306, 3, "RANKING");

    // Main list / detail frames.
    RankingDrawImage(RANK_IMG_HEADER, StartX + 10, StartY + 106, 314, 306);
    RankingDrawImage(RANK_IMG_HEADER, StartX + 332, StartY + 74, 278, 338);

    RankingDrawImage(RANK_IMG_CLOSE, StartX + 590, StartY + 7, 24, 24);
    if (RankingMouseIn(StartX + 590, StartY + 7, 24, 24) && mouseDown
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
    RankingDrawImage(RANK_IMG_DROP, StartX + 42, StartY + 112, 250, 28);
    RankingDrawImage(RANK_IMG_DROP_ARROW, StartX + 270, StartY + 119, 16, 14);
    gInterface.DrawFormat(eWhite, StartX + 42, StartY + 121, 250, 3,
        this->rankname[0] ? this->rankname : "Ranking");

    RankingDrawImage(RANK_IMG_HEADER, StartX + 18, StartY + 145, 298, 22);
    gInterface.DrawFormat(eYellow, StartX + 22, StartY + 152, 20, 3, "#");
    gInterface.DrawFormat(eYellow, StartX + 46, StartY + 152, 80, 3, "TITLE");
    gInterface.DrawFormat(eYellow, StartX + 126, StartY + 152, 88, 3, "PLAYER");
    gInterface.DrawFormat(eYellow, StartX + 214, StartY + 152, 50, 3, "SCORE");
    gInterface.DrawFormat(eYellow, StartX + 264, StartY + 152, 50, 3, "OTHER");

    const int totalPages = max(1, (this->count + MaxPerPageBank - 1) / MaxPerPageBank);
    if (PageBank >= totalPages) PageBank = totalPages - 1;
    if (PageBank < 0) PageBank = 0;

    int first = PageBank * MaxPerPageBank;
    int visible = min(MaxPerPageBank, max(0, this->count - first));

    for (int n = 0; n < visible; ++n)
    {
        const int i = first + n;
        const float rowX = StartX + 18.0f;
        const float rowY = StartY + 170.0f + 23.0f * n;
        const bool hover = RankingMouseIn(rowX, rowY, 298.0f, 23.0f);
        const bool selected = (i == this->SelectedRankIndex);

        if (selected)
            RankingDrawImage(RANK_IMG_ROW_SELECTED, rowX, rowY, 298, 23);
        else if (hover)
            RankingDrawImage(RANK_IMG_ROW_HOVER, rowX, rowY, 298, 23);

        int ringImage = RANK_IMG_RING_NORMAL;
        if (i == 0) ringImage = RANK_IMG_RING_GOLD;
        else if (i == 1) ringImage = RANK_IMG_RING_SILVER;
        else if (i == 2) ringImage = RANK_IMG_RING_BRONZE;
        RankingDrawImage(ringImage, rowX + 56, rowY + 1, 21, 21);

        gInterface.DrawFormat(eYellow, rowX + 2, rowY + 6, 20, 3, "%d", i + 1);
        gInterface.DrawFormat(RankingTitleColor(i), rowX + 22, rowY + 6, 82, 3, "%s", RankingTitleForPosition(i));
        gInterface.DrawFormat(eYellow, rowX + 78, rowY + 6, 128, 3, "%s", this->gCustomRanking[i].Value1);
        gInterface.DrawFormat(eYellow, rowX + 198, rowY + 6, 62, 3, "%s", this->gCustomRanking[i].Value2);
        gInterface.DrawFormat(eRed, rowX + 246, rowY + 6, 58, 3, "%s", this->gCustomRanking[i].Value4);

        if (hover && mouseDown && GetTickCount() - gInterface.Data[eRankPANEL_MAIN].EventTick > 250)
        {
            gInterface.Data[eRankPANEL_MAIN].EventTick = GetTickCount();
            this->SelectedRankIndex = i;
            this->RequestDetail(this->gCustomRanking[i].Value1);
            PlayBuffer(SOUND_CLICK01);
        }
    }

    // Pagination with the real NCEm hover art.
    RankingDrawImage(RankingMouseIn(StartX + 102, StartY + 421, 16, 16) ? RANK_IMG_PAGE_FIRST_HOVER : RANK_IMG_PAGE_FIRST,
        StartX + 102, StartY + 421, 16, 16);
    RankingDrawImage(RankingMouseIn(StartX + 124, StartY + 421, 16, 16) ? RANK_IMG_PAGE_PREV_HOVER : RANK_IMG_PAGE_PREV,
        StartX + 124, StartY + 421, 16, 16);
    RankingDrawImage(RankingMouseIn(StartX + 188, StartY + 421, 16, 16) ? RANK_IMG_PAGE_NEXT_HOVER : RANK_IMG_PAGE_NEXT,
        StartX + 188, StartY + 421, 16, 16);
    RankingDrawImage(RankingMouseIn(StartX + 210, StartY + 421, 16, 16) ? RANK_IMG_PAGE_LAST_HOVER : RANK_IMG_PAGE_LAST,
        StartX + 210, StartY + 421, 16, 16);
    gInterface.DrawFormat(eWhite, StartX + 143, StartY + 425, 46, 3, "%d / %d", PageBank + 1, totalPages);

    if (mouseDown && GetTickCount() - gInterface.Data[eRankPANEL_MAIN].EventTick > 220)
    {
        int newPage = PageBank;
        if (RankingMouseIn(StartX + 102, StartY + 421, 16, 16)) newPage = 0;
        else if (RankingMouseIn(StartX + 124, StartY + 421, 16, 16)) newPage--;
        else if (RankingMouseIn(StartX + 188, StartY + 421, 16, 16)) newPage++;
        else if (RankingMouseIn(StartX + 210, StartY + 421, 16, 16)) newPage = totalPages - 1;

        newPage = max(0, min(newPage, totalPages - 1));
        if (newPage != PageBank)
        {
            PageBank = newPage;
            gInterface.Data[eRankPANEL_MAIN].EventTick = GetTickCount();
            PlayBuffer(SOUND_CLICK01);
        }
    }

    // Right profile panel.
    const float rightX = StartX + 336.0f;

    if (!this->Detail.result)
    {
        gInterface.DrawFormat(eGray100, rightX + 10, StartY + 220, 260, 3,
            this->DetailPending ? "Loading character..." : "Select a player");
    }
    else
    {
        gInterface.DrawFormat(eYellow, rightX + 8, StartY + 84, 264, 3, "%s", this->Detail.name);
        gInterface.DrawFormat(eWhite, rightX + 8, StartY + 96, 264, 3,
            "LVL %u   Reset %u   Master %u", this->Detail.Level, this->Detail.Reset, this->Detail.MasterLevel);

        const RankingSlotRect slots[12] =
        {
            {8, 346,112, 40, 40},   // helper/pet
            {2, 422,112, 40, 40},   // helm
            {7, 494,108, 48, 44},   // wings
            {0, 346,158, 40, 46},   // weapon right
            {9, 392,158, 24, 24},   // pendant
            {3, 422,158, 40, 46},   // armor
            {10,468,158, 24, 24},   // ring 1
            {1, 498,158, 40, 46},   // weapon left
            {5, 346,210, 40, 40},   // gloves
            {11,392,188, 24, 24},   // ring 2
            {4, 422,210, 40, 40},   // pants
            {6, 498,210, 40, 40},   // boots
        };

        ITEM* hoverItem = nullptr;
        float hoverX = 0.0f, hoverY = 0.0f;
        float hoverW = 0.0f, hoverH = 0.0f;

        for (int s = 0; s < 12; ++s)
        {
            const float sx = StartX + slots[s].x;
            const float sy = StartY + slots[s].y;
            const float sw = slots[s].w;
            const float sh = slots[s].h;

            const bool slotHover = RankingMouseIn(sx, sy, sw, sh);
            RankingDrawImage(slotHover ? RANK_IMG_SLOT_HOVER : RANK_IMG_SLOT, sx, sy, sw, sh);

            ITEM* item = gRankingDetailItems[slots[s].slot];
            if (item != nullptr)
            {
                glColor4f(1.f, 1.f, 1.f, 1.f);
                RankingRenderItem(sx+2,sy+2,sw-4,sh-4,item);
            }

            if (slotHover)
            {

                if (item != nullptr)
                {
                    hoverItem = item;
                    hoverX = sx;
                    hoverY = sy;
                    hoverW = sw;
                    hoverH = sh;
                }
            }
        }

        if (this->Detail.guild[0] != 0)
        {
            RankingDrawImage(RANK_IMG_GUILD_RIBBON, StartX + 386, StartY + 256, 150, 24);
            RankingDrawImage(RANK_IMG_GUILD_ICON, StartX + 372, StartY + 260, 16, 14);
            gInterface.DrawFormat(eWhite, StartX + 386, StartY + 264, 150, 3, "%s", this->Detail.guild);
        }
        else
        {
            gInterface.DrawFormat(eGray100, StartX + 386, StartY + 264, 150, 3, "No guild");
        }

        RankingDrawImage(RANK_IMG_PEDESTAL, StartX + 388, StartY + 344, 144, 54);
        RankingRenderCharacterPreview(StartX + 366, StartY + 276, 188, 126);

        gInterface.DrawFormat(this->Detail.online ? eExcellent : eGray100,
            StartX + 386, StartY + 401, 150, 3,
            this->Detail.online ? "Online" : "Offline");

        if (RankingCanShowTooltip(hoverItem))
        {
            // Use the exact native inventory tooltip path in normal UI state.
            // Do not wrap it in RankingRenderState.
            const int tooltipX = (int)(hoverX + hoverW * 0.5f);
            const int tooltipY = (int)(hoverY + hoverH * 0.5f);

            hoverItem->bySelectedSlotIndex = hoverItem->lineal_pos;
            RenderItemInfo(tooltipX, tooltipY, hoverItem, false);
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
