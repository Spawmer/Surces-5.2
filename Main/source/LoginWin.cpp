//*****************************************************************************
// File: LoginWin.cpp
//*****************************************************************************

#include "stdafx.h"
#include "LoginWin.h"
#include "Input.h"
#include "UIMng.h"
#include "ZzzBMD.h"
#include "ZzzInfomation.h"
#include "ZzzObject.h"
#include "ZzzCharacter.h"
#include "ZzzInterface.h"
#include "ZzzOpenglUtil.h"
#include "UIControls.h"
#include "ZzzScene.h"
#include "wsclientinline.h"
#include "DSPlaySound.h"
#include "./Utilities/Log/muConsoleDebug.h"
#include "ProtocolSend.h"
#include "ServerListManager.h"
#include "Reconnect.h"
#include "./ExternalObject/leaf/regkey.h"
#include <ctype.h>
#define	LIW_ACCOUNT		0
#define	LIW_PASSWORD	1

#define LIW_OK			0
#define LIW_CANCEL		1

#define LIW_REG_ACCOUNT		0
#define LIW_REG_PASSWORD	1
#define LIW_REG_EMAIL		2
#define LIW_REG_PERSONAL	3

#define LIW_REGISTER_X	126
#define LIW_REGISTER_Y	211
#define LIW_REGISTER_W	78
#define LIW_REGISTER_H	16

#define LIW_REGISTER_INPUT_X	145
#define LIW_REGISTER_LABEL_X	48
#define LIW_REGISTER_FIELD_Y	88
#define LIW_REGISTER_FIELD_GAP	26
#define LIW_REGISTER_SUBMIT_X	118
#define LIW_REGISTER_SUBMIT_Y	190
#define LIW_REGISTER_SUBMIT_W	94
#define LIW_REGISTER_SUBMIT_H	24
#define LIW_REGISTER_STATUS_Y	218

#define CLRDW_REGISTER_GREEN	ARGB(255, 0, 255, 128)
#define CLRDW_REGISTER_RED		ARGB(255, 255, 70, 70)

extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
extern int g_iChatInputType;

static int LoginWinLogicalX(int x)
{
	return int(x / g_fScreenRate_x);
}

static int LoginWinLogicalY(int y)
{
	return int(y / g_fScreenRate_y);
}

static bool IsRegisterTextSafe(const char* text, int minLength, int maxLength)
{
	int length = (int)strlen(text);

	if(length < minLength || length > maxLength)
	{
		return false;
	}

	for(int n = 0; n < length; n++)
	{
		unsigned char ch = (unsigned char)text[n];

		if(ch <= 0x20 || ch == 0x22 || ch == 0x27)
		{
			return false;
		}
	}

	return true;
}

static bool IsRegisterEmailValid(const char* text)
{
	int length = (int)strlen(text);
	bool hasAt = false;
	bool hasDotAfterAt = false;

	if(length < 5 || length > 50)
	{
		return false;
	}

	for(int n = 0; n < length; n++)
	{
		unsigned char ch = (unsigned char)text[n];

		if(ch <= 0x20 || ch == 0x22 || ch == 0x27)
		{
			return false;
		}

		if(ch == '@')
		{
			if(hasAt || n == 0 || n == (length - 1))
			{
				return false;
			}

			hasAt = true;
		}
		else if(hasAt && ch == '.')
		{
			hasDotAfterAt = true;
		}
	}

	return (hasAt && hasDotAfterAt);
}

CLoginWin::CLoginWin()
{
	m_pIDInputBox = NULL;
	m_pPassInputBox = NULL;
	for(int i = 0; i < 4; i++)
	{
		m_pRegisterInputBox[i] = NULL;
	}
	m_bRegisterMode = false;
	m_bRegisterWaiting = false;
	m_szRegisterStatus[0] = 0;
	m_dwRegisterStatusColor = CLRDW_YELLOW;
}

CLoginWin::~CLoginWin()
{
	SAFE_DELETE(m_pIDInputBox);
	SAFE_DELETE(m_pPassInputBox);
	for(int i = 0; i < 4; i++)
	{
		SAFE_DELETE(m_pRegisterInputBox[i]);
	}
}

void CLoginWin::Create()
{
	CWin::Create(329, 245, BITMAP_LOG_IN + 7);

	m_asprInputBox[LIW_ACCOUNT].Create(156, 23, BITMAP_LOG_IN + 8);
	m_asprInputBox[LIW_PASSWORD].Create(156, 23, BITMAP_LOG_IN + 8);
	for(int i = 0; i < 4; i++)
	{
		m_asprRegisterInputBox[i].Create(156, 23, BITMAP_LOG_IN + 8);
	}

	for (int i = 0; i < 2; ++i)
	{
		m_aBtn[i].Create(54, 30, BITMAP_BUTTON + i, 3, 2, 1);
		CWin::RegisterButton(&m_aBtn[i]);
	}

	SAFE_DELETE(m_pIDInputBox);

	m_pIDInputBox = new CUITextInputBox;
	m_pIDInputBox->Init(g_hWnd, 140, 14, MAX_ID_SIZE);
	m_pIDInputBox->SetBackColor(0, 0, 0, 255);
	m_pIDInputBox->SetTextColor(255, 255, 230, 210);
	m_pIDInputBox->SetFont(g_hFixFont);
	m_pIDInputBox->SetState(UISTATE_NORMAL);
	m_pIDInputBox->SetText(m_ID);

	SAFE_DELETE(m_pPassInputBox);

	m_pPassInputBox = new CUITextInputBox;
	m_pPassInputBox->Init(g_hWnd, 140, 14, MAX_PASSWORD_SIZE, TRUE);
	m_pPassInputBox->SetBackColor(0, 0, 0, 25);
	m_pPassInputBox->SetTextColor(255, 255, 230, 210);
	m_pPassInputBox->SetFont(g_hFixFont);
	m_pPassInputBox->SetState(UISTATE_NORMAL);
	if (m_SavePassOnOff)
	{
		m_pPassInputBox->SetText(m_Pass);
	}
	m_pIDInputBox->SetTabTarget(m_pPassInputBox);
	m_pPassInputBox->SetTabTarget(m_pIDInputBox);

	const int registerMaxLength[4] = { MAX_ID_SIZE, MAX_ID_SIZE, 50, 13 };

	for(int i = 0; i < 4; i++)
	{
		SAFE_DELETE(m_pRegisterInputBox[i]);

		m_pRegisterInputBox[i] = new CUITextInputBox;
		m_pRegisterInputBox[i]->Init(g_hWnd, 140, 14, registerMaxLength[i], (i == LIW_REG_PASSWORD) ? TRUE : FALSE);
		m_pRegisterInputBox[i]->SetBackColor(0, 0, 0, (i == LIW_REG_PASSWORD) ? 25 : 255);
		m_pRegisterInputBox[i]->SetTextColor(255, 255, 230, 210);
		m_pRegisterInputBox[i]->SetFont(g_hFixFont);
		m_pRegisterInputBox[i]->SetState(UISTATE_HIDE);
	}

	m_pRegisterInputBox[LIW_REG_ACCOUNT]->SetTabTarget(m_pRegisterInputBox[LIW_REG_PASSWORD]);
	m_pRegisterInputBox[LIW_REG_PASSWORD]->SetTabTarget(m_pRegisterInputBox[LIW_REG_EMAIL]);
	m_pRegisterInputBox[LIW_REG_EMAIL]->SetTabTarget(m_pRegisterInputBox[LIW_REG_PERSONAL]);
	m_pRegisterInputBox[LIW_REG_PERSONAL]->SetTabTarget(m_pRegisterInputBox[LIW_REG_ACCOUNT]);

	this->FirstLoad = 1;
}

void CLoginWin::PreRelease()
{
	for (int i = 0; i < 2; ++i)
		m_asprInputBox[i].Release();
	for (int i = 0; i < 4; ++i)
		m_asprRegisterInputBox[i].Release();
}

void CLoginWin::SetPosition(int nXCoord, int nYCoord)
{
	CWin::SetPosition(nXCoord, nYCoord);

	m_asprInputBox[LIW_ACCOUNT].SetPosition(nXCoord + 109, nYCoord + 106);
	m_asprInputBox[LIW_PASSWORD].SetPosition(nXCoord + 109, nYCoord + 131);
	for(int i = 0; i < 4; i++)
	{
		m_asprRegisterInputBox[i].SetPosition(nXCoord + LIW_REGISTER_INPUT_X, nYCoord + LIW_REGISTER_FIELD_Y + (LIW_REGISTER_FIELD_GAP * i));
	}

	if (g_iChatInputType == 1)
	{
		m_pIDInputBox->SetPosition(int((m_asprInputBox[LIW_ACCOUNT].GetXPos() + 6) / g_fScreenRate_x),
			int((m_asprInputBox[LIW_ACCOUNT].GetYPos() + 6) / g_fScreenRate_y));

		m_pPassInputBox->SetPosition(int((m_asprInputBox[LIW_PASSWORD].GetXPos() + 6) / g_fScreenRate_x),
			int((m_asprInputBox[LIW_PASSWORD].GetYPos() + 6) / g_fScreenRate_y));

		for(int i = 0; i < 4; i++)
		{
			m_pRegisterInputBox[i]->SetPosition(int((m_asprRegisterInputBox[i].GetXPos() + 6) / g_fScreenRate_x),
				int((m_asprRegisterInputBox[i].GetYPos() + 6) / g_fScreenRate_y));
		}
	}

	m_aBtn[LIW_OK].SetPosition(nXCoord + 150, nYCoord + 178);
	m_aBtn[LIW_CANCEL].SetPosition(nXCoord + 211, nYCoord + 178);
}

void CLoginWin::Show(bool bShow)
{
	CWin::Show(bShow);

	if(!bShow)
	{
		if(CurrentProtocolState >= REQUEST_CREATE_ACCOUNT && CurrentProtocolState <= RECEIVE_CREATE_ACCOUNT_FAIL_RESIDENT)
		{
			CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
		}

		m_bRegisterMode = false;
		m_bRegisterWaiting = false;
		m_szRegisterStatus[0] = 0;
	}

	for (int i = 0; i < 2; ++i)
	{
		m_asprInputBox[i].Show(bShow && !m_bRegisterMode);
		m_aBtn[i].Show(bShow && !m_bRegisterMode);
	}

	for(int i = 0; i < 4; i++)
	{
		m_asprRegisterInputBox[i].Show(bShow && m_bRegisterMode);
	}

	UpdateInputBoxState();
}

bool CLoginWin::CursorInWin(int nArea)
{
	if (!CWin::m_bShow)
		return false;

	switch (nArea)
	{
	case WA_MOVE:
		return false;
	}

	return CWin::CursorInWin(nArea);
}

void CLoginWin::UpdateWhileActive(double dDeltaTick)
{
	CInput& rInput = CInput::Instance();

	if(m_bRegisterMode)
	{
		if (this->IsRegisterSubmitHover() && MouseLButtonPush)
		{
			MouseLButtonPush = false;
			MouseUpdateTime = 0;
			MouseUpdateTimeMax = 6;
			::PlayBuffer(SOUND_CLICK01);
			RequestRegisterAccount();
		}
		else if (CInput::Instance().IsKeyDown(VK_RETURN))
		{
			::PlayBuffer(SOUND_CLICK01);
			RequestRegisterAccount();
		}
		else if (CInput::Instance().IsKeyDown(VK_ESCAPE))
		{
			::PlayBuffer(SOUND_CLICK01);
			SetRegisterMode(false);
		}

		return;
	}

	if (m_aBtn[LIW_OK].IsClick())
		RequestLogin();
	else if (m_aBtn[LIW_CANCEL].IsClick())
		CancelLogin();
	else if (this->IsRegisterButtonHover() && MouseLButtonPush)
	{
		MouseLButtonPush = false;
		MouseUpdateTime = 0;
		MouseUpdateTimeMax = 6;
		::PlayBuffer(SOUND_CLICK01);
		this->OpenRegisterWindow();
	}
	else if (CInput::Instance().IsKeyDown(VK_RETURN))
	{
		::PlayBuffer(SOUND_CLICK01);
		RequestLogin();
	}
	else if (CInput::Instance().IsKeyDown(VK_ESCAPE))
	{
		::PlayBuffer(SOUND_CLICK01);
		CancelLogin();
		CUIMng::Instance().SetSysMenuWinShow(false);
	}
}

void CLoginWin::UpdateWhileShow(double dDeltaTick)
{
	if(m_bRegisterMode)
	{
		for(int i = 0; i < 4; i++)
		{
			m_pRegisterInputBox[i]->DoAction();
		}
	}
	else
	{
		m_pIDInputBox->DoAction();
		m_pPassInputBox->DoAction();
	}
}

void CLoginWin::RenderControls()
{
	if(m_bRegisterMode)
	{
		RenderRegisterControls();
		return;
	}

	RenderLoginControls();
}

void CLoginWin::RenderLoginControls()
{

	if (this->FirstLoad == 1)
	{
		if (strlen(m_ID) > 0)
			CUIMng::Instance().m_LoginWin.GetPassInputBox()->GiveFocus();
		else
			CUIMng::Instance().m_LoginWin.GetIDInputBox()->GiveFocus();
		this->FirstLoad = 0;
	}

	CWin::RenderButtons();

	for (int i = 0; i < 2; ++i)
		m_asprInputBox[i].Render();

	m_pIDInputBox->Render();
	m_pPassInputBox->Render();

	g_pRenderText->SetFont(g_hFixFont);
	g_pRenderText->SetBgColor(0);
	g_pRenderText->SetTextColor(CLRDW_WHITE);
	g_pRenderText->RenderText(int((CWin::GetXPos() + 30) / g_fScreenRate_x),
		int((CWin::GetYPos() + 113) / g_fScreenRate_y), GlobalText[450]);
	g_pRenderText->RenderText(int((CWin::GetXPos() + 30) / g_fScreenRate_x),
		int((CWin::GetYPos() + 139) / g_fScreenRate_y), GlobalText[451]);

	unicode::t_char szServerName[MAX_TEXT_LENGTH];

	const char* apszGlobalText[4]
		= { GlobalText[461], GlobalText[460], GlobalText[3130], GlobalText[3131] };
	sprintf(szServerName, apszGlobalText[g_ServerListManager->GetNonPVPInfo()],
		g_ServerListManager->GetSelectServerName(), g_ServerListManager->GetSelectServerIndex());

	g_pRenderText->RenderText(int((CWin::GetXPos() + 111) / g_fScreenRate_x),
		int((CWin::GetYPos() + 80) / g_fScreenRate_y), szServerName);


	if (g_pBCustomMenuInfo->RenderCheckBoxMini(int((CWin::GetXPos() + 124) / g_fScreenRate_x),
		int((CWin::GetYPos() + 158) / g_fScreenRate_y), 0xFFFFFFFF, m_SavePassOnOff == 1 ? TRUE : FALSE, "Save password"))
	{
		m_SavePassOnOff ^= 1;

	}

	const int registerX = CWin::GetXPos() + LIW_REGISTER_X;
	const int registerY = CWin::GetYPos() + LIW_REGISTER_Y;
	const bool registerHover = this->IsRegisterButtonHover();

	g_pRenderText->SetFont(g_hFontBold);
	g_pRenderText->SetBgColor(0);
	g_pRenderText->SetTextColor(registerHover ? CLRDW_YELLOW : CLRDW_WHITE);
	g_pRenderText->RenderText(LoginWinLogicalX(registerX),
		LoginWinLogicalY(registerY), "Registro", LIW_REGISTER_W, 0, RT3_SORT_CENTER);

	if(registerHover)
	{
		g_pRenderText->SetFont(g_hFixFont);
		g_pRenderText->SetTextColor(CLRDW_BR_GRAY);
		g_pRenderText->RenderText(LoginWinLogicalX(registerX),
			LoginWinLogicalY(registerY + 12), "Crear cuenta", LIW_REGISTER_W, 0, RT3_SORT_CENTER);
	}
}

bool CLoginWin::IsRegisterButtonHover()
{
	if(!CWin::m_bShow)
	{
		return false;
	}

	return (::CheckMouseIn(LoginWinLogicalX(CWin::GetXPos() + LIW_REGISTER_X),
		LoginWinLogicalY(CWin::GetYPos() + LIW_REGISTER_Y),
		LIW_REGISTER_W,
		LIW_REGISTER_H) != FALSE);
}

bool CLoginWin::IsRegisterSubmitHover()
{
	if(!CWin::m_bShow || !m_bRegisterMode || m_bRegisterWaiting)
	{
		return false;
	}

	return (::CheckMouseIn(LoginWinLogicalX(CWin::GetXPos() + LIW_REGISTER_SUBMIT_X),
		LoginWinLogicalY(CWin::GetYPos() + LIW_REGISTER_SUBMIT_Y),
		LIW_REGISTER_SUBMIT_W,
		LIW_REGISTER_SUBMIT_H) != FALSE);
}

void CLoginWin::OpenRegisterWindow()
{
	SetRegisterMode(true);

	if(CurrentProtocolState != RECEIVE_JOIN_SERVER_SUCCESS)
	{
		SetRegisterStatus("Espere la conexi\xF3n con el servidor.", CLRDW_YELLOW);
	}
}

void CLoginWin::SetRegisterMode(bool bEnable)
{
	m_bRegisterMode = bEnable;
	m_bRegisterWaiting = false;
	m_szRegisterStatus[0] = 0;
	m_dwRegisterStatusColor = CLRDW_YELLOW;

	if(!bEnable && CurrentProtocolState >= REQUEST_CREATE_ACCOUNT && CurrentProtocolState <= RECEIVE_CREATE_ACCOUNT_FAIL_RESIDENT)
	{
		CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;
	}

	for (int i = 0; i < 2; ++i)
	{
		m_asprInputBox[i].Show(CWin::m_bShow && !m_bRegisterMode);
		m_aBtn[i].Show(CWin::m_bShow && !m_bRegisterMode);
	}

	for(int i = 0; i < 4; i++)
	{
		m_asprRegisterInputBox[i].Show(CWin::m_bShow && m_bRegisterMode);
	}

	if(m_bRegisterMode)
	{
		char szID[MAX_ID_SIZE + 1] = { 0 };
		char szPass[MAX_ID_SIZE + 1] = { 0 };

		m_pIDInputBox->GetText(szID, sizeof(szID));
		m_pPassInputBox->GetText(szPass, sizeof(szPass));

		m_pRegisterInputBox[LIW_REG_ACCOUNT]->SetText(szID);
		m_pRegisterInputBox[LIW_REG_PASSWORD]->SetText(szPass);
	}

	UpdateInputBoxState();

	if(CWin::m_bShow)
	{
		if(m_bRegisterMode)
		{
			m_pRegisterInputBox[LIW_REG_ACCOUNT]->GiveFocus(TRUE);
		}
		else if(strlen(m_ID) > 0)
		{
			m_pPassInputBox->GiveFocus(TRUE);
		}
		else
		{
			m_pIDInputBox->GiveFocus(TRUE);
		}
	}
}

void CLoginWin::UpdateInputBoxState()
{
	if(!m_pIDInputBox || !m_pPassInputBox)
	{
		return;
	}

	if(!CWin::m_bShow)
	{
		m_pIDInputBox->SetState(UISTATE_HIDE);
		m_pPassInputBox->SetState(UISTATE_HIDE);

		for(int i = 0; i < 4; i++)
		{
			if(m_pRegisterInputBox[i])
			{
				m_pRegisterInputBox[i]->SetState(UISTATE_HIDE);
			}
		}

		return;
	}

	m_pIDInputBox->SetState(m_bRegisterMode ? UISTATE_HIDE : UISTATE_NORMAL);
	m_pPassInputBox->SetState(m_bRegisterMode ? UISTATE_HIDE : UISTATE_NORMAL);

	for(int i = 0; i < 4; i++)
	{
		m_pRegisterInputBox[i]->SetState(m_bRegisterMode ? UISTATE_NORMAL : UISTATE_HIDE);
	}
}

void CLoginWin::SetRegisterStatus(const char* text, DWORD color)
{
	strncpy_s(m_szRegisterStatus, text, sizeof(m_szRegisterStatus) - 1);
	m_dwRegisterStatusColor = color;
}

void CLoginWin::RenderRegisterControls()
{
	static const char* registerLabels[4] =
	{
		"Cuenta:",
		"Contrase\xF1""a:",
		"Correo electr\xF3nico:",
		"Identificaci\xF3n personal:"
	};

	for (int i = 0; i < 4; ++i)
	{
		m_asprRegisterInputBox[i].Render();
	}

	for (int i = 0; i < 4; ++i)
	{
		m_pRegisterInputBox[i]->Render();
	}

	g_pRenderText->SetBgColor(0);
	g_pRenderText->SetFont(g_hFontBold);
	g_pRenderText->SetTextColor(CLRDW_YELLOW);
	g_pRenderText->RenderText(LoginWinLogicalX(CWin::GetXPos()),
		LoginWinLogicalY(CWin::GetYPos() + 33), "Registro de Cuenta", CWin::GetWidth(), 0, RT3_SORT_CENTER);

	g_pRenderText->SetFont(g_hFixFont);
	g_pRenderText->SetTextColor(CLRDW_WHITE);

	for (int i = 0; i < 4; ++i)
	{
		g_pRenderText->RenderText(LoginWinLogicalX(CWin::GetXPos() + LIW_REGISTER_LABEL_X),
			LoginWinLogicalY(CWin::GetYPos() + LIW_REGISTER_FIELD_Y + 7 + (LIW_REGISTER_FIELD_GAP * i)),
			registerLabels[i]);
	}

	const int submitX = CWin::GetXPos() + LIW_REGISTER_SUBMIT_X;
	const int submitY = CWin::GetYPos() + LIW_REGISTER_SUBMIT_Y;
	const int submitLogicalX = LoginWinLogicalX(submitX);
	const int submitLogicalY = LoginWinLogicalY(submitY);
	const bool submitHover = IsRegisterSubmitHover();

	EnableAlphaTest(true);
	glColor4f(submitHover ? 0.35f : 0.18f, submitHover ? 0.35f : 0.18f, submitHover ? 0.35f : 0.18f, 0.85f);
	RenderColor((float)submitLogicalX, (float)submitLogicalY, (float)LIW_REGISTER_SUBMIT_W, (float)LIW_REGISTER_SUBMIT_H, 0.0f, 0);
	EndRenderColor();
	EnableAlphaTest(false);

	g_pRenderText->SetFont(g_hFontBold);
	g_pRenderText->SetBgColor(0);
	g_pRenderText->SetTextColor(m_bRegisterWaiting ? CLRDW_BR_GRAY : CLRDW_WHITE);
	g_pRenderText->RenderText(submitLogicalX,
		LoginWinLogicalY(submitY + 7), "\xA1Registrado!", LIW_REGISTER_SUBMIT_W, 0, RT3_SORT_CENTER);

	if(m_szRegisterStatus[0] != 0)
	{
		g_pRenderText->SetFont(g_hFixFont);
		g_pRenderText->SetTextColor(m_dwRegisterStatusColor);
		g_pRenderText->RenderText(LoginWinLogicalX(CWin::GetXPos() + 25),
			LoginWinLogicalY(CWin::GetYPos() + LIW_REGISTER_STATUS_Y), m_szRegisterStatus, CWin::GetWidth() - 50, 0, RT3_SORT_CENTER);
	}
}

void CLoginWin::RequestRegisterAccount()
{
	if(m_bRegisterWaiting)
	{
		return;
	}

	if(CurrentProtocolState != RECEIVE_JOIN_SERVER_SUCCESS)
	{
		SetRegisterStatus("Espere la conexi\xF3n con el servidor.", CLRDW_REGISTER_RED);
		return;
	}

	char szID[MAX_ID_SIZE + 1] = { 0 };
	char szPass[MAX_ID_SIZE + 1] = { 0 };
	char szEmail[51] = { 0 };
	char szPersonal[14] = { 0 };

	m_pRegisterInputBox[LIW_REG_ACCOUNT]->GetText(szID, sizeof(szID));
	m_pRegisterInputBox[LIW_REG_PASSWORD]->GetText(szPass, sizeof(szPass));
	m_pRegisterInputBox[LIW_REG_EMAIL]->GetText(szEmail, sizeof(szEmail));
	m_pRegisterInputBox[LIW_REG_PERSONAL]->GetText(szPersonal, sizeof(szPersonal));

	if(!IsRegisterTextSafe(szID, 4, MAX_ID_SIZE))
	{
		SetRegisterStatus("Cuenta inv\xE1lida. Use 4 a 10 caracteres.", CLRDW_REGISTER_RED);
		m_pRegisterInputBox[LIW_REG_ACCOUNT]->GiveFocus(TRUE);
		return;
	}

	if(!IsRegisterTextSafe(szPass, 4, MAX_ID_SIZE))
	{
		SetRegisterStatus("Contrase\xF1""a inv\xE1lida. Use 4 a 10 caracteres.", CLRDW_REGISTER_RED);
		m_pRegisterInputBox[LIW_REG_PASSWORD]->GiveFocus(TRUE);
		return;
	}

	if(!IsRegisterEmailValid(szEmail))
	{
		SetRegisterStatus("Correo electr\xF3nico inv\xE1lido.", CLRDW_REGISTER_RED);
		m_pRegisterInputBox[LIW_REG_EMAIL]->GiveFocus(TRUE);
		return;
	}

	if(!IsRegisterTextSafe(szPersonal, 4, 13))
	{
		SetRegisterStatus("Identificaci\xF3n personal inv\xE1lida.", CLRDW_REGISTER_RED);
		m_pRegisterInputBox[LIW_REG_PERSONAL]->GiveFocus(TRUE);
		return;
	}

	CStreamPacketEngine spe;
	spe.Init(0xC1, 0xF1);
	BYTE byData = (BYTE)0x12;
	spe.AddData(&byData, sizeof(BYTE), FALSE);

	char sendID[MAX_ID_SIZE] = { 0 };
	char sendPass[MAX_ID_SIZE] = { 0 };
	char sendName[MAX_ID_SIZE] = { 0 };
	char sendPersonal[13] = { 0 };
	char sendQuiz[30] = { 0 };
	char sendAnswer[30] = { 0 };
	char sendPhone[20] = { 0 };
	char sendEmail[50] = { 0 };

	strncpy(sendID, szID, MAX_ID_SIZE);
	strncpy(sendPass, szPass, MAX_ID_SIZE);
	strncpy(sendName, szID, MAX_ID_SIZE);
	strncpy(sendPersonal, szPersonal, sizeof(sendPersonal));
	strncpy(sendEmail, szEmail, sizeof(sendEmail));

	BuxConvert((BYTE*)sendID, MAX_ID_SIZE);
	BuxConvert((BYTE*)sendPass, MAX_ID_SIZE);
	BuxConvert((BYTE*)sendPersonal, sizeof(sendPersonal));

	spe.AddData(sendID, MAX_ID_SIZE, FALSE);
	spe.AddData(sendPass, MAX_ID_SIZE, FALSE);
	spe.AddData(sendName, MAX_ID_SIZE, FALSE);
	spe.AddData(sendPersonal, sizeof(sendPersonal), FALSE);
	spe.AddData(sendQuiz, sizeof(sendQuiz), FALSE);
	spe.AddData(sendAnswer, sizeof(sendAnswer), FALSE);
	spe.AddData(sendPhone, sizeof(sendPhone), FALSE);
	spe.AddData(sendEmail, sizeof(sendEmail), FALSE);
	spe.Send(FALSE);

	m_bRegisterWaiting = true;
	SetRegisterStatus("Registrando cuenta...", CLRDW_YELLOW);
	CurrentProtocolState = REQUEST_CREATE_ACCOUNT;
}

void CLoginWin::OnRegisterAccountResult(BYTE result)
{
	m_bRegisterWaiting = false;
	CurrentProtocolState = RECEIVE_JOIN_SERVER_SUCCESS;

	switch(result)
	{
	case 0x01:
	{
		char szID[MAX_ID_SIZE + 1] = { 0 };
		char szPass[MAX_ID_SIZE + 1] = { 0 };

		m_pRegisterInputBox[LIW_REG_ACCOUNT]->GetText(szID, sizeof(szID));
		m_pRegisterInputBox[LIW_REG_PASSWORD]->GetText(szPass, sizeof(szPass));

		m_pIDInputBox->SetText(szID);
		m_pPassInputBox->SetText(szPass);
		SetRegisterStatus("Cuenta creada. ESC para volver.", CLRDW_REGISTER_GREEN);
		break;
	}
	case 0x00:
		SetRegisterStatus("La cuenta ya existe.", CLRDW_REGISTER_RED);
		m_pRegisterInputBox[LIW_REG_ACCOUNT]->GiveFocus(TRUE);
		break;
	case 0x02:
		SetRegisterStatus("Identificaci\xF3n personal inv\xE1lida.", CLRDW_REGISTER_RED);
		m_pRegisterInputBox[LIW_REG_PERSONAL]->GiveFocus(TRUE);
		break;
	case 0x03:
		SetRegisterStatus("Datos inv\xE1lidos.", CLRDW_REGISTER_RED);
		break;
	default:
		SetRegisterStatus("Error al registrar. Revise JoinServer/DB.", CLRDW_REGISTER_RED);
		break;
	}
}

void CLoginWin::RequestLogin()
{
	if (CurrentProtocolState == REQUEST_JOIN_SERVER)
		return;

	CUIMng::Instance().HideWin(this);

	char szID[MAX_ID_SIZE + 1] = { 0, };
	char szPass[MAX_PASSWORD_SIZE + 1] = { 0, };
	m_pIDInputBox->GetText(szID, MAX_ID_SIZE + 1);
	m_pPassInputBox->GetText(szPass, MAX_PASSWORD_SIZE + 1);

	if (unicode::_strlen(szID) <= 0)
		CUIMng::Instance().PopUpMsgWin(MESSAGE_INPUT_ID);
	else if (unicode::_strlen(szPass) <= 0)
		CUIMng::Instance().PopUpMsgWin(MESSAGE_INPUT_PASSWORD);
	else
	{
		if (CurrentProtocolState == RECEIVE_JOIN_SERVER_SUCCESS)
		{
#if(UseReconnect)
			memcpy(g_pReconnect->s_Data.ReconnectAccount, szID, 11);  //Add
			memcpy(g_pReconnect->s_Data.ReconnectPassword, szPass, 11);  //Add
#endif
			g_ConsoleDebug->Write(MCD_NORMAL, "Login with the following account: %s", szID);

			g_ErrorReport.Write("> Login Request.\r\n");
			g_ErrorReport.Write("> Try to Login \"%s\"\r\n", szID);
			// SendRequestLogIn()

#ifdef NEW_PROTOCOL_SYSTEM
			gProtocolSend.SendRequestLogInNew(szID, szPass);
#else
			SendRequestLogIn(szID, szPass);
#endif

			leaf::CRegKey regkey;
			regkey.SetKey(leaf::CRegKey::_HKEY_CURRENT_USER, "SOFTWARE\\Webzen\\Mu\\Config");
			regkey.WriteDword("SavePass", m_SavePassOnOff);
			if (m_SavePassOnOff)
			{
				regkey.WriteString("ID", szID);
				regkey.WriteString("PW", szPass);
			}
			else
			{
				regkey.WriteString("PW", "");
			}
		}
	}
}

void CLoginWin::CancelLogin()
{
	ConnectConnectionServer();
	CUIMng::Instance().HideWin(this);
}

void CLoginWin::ConnectConnectionServer()
{
#ifdef NEW_PROTOCOL_SYSTEM
	gProtocolSend.DisconnectServer();
#endif

	LogIn = 0;
	CurrentProtocolState = REQUEST_JOIN_SERVER;
	CreateSocket(szServerIpAddress, g_ServerPort);
}
