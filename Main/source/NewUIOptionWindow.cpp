// NewUIOptionWindow.cpp: implementation of the CNewUIOptionWindow class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "NewUIOptionWindow.h"
#include "NewUISystem.h"
#include "ZzzTexture.h"
#include "DSPlaySound.h"
#include "ZzzInterface.h"
#include "CBInterface.h"
#include "Protocol.h"
#include "Winmain.h"
#include "ZzzScene.h"
#include "ZzzOpenglUtil.h"
#include <Util.h>
using namespace SEASON3B;
extern std::string g_strSelectedML;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

SEASON3B::CNewUIOptionWindow::CNewUIOptionWindow()
{
	m_pNewUIMng = NULL;
	m_Pos.x = 0;
	m_Pos.y = 0;

	m_bAutoAttack = true;
	m_bWhisperSound = false;
	m_bSlideHelp = true;
	m_iVolumeLevel = 0;
	m_iRenderLevel = 4;
	m_bRenderAllEffects = true;
	m_iTab = TAB_COMMON;
	m_iOpenDropdown = DROPDOWN_NONE;
	m_dwClickTick = 0;

	for (int i = 0; i < eEndOnOffGrap; i++)
	{
		this->OnOffGrap[i] = true;
	}

	this->OnOffGrap[eLowSettings] = GetPrivateProfileInt("Graphics", "LowSettings", 0, ".\\config.ini");
	this->OnOffGrap[eMediumSettings] = GetPrivateProfileInt("Graphics", "MediumSettings", 0, ".\\config.ini");
	this->OnOffGrap[eHighSettings] = GetPrivateProfileInt("Graphics", "HighSettings", 1, ".\\config.ini");
	this->OnOffGrap[eGlowEffect] = GetPrivateProfileInt("Graphics", "GlowEffect", 1, ".\\config.ini");
	this->OnOffGrap[eEffectDynamic] = GetPrivateProfileInt("Graphics", "EffectDynamic", 1, ".\\config.ini");
	this->OnOffGrap[eEffectStatic] = GetPrivateProfileInt("Graphics", "EffectStatic", 1, ".\\config.ini");
	this->OnOffGrap[eBMDPlayer] = GetPrivateProfileInt("Graphics", "BMDPlayer", 1, ".\\config.ini");
	this->OnOffGrap[eBMDWings] = GetPrivateProfileInt("Graphics", "BMDWings", 1, ".\\config.ini");
	this->OnOffGrap[eBMDWeapons] = GetPrivateProfileInt("Graphics", "BMDWeapons", 1, ".\\config.ini");
	this->OnOffGrap[eBMDImg] = GetPrivateProfileInt("Graphics", "BMDImg", 1, ".\\config.ini");
	this->OnOffGrap[eBMDMonter] = GetPrivateProfileInt("Graphics", "BMDMonter", 1, ".\\config.ini");
	this->OnOffGrap[eRenderObjects] = GetPrivateProfileInt("Graphics", "RenderObjects", 1, ".\\config.ini");
	this->OnOffGrap[eRenderTerrain] = GetPrivateProfileInt("Graphics", "RenderTerrain", 1, ".\\config.ini");
	this->OnOffGrap[eExcellentEffect] = GetPrivateProfileInt("Graphics", "ExcellentEffect", 1, ".\\config.ini");
	this->OnOffGrap[eBMDZen] = GetPrivateProfileInt("Graphics", "BMDZen", 1, ".\\config.ini");

	this->OnOffGrap[eServerTime] = GetPrivateProfileInt("Common", "ServerTime", 1, ".\\config.ini");
	this->OnOffGrap[eFog] = GetPrivateProfileInt("Common", "Fog", 1, ".\\config.ini");
	this->OnOffGrap[eAnisotropy] = GetPrivateProfileInt("Common", "Anisotropy", 1, ".\\config.ini");
	this->OnOffGrap[eLinearFilter] = GetPrivateProfileInt("Common", "LinearFilter", 1, ".\\config.ini");

	this->OnOffGrap[ePlayerHPBar] = GetPrivateProfileInt("Options", "PlayerHPBar", 1, ".\\config.ini");
	this->OnOffGrap[eMonsterHPBar] = GetPrivateProfileInt("Options", "MonsterHPBar", 1, ".\\config.ini");
	this->OnOffGrap[eMonsterHPName] = GetPrivateProfileInt("Options", "MonsterHPName", 1, ".\\config.ini");
	this->OnOffGrap[eMonsterHPLevel] = GetPrivateProfileInt("Options", "MonsterHPLevel", 1, ".\\config.ini");
	this->OnOffGrap[eRankInfo] = GetPrivateProfileInt("Options", "RankInfo", 1, ".\\config.ini");
	this->OnOffGrap[eGuildLogoName] = GetPrivateProfileInt("Options", "GuildLogoName", 1, ".\\config.ini");
	this->OnOffGrap[eShadows] = GetPrivateProfileInt("Options", "Shadows", 1, ".\\config.ini");
	this->OnOffGrap[eGlobalMessages] = GetPrivateProfileInt("Options", "GlobalMessages", 1, ".\\config.ini");

	Camera3DEnable = GetPrivateProfileInt("Common", "Camera3D", Camera3DEnable ? 1 : 0, ".\\config.ini") != 0;
	FogEnable = this->OnOffGrap[eFog] != 0;

	m_iLanguage = 1;
	if (g_strSelectedML == "Eng")
	{
		m_iLanguage = 0;
	}
	else if (g_strSelectedML == "Por")
	{
		m_iLanguage = 2;
	}

	m_iResolution = m_Resolution;
	if (m_iResolution < 0 || m_iResolution > 8)
	{
		m_iResolution = 0;
	}

	int fpsLimit = GetPrivateProfileInt("Graphics", "FPSLimit", 60, ".\\config.ini");
	m_iFPS = 2;
	if (fpsLimit == 25) m_iFPS = 0;
	else if (fpsLimit == 30) m_iFPS = 1;
	else if (fpsLimit == 0) m_iFPS = 3;
	ApplyFPS(m_iFPS);
}

SEASON3B::CNewUIOptionWindow::~CNewUIOptionWindow()
{
	Release();
}

bool SEASON3B::CNewUIOptionWindow::Create(CNewUIManager* pNewUIMng, int x, int y)
{
	if( NULL == pNewUIMng )
		return false;
	
	m_pNewUIMng = pNewUIMng;
	m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_OPTION, this);
	SetPos(x, y);
	LoadImages();
	SetButtonInfo();
	Show(false);
	return true;
}

void SEASON3B::CNewUIOptionWindow::SetButtonInfo()
{
	//m_BtnClose.ChangeTextBackColor(RGBA(255,255,255,0));
	//m_BtnClose.ChangeButtonImgState( true, IMAGE_OPTION_BTN_CLOSE, true );
	//m_BtnClose.ChangeButtonInfo(m_Pos.x+68, m_Pos.y+209, 54, 30);
	//m_BtnClose.ChangeImgColor(BUTTON_STATE_UP, RGBA(255, 255, 255, 255));
	//m_BtnClose.ChangeImgColor(BUTTON_STATE_DOWN, RGBA(255, 255, 255, 255));
}

void SEASON3B::CNewUIOptionWindow::Release()
{
	UnloadImages();
	
	if(m_pNewUIMng)
	{
		m_pNewUIMng->RemoveUIObj( this );
		m_pNewUIMng = NULL;
	}
}


void SEASON3B::CNewUIOptionWindow::SetPos(int x, int y)
{
	m_Pos.x = x;
	m_Pos.y = y;
}

bool SEASON3B::CNewUIOptionWindow::UpdateMouseEvent()
{
	if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_OPTION) == true)
	{
		if (CheckMouseIn(m_Pos.x, m_Pos.y, 280, 420) == true)
		{
			return false;
		}
	}

	return true;
}

bool SEASON3B::CNewUIOptionWindow::UpdateKeyEvent()
{
	if(g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_OPTION) == true)
	{
		if(SEASON3B::IsPress(VK_ESCAPE) == true)
		{
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_OPTION);
			PlayBuffer(SOUND_CLICK01);
			return false;
		}
	}

	return true;
}

bool SEASON3B::CNewUIOptionWindow::Update()
{
	return true;
}

bool SEASON3B::CNewUIOptionWindow::Render()
{
	EnableAlphaTest();
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	RenderFrame();
	RenderCustomFrame();
	DisableAlphaBlend();
	return true;
}

float SEASON3B::CNewUIOptionWindow::GetLayerDepth()	//. 10.5f
{
	return 10.5f;
}

float SEASON3B::CNewUIOptionWindow::GetKeyEventOrder()	// 10.f;
{
	return 10.0f;
}

void SEASON3B::CNewUIOptionWindow::OpenningProcess()
{
	gInterface.Data[eMenu_OPTION].Open();
}

void SEASON3B::CNewUIOptionWindow::ClosingProcess()
{
	gInterface.Data[eMenu_OPTION].Close();
}

void SEASON3B::CNewUIOptionWindow::LoadImages()
{
	LoadBitmap("Interface\\newui_button_close.tga", IMAGE_OPTION_BTN_CLOSE, GL_LINEAR);
	LoadBitmap("Interface\\newui_msgbox_back.jpg", IMAGE_OPTION_FRAME_BACK, GL_LINEAR);
	LoadBitmap("Interface\\newui_item_back03.tga", IMAGE_OPTION_FRAME_DOWN, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_top.tga", IMAGE_OPTION_FRAME_UP, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_back06(L).tga", IMAGE_OPTION_FRAME_LEFT, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_back06(R).tga", IMAGE_OPTION_FRAME_RIGHT, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_line.jpg", IMAGE_OPTION_LINE, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_point.tga", IMAGE_OPTION_POINT, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_check.tga", IMAGE_OPTION_BTN_CHECK, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_effect03.tga", IMAGE_OPTION_EFFECT_BACK, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_effect04.tga", IMAGE_OPTION_EFFECT_COLOR, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_volume01.tga", IMAGE_OPTION_VOLUME_BACK, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_volume02.tga", IMAGE_OPTION_VOLUME_COLOR, GL_LINEAR);	
}

void SEASON3B::CNewUIOptionWindow::UnloadImages()
{
	DeleteBitmap(IMAGE_OPTION_BTN_CLOSE);
	DeleteBitmap(IMAGE_OPTION_FRAME_BACK);
	DeleteBitmap(IMAGE_OPTION_FRAME_DOWN);
	DeleteBitmap(IMAGE_OPTION_FRAME_UP);
	DeleteBitmap(IMAGE_OPTION_FRAME_LEFT);
	DeleteBitmap(IMAGE_OPTION_FRAME_RIGHT);
	DeleteBitmap(IMAGE_OPTION_LINE);
	DeleteBitmap(IMAGE_OPTION_POINT);
	DeleteBitmap(IMAGE_OPTION_BTN_CHECK);
	DeleteBitmap(IMAGE_OPTION_EFFECT_BACK);
	DeleteBitmap(IMAGE_OPTION_EFFECT_COLOR);
	DeleteBitmap(IMAGE_OPTION_VOLUME_BACK);
	DeleteBitmap(IMAGE_OPTION_VOLUME_COLOR);
}

void SEASON3B::CNewUIOptionWindow::RenderFrame()
{
	float MainWidth = 280.0f;
	float MainHeight = 420.0f;
	float StartX = (MAX_WIN_WIDTH / 2.0f) - (MainWidth / 2.0f);
	float StartY = m_Pos.y;

	if (!g_pBCustomMenuInfo->gDrawWindowCustom(&StartX, &StartY, MainWidth, MainHeight, eMenu_OPTION, "Configuraci\xF3n del juego"))
	{
		g_pNewUISystem->Hide(INTERFACE_OPTION);
		return;
	}

	SetPos((int)StartX, (int)StartY);
}

extern int DisplayHeightExt;
void change_resolution(int index)
{
	switch (index)
	{
	case 0: WindowWidth = 800; WindowHeight = 600; break;
	case 1: WindowWidth = 1024; WindowHeight = 768; break;
	case 2: WindowWidth = 1280; WindowHeight = 1024; break;
	case 3: WindowWidth = 1366; WindowHeight = 768; break;
	case 4: WindowWidth = 1440; WindowHeight = 900; break;
	case 5: WindowWidth = 1600; WindowHeight = 900; break;
	case 6: WindowWidth = 1760; WindowHeight = 990; break;
	case 7: WindowWidth = 1920; WindowHeight = 1080; break;
	case 8: WindowWidth = 1066; WindowHeight = 600; break;
	default: WindowWidth = 800; WindowHeight = 600; break;
	}

	if (WindowWidth >= 1600 && WindowHeight >= 900)
	{
		g_fScreenRate_x = 1.50f;
		g_fScreenRate_y = 1.50f;
	}
	else
	{
		g_fScreenRate_x = 1.35f;
		g_fScreenRate_y = 1.35f;
	}

	DisplayWinCDepthBox = (int)WindowWidth / g_fScreenRate_y - 640;
	DisplayWin = (int)WindowWidth / g_fScreenRate_y;
	DisplayWinMid = (int)WindowWidth / g_fScreenRate_y / 2;
	DisplayWinExt = (int)((DisplayWin * 0.5) - 320.0);
	DisplayWinReal = (int)DisplayWin / 640.0;

	DisplayHeight = (int)((double)WindowHeight / g_fScreenRate_y);
	DisplayHeightExt = (int)((double)DisplayHeight - 480.0);

	RECT rc = { 0, 0, WindowWidth, WindowHeight };
	AdjustWindowRect(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_BORDER | WS_CLIPCHILDREN, NULL);

	rc.right -= rc.left;
	rc.bottom -= rc.top;

	SetWindowLong(g_hWnd, GWL_STYLE, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_BORDER | WS_CLIPCHILDREN);
	SetWindowPos(g_hWnd, HWND_NOTOPMOST, (GetSystemMetrics(SM_CXSCREEN) - rc.right) / 2,
		(GetSystemMetrics(SM_CYSCREEN) - rc.bottom) / 2,
		rc.right,
		rc.bottom, SWP_SHOWWINDOW);

	BGetScreenWidth();

	HKEY key;
	if (RegOpenKeyEx(HKEY_CURRENT_USER, "SOFTWARE\\Webzen\\Mu\\Config", 0, KEY_ALL_ACCESS, &key) == ERROR_SUCCESS)
	{
		RegSetValueEx(key, "Resolution", 0, REG_DWORD, (const BYTE*)&index, sizeof(index));
		RegCloseKey(key);
	}
}

//==Config Custom
namespace
{
	const char* kLanguageText[3] = { "English", "Espa\xF1ol", "Portugu\xEAs" };
	const char* kLanguageKey[3] = { "Eng", "Spn", "Por" };
	const char* kResolutionText[9] = { "800x600", "1024x768", "1280x1024", "1366x768", "1440x900", "1600x900", "1760x990", "1920x1080", "1066x600" };
	const char* kFPSText[4] = { "25 FPS", "30 FPS", "60 FPS", "MAX FPS" };
	int kFPSValue[4] = { 25, 30, 60, 0 };

	void DrawFilledRect(float x, float y, float w, float h, DWORD color)
	{
		EnableAlphaTest(true);
		glColor4ub(GetRed(color), GetGreen(color), GetBlue(color), GetAlpha(color));
		RenderColor(x, y, w, h, 0.0f, 0);
		EndRenderColor();
		glColor4f(1.f, 1.f, 1.f, 1.f);
	}

	void DrawTab(float x, float y, float w, float h, const char* text, bool active)
	{
		DrawFilledRect(x, y, w, h, active ? RGBA(180, 92, 0, 170) : RGBA(0, 0, 0, 145));
		FrameTarget(x, y, w, h, active ? RGBA(240, 180, 40, 120) : RGBA(120, 120, 120, 80));
		TextDraw(g_hFont, (int)x, (int)y + 5, active ? RGBA(255, 204, 20, 255) : RGBA(235, 235, 235, 255), 0x0, (int)w, 0, 3, text);
	}

	void DrawOptionRow(float x, float y, float w, const char* label, bool checked)
	{
		FrameTarget(x, y + 18, w, 1, RGBA(120, 120, 120, 70));
		RenderImage((BITMAP_OPTION_BEGIN + 4), x + 9, y + 5, 10.0f, 10.0f);
		TextDraw(g_hFont, (int)x + 30, (int)y + 4, RGBA(230, 230, 230, 255), 0x0, 160, 0, 1, label);
		RenderImage(BITMAP_INTERFACE_CUSTOM + 6, x + w - 22, y + 2, 15.0f, 15.0f, 0.0f, checked ? 0.0f : 15.0f);
	}

	void DrawSelectRow(float x, float y, float w, const char* label, const char* value)
	{
		FrameTarget(x, y + 18, w, 1, RGBA(120, 120, 120, 70));
		RenderImage((BITMAP_OPTION_BEGIN + 4), x + 9, y + 5, 10.0f, 10.0f);
		TextDraw(g_hFont, (int)x + 30, (int)y + 4, RGBA(230, 230, 230, 255), 0x0, 92, 0, 1, label);
		DrawFilledRect(x + 112, y + 1, 92, 18, RGBA(0, 0, 0, 150));
		TextDraw(g_hFont, (int)x + 112, (int)y + 5, RGBA(255, 255, 255, 255), 0x0, 92, 0, 3, value);
	}

	void DrawDropdown(float x, float y, float w, const char** items, int count, int selected)
	{
		DrawFilledRect(x, y, w, (float)(count * 18), RGBA(0, 0, 0, 220));
		for (int i = 0; i < count; ++i)
		{
			if (i == selected)
			{
				DrawFilledRect(x, y + (i * 18), w, 18.0f, RGBA(218, 165, 0, 230));
			}
			TextDraw(g_hFont, (int)x, (int)y + (i * 18) + 5, RGBA(255, 255, 255, 255), 0x0, (int)w, 0, 3, items[i]);
		}
	}
}

bool SEASON3B::CNewUIOptionWindow::IsClick(float x, float y, float width, float height)
{
	if (CheckMouseIn((int)x, (int)y, (int)width, (int)height) == true && (GetKeyState(VK_LBUTTON) & 0x8000) && GetTickCount() - m_dwClickTick > 180)
	{
		m_dwClickTick = GetTickCount();
		gInterface.Data[eTIME].EventTick = GetTickCount();
		PlayBuffer(25, 0, 0);
		return true;
	}
	return false;
}

void SEASON3B::CNewUIOptionWindow::SaveCustomOption(const char* key, int value)
{
	char string[16];
	WritePrivateProfileStringA("Custom", key, itoa(value, string, 10), "./config.ini");
}

void SEASON3B::CNewUIOptionWindow::SaveGraphicsOption(const char* key, int value)
{
	char string[16];
	WritePrivateProfileStringA("Graphics", key, itoa(value, string, 10), "./config.ini");
}

void SEASON3B::CNewUIOptionWindow::SaveBoolOption(const char* section, const char* key, int index)
{
	char string[16];
	WritePrivateProfileStringA(section, key, itoa(this->OnOffGrap[index], string, 10), "./config.ini");
}

void SEASON3B::CNewUIOptionWindow::ToggleOption(int index, const char* section, const char* key)
{
	this->OnOffGrap[index] = !this->OnOffGrap[index];
	SaveBoolOption(section, key, index);
	if (index == eFog)
	{
		FogEnable = this->OnOffGrap[eFog] != 0;
	}
}

void SEASON3B::CNewUIOptionWindow::ApplyLanguage(int index)
{
	if (index < 0 || index > 2)
	{
		index = 1;
	}
	m_iLanguage = index;
	g_strSelectedML = kLanguageKey[index];

	HKEY key;
	if (RegCreateKeyEx(HKEY_CURRENT_USER, "SOFTWARE\\Webzen\\Mu\\Config", 0, NULL, REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &key, NULL) == ERROR_SUCCESS)
	{
		RegSetValueEx(key, "LangSelection", 0, REG_SZ, (const BYTE*)kLanguageKey[index], (DWORD)strlen(kLanguageKey[index]) + 1);
		RegCloseKey(key);
	}
}

void SEASON3B::CNewUIOptionWindow::ApplyResolution(int index)
{
	if (index < 0 || index > 8)
	{
		index = 0;
	}
	m_iResolution = index;
	m_Resolution = index;
	change_resolution(index);
}

void SEASON3B::CNewUIOptionWindow::ApplyFPS(int index)
{
	if (index < 0 || index > 3)
	{
		index = 2;
	}
	m_iFPS = index;
	char string[16];
	WritePrivateProfileStringA("Graphics", "FPSLimit", itoa(kFPSValue[index], string, 10), "./config.ini");
	SetConfiguredFPSLimit(kFPSValue[index]);
	SetTargetFps(kFPSValue[index] > 0 ? (double)kFPSValue[index] : -1.0);
}

const char* SEASON3B::CNewUIOptionWindow::GetLanguageText() const
{
	return kLanguageText[m_iLanguage < 0 || m_iLanguage > 2 ? 1 : m_iLanguage];
}

const char* SEASON3B::CNewUIOptionWindow::GetResolutionText() const
{
	return kResolutionText[m_iResolution < 0 || m_iResolution > 8 ? 0 : m_iResolution];
}

const char* SEASON3B::CNewUIOptionWindow::GetFPSText() const
{
	return kFPSText[m_iFPS < 0 || m_iFPS > 3 ? 2 : m_iFPS];
}

void SEASON3B::CNewUIOptionWindow::RenderCustomFrame()
{
	if (!gInterface.Data[eMenu_OPTION].OnShow)
	{
		return;
	}

	float x = (float)m_Pos.x;
	float y = (float)m_Pos.y;
	float tabY = y + 48.0f;
	float rowX = x + 38.0f;
	float rowW = 210.0f;
	float rowH = 22.0f;
	float rowGap = 32.0f;
	float rowY = y + 82.0f;

	DrawTab(x + 62.0f, tabY, 55.0f, 22.0f, "Com\xFAn", m_iTab == TAB_COMMON);
	DrawTab(x + 118.0f, tabY, 55.0f, 22.0f, "Anti-Lag", m_iTab == TAB_ANTILAG);
	DrawTab(x + 174.0f, tabY, 60.0f, 22.0f, "Opciones", m_iTab == TAB_OPTIONS);

	if (IsClick(x + 62.0f, tabY, 55.0f, 22.0f)) { m_iTab = TAB_COMMON; m_iOpenDropdown = DROPDOWN_NONE; }
	if (IsClick(x + 118.0f, tabY, 55.0f, 22.0f)) { m_iTab = TAB_ANTILAG; m_iOpenDropdown = DROPDOWN_NONE; }
	if (IsClick(x + 174.0f, tabY, 60.0f, 22.0f)) { m_iTab = TAB_OPTIONS; m_iOpenDropdown = DROPDOWN_NONE; }

	if (m_iTab == TAB_COMMON)
	{
		DrawOptionRow(rowX, rowY + rowGap * 0, rowW, "Activar c\xE1mara 3D", Camera3DEnable);
		if (IsClick(rowX, rowY + rowGap * 0, rowW, rowH))
		{
			Camera3DEnable = !Camera3DEnable;
			if (!Camera3DEnable)
			{
				CameraAngle[2] = -45.f;
			}
			WritePrivateProfileStringA("Common", "Camera3D", Camera3DEnable ? "1" : "0", "./config.ini");
		}

		DrawOptionRow(rowX, rowY + rowGap * 1, rowW, "Habilitar minimapa", mShowMiniMap != 0);
		if (IsClick(rowX, rowY + rowGap * 1, rowW, rowH))
		{
			mShowMiniMap ^= 1;
			SaveCustomOption("ShowMiniMap", mShowMiniMap);
		}

		DrawOptionRow(rowX, rowY + rowGap * 2, rowW, "Habilitar hora del servidor", this->OnOffGrap[eServerTime]);
		if (IsClick(rowX, rowY + rowGap * 2, rowW, rowH)) ToggleOption(eServerTime, "Common", "ServerTime");

		DrawOptionRow(rowX, rowY + rowGap * 3, rowW, "Habilitar niebla", this->OnOffGrap[eFog]);
		if (IsClick(rowX, rowY + rowGap * 3, rowW, rowH)) ToggleOption(eFog, "Common", "Fog");

		DrawOptionRow(rowX, rowY + rowGap * 4, rowW, "Habilitar filtro de anisotropia", this->OnOffGrap[eAnisotropy]);
		if (IsClick(rowX, rowY + rowGap * 4, rowW, rowH)) ToggleOption(eAnisotropy, "Common", "Anisotropy");

		DrawOptionRow(rowX, rowY + rowGap * 5, rowW, "Habilitar filtro lineal", this->OnOffGrap[eLinearFilter]);
		if (IsClick(rowX, rowY + rowGap * 5, rowW, rowH)) ToggleOption(eLinearFilter, "Common", "LinearFilter");

		DrawSelectRow(rowX, rowY + rowGap * 6, rowW, "Idioma", GetLanguageText());
		if (IsClick(rowX + 112, rowY + rowGap * 6 + 1, 92, 18)) m_iOpenDropdown = (m_iOpenDropdown == DROPDOWN_LANGUAGE) ? DROPDOWN_NONE : DROPDOWN_LANGUAGE;

		DrawSelectRow(rowX, rowY + rowGap * 7, rowW, "Resoluci\xF3n", GetResolutionText());
		if (IsClick(rowX + 112, rowY + rowGap * 7 + 1, 92, 18)) m_iOpenDropdown = (m_iOpenDropdown == DROPDOWN_RESOLUTION) ? DROPDOWN_NONE : DROPDOWN_RESOLUTION;

		DrawSelectRow(rowX, rowY + rowGap * 8, rowW, "FPS", GetFPSText());
		if (IsClick(rowX + 112, rowY + rowGap * 8 + 1, 92, 18)) m_iOpenDropdown = (m_iOpenDropdown == DROPDOWN_FPS) ? DROPDOWN_NONE : DROPDOWN_FPS;

		if (m_iOpenDropdown == DROPDOWN_LANGUAGE)
		{
			float dx = rowX + 112;
			float dy = rowY + rowGap * 6 + 19;
			for (int i = 0; i < 3; ++i)
			{
				if (IsClick(dx, dy + i * 18, 92, 18)) { ApplyLanguage(i); m_iOpenDropdown = DROPDOWN_NONE; }
			}
			DrawDropdown(dx, dy, 92.0f, kLanguageText, 3, m_iLanguage);
		}
		else if (m_iOpenDropdown == DROPDOWN_RESOLUTION)
		{
			float dx = rowX + 112;
			float dy = rowY + rowGap * 7 + 19;
			for (int i = 0; i < 9; ++i)
			{
				if (IsClick(dx, dy + i * 18, 92, 18)) { ApplyResolution(i); m_iOpenDropdown = DROPDOWN_NONE; }
			}
			DrawDropdown(dx, dy, 92.0f, kResolutionText, 9, m_iResolution);
		}
		else if (m_iOpenDropdown == DROPDOWN_FPS)
		{
			float dx = rowX + 112;
			float dy = rowY + rowGap * 8 + 19;
			for (int i = 0; i < 4; ++i)
			{
				if (IsClick(dx, dy + i * 18, 92, 18)) { ApplyFPS(i); m_iOpenDropdown = DROPDOWN_NONE; }
			}
			DrawDropdown(dx, dy, 92.0f, kFPSText, 4, m_iFPS);
		}
	}
	else if (m_iTab == TAB_ANTILAG)
	{
		DrawOptionRow(rowX, rowY + rowGap * 0, rowW, "Deshabilitar efectos est\xE1ticos", !this->OnOffGrap[eEffectStatic]);
		if (IsClick(rowX, rowY + rowGap * 0, rowW, rowH)) ToggleOption(eEffectStatic, "Graphics", "EffectStatic");

		DrawOptionRow(rowX, rowY + rowGap * 1, rowW, "Deshabilitar efectos din\xE1micos", !this->OnOffGrap[eEffectDynamic]);
		if (IsClick(rowX, rowY + rowGap * 1, rowW, rowH)) ToggleOption(eEffectDynamic, "Graphics", "EffectDynamic");

		DrawOptionRow(rowX, rowY + rowGap * 2, rowW, "Deshabilitar efectos de habilidades", !this->OnOffGrap[eBMDImg]);
		if (IsClick(rowX, rowY + rowGap * 2, rowW, rowH)) ToggleOption(eBMDImg, "Graphics", "BMDImg");

		DrawOptionRow(rowX, rowY + rowGap * 3, rowW, "Deshabilitar efectos de brillo", !this->OnOffGrap[eGlowEffect]);
		if (IsClick(rowX, rowY + rowGap * 3, rowW, rowH)) ToggleOption(eGlowEffect, "Graphics", "GlowEffect");

		DrawOptionRow(rowX, rowY + rowGap * 4, rowW, "Desactivar vista de monstruos/NPC", !this->OnOffGrap[eBMDMonter]);
		if (IsClick(rowX, rowY + rowGap * 4, rowW, rowH)) ToggleOption(eBMDMonter, "Graphics", "BMDMonter");

		DrawOptionRow(rowX, rowY + rowGap * 5, rowW, "Deshabilitar ventana de caracteres", !this->OnOffGrap[eBMDPlayer]);
		if (IsClick(rowX, rowY + rowGap * 5, rowW, rowH)) ToggleOption(eBMDPlayer, "Graphics", "BMDPlayer");

		DrawOptionRow(rowX, rowY + rowGap * 6, rowW, "Desactivar objetos de mapa", !this->OnOffGrap[eRenderObjects]);
		if (IsClick(rowX, rowY + rowGap * 6, rowW, rowH)) ToggleOption(eRenderObjects, "Graphics", "RenderObjects");

		DrawOptionRow(rowX, rowY + rowGap * 7, rowW, "Desactivar sombras", !this->OnOffGrap[eShadows]);
		if (IsClick(rowX, rowY + rowGap * 7, rowW, rowH)) ToggleOption(eShadows, "Options", "Shadows");

		DrawOptionRow(rowX, rowY + rowGap * 8, rowW, "Desactivar alas", !this->OnOffGrap[eBMDWings]);
		if (IsClick(rowX, rowY + rowGap * 8, rowW, rowH)) ToggleOption(eBMDWings, "Graphics", "BMDWings");

		DrawOptionRow(rowX, rowY + rowGap * 9, rowW, "Deshabilitar mensajes globales", !this->OnOffGrap[eGlobalMessages]);
		if (IsClick(rowX, rowY + rowGap * 9, rowW, rowH)) ToggleOption(eGlobalMessages, "Options", "GlobalMessages");
	}
	else
	{
		DrawOptionRow(rowX, rowY + rowGap * 0, rowW, "Deshabilitar barras de HP del jugador", !this->OnOffGrap[ePlayerHPBar]);
		if (IsClick(rowX, rowY + rowGap * 0, rowW, rowH)) ToggleOption(ePlayerHPBar, "Options", "PlayerHPBar");

		DrawOptionRow(rowX, rowY + rowGap * 1, rowW, "Deshabilitar las barras de HP de los monstruos", !this->OnOffGrap[eMonsterHPBar]);
		if (IsClick(rowX, rowY + rowGap * 1, rowW, rowH)) ToggleOption(eMonsterHPBar, "Options", "MonsterHPBar");

		DrawOptionRow(rowX, rowY + rowGap * 2, rowW, "Mostrar nombre del monstruo Barra HP", this->OnOffGrap[eMonsterHPName]);
		if (IsClick(rowX, rowY + rowGap * 2, rowW, rowH)) ToggleOption(eMonsterHPName, "Options", "MonsterHPName");

		DrawOptionRow(rowX, rowY + rowGap * 3, rowW, "Mostrar nivel de monstruo en la barra HP", this->OnOffGrap[eMonsterHPLevel]);
		if (IsClick(rowX, rowY + rowGap * 3, rowW, rowH)) ToggleOption(eMonsterHPLevel, "Options", "MonsterHPLevel");

		DrawOptionRow(rowX, rowY + rowGap * 4, rowW, "Deshabilitar la informaci\xF3n del Rank", !this->OnOffGrap[eRankInfo]);
		if (IsClick(rowX, rowY + rowGap * 4, rowW, rowH)) ToggleOption(eRankInfo, "Options", "RankInfo");

		DrawOptionRow(rowX, rowY + rowGap * 5, rowW, "Mostrar Logo Guild al lado del Nombre", this->OnOffGrap[eGuildLogoName]);
		if (IsClick(rowX, rowY + rowGap * 5, rowW, rowH)) ToggleOption(eGuildLogoName, "Options", "GuildLogoName");

		DrawOptionRow(rowX, rowY + rowGap * 6, rowW, "Mostrar el nombre del personaje", mShowName != 0);
		if (IsClick(rowX, rowY + rowGap * 6, rowW, rowH))
		{
			mShowName ^= 1;
			g_bGMObservation = mShowName;
			SaveCustomOption("ShowName", mShowName);
		}

		DrawOptionRow(rowX, rowY + rowGap * 7, rowW, "Reducir Visual-Zen del piso", !this->OnOffGrap[eBMDZen]);
		if (IsClick(rowX, rowY + rowGap * 7, rowW, rowH)) ToggleOption(eBMDZen, "Graphics", "BMDZen");
	}

	if (!this->OnOffGrap[eFog])
	{
		glDisable(GL_FOG);
	}
}

bool SEASON3B::CNewUIOptionWindow::IsServerTimeEnabled() const { return OnOffGrap[eServerTime] != 0; }
bool SEASON3B::CNewUIOptionWindow::IsPlayerHPBarEnabled() const { return OnOffGrap[ePlayerHPBar] != 0; }
bool SEASON3B::CNewUIOptionWindow::IsMonsterHPBarEnabled() const { return OnOffGrap[eMonsterHPBar] != 0; }
bool SEASON3B::CNewUIOptionWindow::IsMonsterHPNameEnabled() const { return OnOffGrap[eMonsterHPName] != 0; }
bool SEASON3B::CNewUIOptionWindow::IsMonsterHPLevelEnabled() const { return OnOffGrap[eMonsterHPLevel] != 0; }
bool SEASON3B::CNewUIOptionWindow::IsRankInfoEnabled() const { return OnOffGrap[eRankInfo] != 0; }
bool SEASON3B::CNewUIOptionWindow::IsGuildLogoNameEnabled() const { return OnOffGrap[eGuildLogoName] != 0; }
bool SEASON3B::CNewUIOptionWindow::IsShadowsEnabled() const { return OnOffGrap[eShadows] != 0; }
bool SEASON3B::CNewUIOptionWindow::IsGlobalMessagesEnabled() const { return OnOffGrap[eGlobalMessages] != 0; }

void SEASON3B::CNewUIOptionWindow::RenderContents()
{
	float x, y;
	x = m_Pos.x + 20.f;
	y = m_Pos.y + 46.f;
	EnableAlphaTest();

	glColor3f(1.0, 1.0, 1.0);

	//RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	y += 22.f;
	//RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	y += 22.f;
	//RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	y += 40.f;
	//RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	y += 22.f;
	//RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	
	g_pRenderText->SetFont(g_hFont);
	g_pRenderText->SetTextColor(255, 255, 255, 255);
	g_pRenderText->SetBgColor(0);
	//g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+48, GlobalText[386]);
	//g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+70, GlobalText[387]);
	//g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+92, GlobalText[389]);
	//g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+132, GlobalText[919]);
	//g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+154, GlobalText[1840]);
	DisableAlphaBlend();
}

void SEASON3B::CNewUIOptionWindow::RenderButtons()
{
	//m_BtnClose.Render();

	/*if(m_bAutoAttack)
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+43, 15, 15, 0, 0);
	}
	else 
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+43, 15, 15, 0, 15.f);
	}*/

	/*if(m_bWhisperSound)
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+65, 15, 15, 0, 0);
	}
	else
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+65, 15, 15, 0, 15.f);
	}*/

	/*if(m_bSlideHelp)
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+127, 15, 15, 0, 0);
	}
	else
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+127, 15, 15, 0, 15.f);
	}*/
	
	//RenderImage(IMAGE_OPTION_VOLUME_BACK, m_Pos.x+40, m_Pos.y+270, 124.f, 16.f);

	//if(m_iVolumeLevel > 0)
	//{
	//	//RenderImage(IMAGE_OPTION_VOLUME_COLOR, m_Pos.x+ 40, m_Pos.y + 270, 124.f * 0.1f * 	(m_iVolumeLevel), 16.f);
	//}

	//RenderImage(IMAGE_OPTION_EFFECT_BACK, m_Pos.x+25, m_Pos.y+168, 141.f, 29.f);

	//if(m_iRenderLevel >= 0)
	//{
	//	RenderImage(IMAGE_OPTION_EFFECT_COLOR, m_Pos.x+25, m_Pos.y+168, 141.f * 0.2f * 	(m_iRenderLevel+1), 29.f);
	//}
	//if (m_bRenderAllEffects)
	//{
	//	RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x + 150, m_Pos.y + 210, 15, 15, 0, 0);
	//}
	//else
	//{
	//	RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x + 150, m_Pos.y + 210, 15, 15, 0, 15.f);
	//}
}

void SEASON3B::CNewUIOptionWindow::SetAutoAttack(bool bAuto)
{
	m_bAutoAttack = bAuto;
}

bool SEASON3B::CNewUIOptionWindow::IsAutoAttack()
{
	return m_bAutoAttack;
}

void SEASON3B::CNewUIOptionWindow::SetWhisperSound(bool bSound)
{
	m_bWhisperSound = bSound;
}

bool SEASON3B::CNewUIOptionWindow::IsWhisperSound()
{
	return m_bWhisperSound;
}

void SEASON3B::CNewUIOptionWindow::SetSlideHelp(bool bHelp)
{
	m_bSlideHelp = bHelp;
}

bool SEASON3B::CNewUIOptionWindow::IsSlideHelp()
{
	return m_bSlideHelp;
}

void SEASON3B::CNewUIOptionWindow::SetVolumeLevel(int iVolume)
{
	m_iVolumeLevel = iVolume;
}

int SEASON3B::CNewUIOptionWindow::GetVolumeLevel()
{
	return m_iVolumeLevel;
}

void SEASON3B::CNewUIOptionWindow::SetRenderLevel(int iRender)
{
	m_iRenderLevel = iRender;
}

int SEASON3B::CNewUIOptionWindow::GetRenderLevel()
{
	return m_iRenderLevel;
}
void SEASON3B::CNewUIOptionWindow::SetRenderAllEffects(bool bRenderAllEffects)
{
	m_bRenderAllEffects = bRenderAllEffects;
}

bool SEASON3B::CNewUIOptionWindow::GetRenderAllEffects()
{
	return m_bRenderAllEffects;
}
