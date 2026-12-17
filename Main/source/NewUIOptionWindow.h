// NewUIOptionWindow.h: interface for the CNewUIOptionWindow class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_NEWUIOPTIONWINDOW_H__1469FA1D_7C15_4AFE_AD6E_59C303E72BC0__INCLUDED_)
#define AFX_NEWUIOPTIONWINDOW_H__1469FA1D_7C15_4AFE_AD6E_59C303E72BC0__INCLUDED_

#pragma once

#include "NewUIManager.h"
#include "NewUIMyInventory.h"

namespace SEASON3B
{
	
	class CNewUIOptionWindow  : public CNewUIObj 
	{
#ifdef KJH_ADD_INGAMESHOP_UI_SYSTEM
	public:
#endif // KJH_ADD_INGAMESHOP_UI_SYSTEM
		enum IMAGE_LIST
		{
			IMAGE_OPTION_FRAME_BACK = CNewUIMessageBoxMng::IMAGE_MSGBOX_BACK,
			IMAGE_OPTION_BTN_CLOSE = CNewUIMessageBoxMng::IMAGE_MSGBOX_BTN_CLOSE,
			IMAGE_OPTION_FRAME_DOWN = CNewUIMyInventory::IMAGE_INVENTORY_BACK_BOTTOM,

			IMAGE_OPTION_FRAME_UP = BITMAP_OPTION_BEGIN,
			IMAGE_OPTION_FRAME_LEFT,
			IMAGE_OPTION_FRAME_RIGHT,
			IMAGE_OPTION_LINE,
			IMAGE_OPTION_POINT,	
			IMAGE_OPTION_BTN_CHECK,
			IMAGE_OPTION_EFFECT_BACK,
			IMAGE_OPTION_EFFECT_COLOR,
			IMAGE_OPTION_VOLUME_BACK,
			IMAGE_OPTION_VOLUME_COLOR,
		};
		enum ONOFFGRAP_OPTION
		{
			eLowSettings,
			eMediumSettings,
			eHighSettings,
			eGlowEffect,
			eEffectDynamic,
			eEffectStatic,
			eBMDPlayer,
			eBMDWings,
			eBMDWeapons,
			eBMDImg,
			eBMDMonter,
			eRenderObjects,
			eRenderTerrain,
			eExcellentEffect,
			eBMDZen,
			eServerTime,
			eFog,
			eAnisotropy,
			eLinearFilter,
			ePlayerHPBar,
			eMonsterHPBar,
			eMonsterHPName,
			eMonsterHPLevel,
			eRankInfo,
			eGuildLogoName,
			eShadows,
			eGlobalMessages,
			eEndOnOffGrap,
		};
		enum OPTION_TAB
		{
			TAB_COMMON = 0,
			TAB_ANTILAG = 1,
			TAB_OPTIONS = 2,
		};
		enum OPTION_DROPDOWN
		{
			DROPDOWN_NONE = 0,
			DROPDOWN_LANGUAGE,
			DROPDOWN_RESOLUTION,
			DROPDOWN_FPS,
		};

	public:
		CNewUIOptionWindow();
		virtual ~CNewUIOptionWindow();

		bool Create(CNewUIManager* pNewUIMng, int x, int y);
		void Release();
		
		void SetPos(int x, int y);
		
		bool UpdateMouseEvent();
		bool UpdateKeyEvent();
		bool Update();
		bool Render();

		float GetLayerDepth();	//. 10.5f
		float GetKeyEventOrder();	// 10.f;
		
		void OpenningProcess();
		void ClosingProcess();

		void SetAutoAttack(bool bAuto);
		bool IsAutoAttack();
		void SetWhisperSound(bool bSound);
		bool IsWhisperSound();
		void SetSlideHelp(bool bHelp);
		bool IsSlideHelp();
		void SetVolumeLevel(int iVolume);
		int GetVolumeLevel();
		void SetRenderLevel(int iRender);
		int GetRenderLevel();
		void SetRenderAllEffects(bool bRenderAllEffects);
		bool GetRenderAllEffects();
		bool IsServerTimeEnabled() const;
		bool IsPlayerHPBarEnabled() const;
		bool IsMonsterHPBarEnabled() const;
		bool IsMonsterHPNameEnabled() const;
		bool IsMonsterHPLevelEnabled() const;
		bool IsRankInfoEnabled() const;
		bool IsGuildLogoNameEnabled() const;
		bool IsShadowsEnabled() const;
		bool IsGlobalMessagesEnabled() const;
		bool DrawCustomButtonOption(int x, int y, int width, int height, const char* text);
		//===
		bool OnOffGrap[eEndOnOffGrap];

	private:
		void LoadImages();
		void UnloadImages();

		void SetButtonInfo();

		void RenderFrame();
		void RenderContents();
		void RenderCustomFrame();
		void RenderButtons();
		void SaveBoolOption(const char* section, const char* key, int index);
		void SaveCustomOption(const char* key, int value);
		void SaveGraphicsOption(const char* key, int value);
		void ApplyLanguage(int index);
		void ApplyResolution(int index);
		void ApplyFPS(int index);
		bool IsClick(float x, float y, float width, float height);
		void ToggleOption(int index, const char* section, const char* key);
		const char* GetLanguageText() const;
		const char* GetResolutionText() const;
		const char* GetFPSText() const;

	private:
		CNewUIManager*				m_pNewUIMng;
		POINT						m_Pos;

		CNewUIButton m_BtnClose;
		
		bool m_bAutoAttack;		// 자동 공격
		bool m_bWhisperSound;	// 귓말 알림음 
		bool m_bSlideHelp;		// 슬라이드 도움말
		int m_iVolumeLevel;		// volume
		int m_iRenderLevel;		// render level
		bool m_bRenderAllEffects;
		int m_iTab;
		int m_iOpenDropdown;
		int m_iLanguage;
		int m_iResolution;
		int m_iFPS;
		DWORD m_dwClickTick;
	};
	
}

#endif // !defined(AFX_NEWUIOPTIONWINDOW_H__1469FA1D_7C15_4AFE_AD6E_59C303E72BC0__INCLUDED_)
