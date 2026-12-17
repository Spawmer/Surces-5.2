//*****************************************************************************
// File: LoginWin.h
//*****************************************************************************
#pragma once

#include "Win.h"

#include "Button.h"

class CUITextInputBox;

class CLoginWin : public CWin
{
protected:
	CSprite		m_asprInputBox[2];
	CSprite		m_asprRegisterInputBox[4];
	CButton		m_aBtn[2];
	CUITextInputBox* m_pIDInputBox, * m_pPassInputBox;
	CUITextInputBox* m_pRegisterInputBox[4];

public:
	CLoginWin();
	virtual ~CLoginWin();
	void Create();
	void SetPosition(int nXCoord, int nYCoord);
	void Show(bool bShow);
	bool CursorInWin(int nArea);

	void ConnectConnectionServer();

	CUITextInputBox* GetIDInputBox() const { return m_pIDInputBox; }
	CUITextInputBox* GetPassInputBox() const { return m_pPassInputBox; }
	void OnRegisterAccountResult(BYTE result);

private:
	int FirstLoad = 0;
	bool m_bRegisterMode;
	bool m_bRegisterWaiting;
	char m_szRegisterStatus[128];
	DWORD m_dwRegisterStatusColor;
	bool IsRegisterButtonHover();
	bool IsRegisterSubmitHover();
	void OpenRegisterWindow();
	void SetRegisterMode(bool bEnable);
	void UpdateInputBoxState();
	void SetRegisterStatus(const char* text, DWORD color);

protected:
	void PreRelease();
	void UpdateWhileActive(double dDeltaTick);
	void UpdateWhileShow(double dDeltaTick);
	void RenderControls();
	void RenderLoginControls();
	void RenderRegisterControls();
	void RequestLogin();
	void RequestRegisterAccount();
	void CancelLogin();
};
