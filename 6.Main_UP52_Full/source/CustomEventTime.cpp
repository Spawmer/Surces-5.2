#include "stdafx.h"
#include "CustomEventTime.h"
#include "CBInterface.h"
#include "NewUISystem.h"
#include "Other.h"
#include "Protect.h"
#include "UIControls.h"
#include "Util.h"
#include "wsclientinline.h"
#include <fstream>
#include <string>

SauEventTime gSauEventTime;

static HFONT GetSauEventTextFont()
{
	static HFONT s_Font = NULL;

	if(s_Font == NULL)
	{
		s_Font = CreateFont(15,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,NONANTIALIASED_QUALITY,DEFAULT_PITCH | FF_DONTCARE,"Arial");
	}

	return (s_Font != NULL) ? s_Font : g_hFont;
}

static DWORD MakeSauEventTextColor(BYTE red,BYTE green,BYTE blue,BYTE alpha = 255)
{
	// SEASON3B::TextDraw splits this DWORD and forwards it to
	// SetTextColor(red, green, blue, alpha), so the packed order is RGBA.
	return ((DWORD)red << 24) | ((DWORD)green << 16) | ((DWORD)blue << 8) | (DWORD)alpha;
}

static BYTE SauEventFloatColorToByte(float value)
{
	if(value < 0.0f)
	{
		return 0;
	}

	if(value <= 1.0f)
	{
		return (BYTE)(value * 255.0f);
	}

	if(value <= 10.0f)
	{
		return (BYTE)((value / 10.0f) * 255.0f);
	}

	if(value > 255.0f)
	{
		return 255;
	}

	return (BYTE)value;
}

static DWORD MakeSauEventPageColor(const EVENT_TIME_PAGE_INFO* pageInfo,DWORD defaultColor)
{
	if(pageInfo == 0)
	{
		return defaultColor;
	}

	return MakeSauEventTextColor(
		SauEventFloatColorToByte(pageInfo->ColorR),
		SauEventFloatColorToByte(pageInfo->ColorG),
		SauEventFloatColorToByte(pageInfo->ColorB));
}

static std::string TrimEventTimeText(const std::string& text)
{
	size_t first = text.find_first_not_of(" \t\r\n");

	if(first == std::string::npos)
	{
		return "";
	}

	size_t last = text.find_last_not_of(" \t\r\n");
	return text.substr(first,(last-first)+1);
}

static bool ExtractQuotedText(const std::string& line,std::string& before,std::string& text,std::string& after)
{
	size_t begin = line.find('"');

	if(begin == std::string::npos)
	{
		return false;
	}

	size_t end = line.find('"',begin+1);

	if(end == std::string::npos)
	{
		return false;
	}

	before = TrimEventTimeText(line.substr(0,begin));
	text = line.substr(begin+1,end-begin-1);
	after = TrimEventTimeText(line.substr(end+1));
	return true;
}

SauEventTime::SauEventTime()
{
	this->Init();
}

SauEventTime::~SauEventTime()
{
}

void SauEventTime::Init()
{
	this->m_ListEventTime.clear();
	this->m_ListItemBag.clear();
	this->m_EventNameInfo.clear();
	this->m_PageInfo.clear();
	this->m_TooltipLinkInfo.clear();
	this->m_TooltipTextInfo.clear();
	this->m_CurrentPage = 1;
	this->m_Loaded = false;
	this->m_Tick = GetTickCount();
}

void SauEventTime::Load()
{
	if(this->m_Loaded != false)
	{
		return;
	}

	this->LoadEncoded(gProtect.m_TextInfo.EventTimeNameInfo,gProtect.m_TextInfo.EventTimeNameCount,
		gProtect.m_TextInfo.EventTimePageInfo,gProtect.m_TextInfo.EventTimePageCount,
		gProtect.m_TextInfo.EventTimeTooltipLinkInfo,gProtect.m_TextInfo.EventTimeTooltipLinkCount,
		gProtect.m_TextInfo.EventTimeTooltipTextInfo,gProtect.m_TextInfo.EventTimeTooltipTextCount);
}

void SauEventTime::ReloadEncoded()
{
	this->m_Loaded = false;
	this->Load();
}

void SauEventTime::LoadEncoded(EVENT_TIME_NAME_INFO* nameInfo,int nameCount,EVENT_TIME_PAGE_INFO* pageInfo,int pageCount,EVENT_TIME_TOOLTIP_LINK_INFO* linkInfo,int linkCount,EVENT_TIME_TOOLTIP_TEXT_INFO* textInfo,int textCount)
{
	this->m_EventNameInfo.clear();
	this->m_PageInfo.clear();
	this->m_TooltipLinkInfo.clear();
	this->m_TooltipTextInfo.clear();

	nameCount = min(max(nameCount,0),MAX_EVENT_TIME_NAME_INFO);
	pageCount = min(max(pageCount,0),MAX_EVENT_TIME_PAGE_INFO);
	linkCount = min(max(linkCount,0),MAX_EVENT_TIME_TOOLTIP_LINK_INFO);
	textCount = min(max(textCount,0),MAX_EVENT_TIME_TOOLTIP_TEXT_INFO);

	for(int n=0;n < nameCount;n++)
	{
		if(nameInfo[n].Type < 0 || nameInfo[n].Name[0] == 0)
		{
			continue;
		}

		this->m_EventNameInfo.push_back(nameInfo[n]);
	}

	for(int n=0;n < pageCount;n++)
	{
		if(pageInfo[n].Page < 1 || pageInfo[n].Title[0] == 0)
		{
			continue;
		}

		this->m_PageInfo.push_back(pageInfo[n]);
	}

	for(int n=0;n < linkCount;n++)
	{
		if(linkInfo[n].Type < 0 || linkInfo[n].TooltipIndex < 0)
		{
			continue;
		}

		this->m_TooltipLinkInfo.push_back(linkInfo[n]);
	}

	for(int n=0;n < textCount;n++)
	{
		if(textInfo[n].TooltipIndex < 0)
		{
			continue;
		}

		this->m_TooltipTextInfo.push_back(textInfo[n]);
	}

	this->m_Loaded = true;
}

void SauEventTime::Load(char* path)
{
	this->m_EventNameInfo.clear();
	this->m_PageInfo.clear();
	this->m_TooltipLinkInfo.clear();
	this->m_TooltipTextInfo.clear();

	std::ifstream file(path);

	if(file.is_open() == false)
	{
		this->m_Loaded = true;
		return;
	}

	int section = -1;
	std::string line;

	while(std::getline(file,line))
	{
		size_t comment = line.find("//");

		if(comment != std::string::npos)
		{
			line.erase(comment);
		}

		line = TrimEventTimeText(line);

		if(line.empty() != false)
		{
			continue;
		}

		if(_stricmp(line.c_str(),"end") == 0)
		{
			section = -1;
			continue;
		}

		if(section == -1)
		{
			int value = -1;

			if(sscanf_s(line.c_str(),"%d",&value) == 1 && value >= 0 && value <= 3)
			{
				section = value;
			}

			continue;
		}

		if(section == 0)
		{
			std::string before;
			std::string text;
			std::string after;

			if(ExtractQuotedText(line,before,text,after) == false)
			{
				continue;
			}

			EVENT_TIME_NAME_INFO info = { 0 };

			if(sscanf_s(before.c_str(),"%d %d",&info.Type,&info.Index) != 2)
			{
				continue;
			}

			strncpy_s(info.Name,text.c_str(),sizeof(info.Name)-1);
			this->m_EventNameInfo.push_back(info);
		}
		else if(section == 1)
		{
			std::string before;
			std::string text;
			std::string after;

			if(ExtractQuotedText(line,before,text,after) == false)
			{
				continue;
			}

			EVENT_TIME_PAGE_INFO info = { 0 };

			if(sscanf_s(before.c_str(),"%d",&info.Page) != 1)
			{
				continue;
			}

			sscanf_s(after.c_str(),"%f %f %f",&info.ColorR,&info.ColorG,&info.ColorB);
			strncpy_s(info.Title,text.c_str(),sizeof(info.Title)-1);
			this->m_PageInfo.push_back(info);
		}
		else if(section == 2)
		{
			EVENT_TIME_TOOLTIP_LINK_INFO info = { 0 };

			if(sscanf_s(line.c_str(),"%d %d %d",&info.Type,&info.Index,&info.TooltipIndex) != 3)
			{
				continue;
			}

			this->m_TooltipLinkInfo.push_back(info);
		}
		else if(section == 3)
		{
			std::string before;
			std::string text;
			std::string after;

			if(ExtractQuotedText(line,before,text,after) == false)
			{
				continue;
			}

			EVENT_TIME_TOOLTIP_TEXT_INFO info = { 0 };

			if(sscanf_s(before.c_str(),"%d %d %d",&info.TooltipIndex,&info.Color,&info.Bold) != 3)
			{
				continue;
			}

			strncpy_s(info.Text,text.c_str(),sizeof(info.Text)-1);
			this->m_TooltipTextInfo.push_back(info);
		}
	}

	this->m_Loaded = true;
}

const char* SauEventTime::GetEventName(int type,int index)
{
	for(std::vector<EVENT_TIME_NAME_INFO>::iterator it = this->m_EventNameInfo.begin(); it != this->m_EventNameInfo.end(); ++it)
	{
		if(it->Type == type && it->Index == index)
		{
			return it->Name;
		}
	}

	static char name[64];
	wsprintf(name,"Event %d/%d",type,index);
	return name;
}

const EVENT_TIME_PAGE_INFO* SauEventTime::GetPageInfo(int page)
{
	for(std::vector<EVENT_TIME_PAGE_INFO>::iterator it = this->m_PageInfo.begin(); it != this->m_PageInfo.end(); ++it)
	{
		if(it->Page == page)
		{
			return &(*it);
		}
	}

	return 0;
}

int SauEventTime::GetTooltipIndex(int type,int index)
{
	for(std::vector<EVENT_TIME_TOOLTIP_LINK_INFO>::iterator it = this->m_TooltipLinkInfo.begin(); it != this->m_TooltipLinkInfo.end(); ++it)
	{
		if(it->Type == type && it->Index == index)
		{
			return it->TooltipIndex;
		}
	}

	return -1;
}

int SauEventTime::GetMaxPage()
{
	int maxPage = 1;

	for(std::vector<SendEventTime>::iterator it = this->m_ListEventTime.begin(); it != this->m_ListEventTime.end(); ++it)
	{
		if(it->Page > maxPage)
		{
			maxPage = it->Page;
		}
	}

	for(std::vector<EVENT_TIME_PAGE_INFO>::iterator it = this->m_PageInfo.begin(); it != this->m_PageInfo.end(); ++it)
	{
		if(it->Page > maxPage)
		{
			maxPage = it->Page;
		}
	}

	return maxPage;
}

DWORD SauEventTime::GetTooltipColor(int color)
{
	switch(color)
	{
		case 0:
			return MakeSauEventTextColor(255,255,255);
		case 1:
			return MakeSauEventTextColor(120,170,255);
		case 2:
			return MakeSauEventTextColor(255,70,70);
		case 3:
			return MakeSauEventTextColor(255,189,25);
		case 4:
			return MakeSauEventTextColor(0,225,139);
		case 5:
			return MakeSauEventTextColor(36,242,252);
		case 6:
			return MakeSauEventTextColor(255,105,25);
		case 7:
			return MakeSauEventTextColor(180,180,180);
		case 8:
			return MakeSauEventTextColor(190,110,255);
		case 9:
			return MakeSauEventTextColor(255,255,0);
		case 10:
			return MakeSauEventTextColor(235,235,235);
		case 11:
			return MakeSauEventTextColor(90,210,255);
		case 12:
			return MakeSauEventTextColor(36,242,252);
		case 13:
			return MakeSauEventTextColor(255,105,25);
		case 14:
			return MakeSauEventTextColor(0,225,139);
		case 15:
			return MakeSauEventTextColor(225,95,45);
		case 16:
			return MakeSauEventTextColor(255,189,25);
		case 17:
			return MakeSauEventTextColor(0,225,139);
		case 18:
			return MakeSauEventTextColor(255,189,25);
		default:
			return MakeSauEventTextColor(255,255,255);
	}
}

DWORD SauEventTime::GetTimeColor(int time)
{
	if(time < 0)
	{
		return MakeSauEventTextColor(255,105,25);
	}

	if(time == 0 || time < 300)
	{
		return MakeSauEventTextColor(0,225,139);
	}

	return MakeSauEventTextColor(255,255,0);
}

const char* SauEventTime::FormatTime(int time)
{
	static char text[32];

	if(time == 0)
	{
		wsprintf(text,"Available");
		return text;
	}

	if(time < 0)
	{
		wsprintf(text,"Inactive");
		return text;
	}

	int hours = time / 3600;
	int minutes = (time / 60) % 60;
	int seconds = time % 60;

	if(hours > 23)
	{
		wsprintf(text,"%d day%s %02d:%02d",(hours/24),((hours/24) == 1) ? "" : "s",hours%24,minutes);
	}
	else
	{
		wsprintf(text,"%02d:%02d:%02d",hours,minutes,seconds);
	}

	return text;
}

void SauEventTime::OpenSauEvent()
{
	if((GetTickCount() - gInterface.Data[eSauNewEvent].EventTick) <= 300)
	{
		return;
	}

	gInterface.Data[eSauNewEvent].EventTick = GetTickCount();

	if(gInterface.Data[eSauNewEvent].OnShow != false)
	{
		gInterface.Data[eSauNewEvent].OnShow = false;
		return;
	}

	this->Load();

	XULY_CGPACKET pMsg;
	pMsg.header.set(0xD7,0x41,sizeof(pMsg));
	pMsg.ThaoTac = 111;

	DataSend((LPBYTE)&pMsg,pMsg.header.size);
}

void SauEventTime::UpdateTime()
{
	if((GetTickCount() - this->m_Tick) <= 1000)
	{
		return;
	}

	for(std::vector<SendEventTime>::iterator it = this->m_ListEventTime.begin(); it != this->m_ListEventTime.end(); ++it)
	{
		if(it->Time > 0)
		{
			it->Time--;
		}
	}

	this->m_Tick = GetTickCount();
}

void SauEventTime::DrawTooltip(float x,float y,int tooltipIndex)
{
	if(tooltipIndex < 0)
	{
		return;
	}

	int lineCount = 0;

	for(std::vector<EVENT_TIME_TOOLTIP_TEXT_INFO>::iterator it = this->m_TooltipTextInfo.begin(); it != this->m_TooltipTextInfo.end(); ++it)
	{
		if(it->TooltipIndex == tooltipIndex)
		{
			lineCount++;
		}
	}

	if(lineCount <= 0)
	{
		return;
	}

	float width = 235.0f;
	float lineHeight = 16.0f;
	float height = (float)(22 + (lineCount * lineHeight));

	if(height > 360.0f)
	{
		height = 360.0f;
	}

	if(x < 3.0f)
	{
		x = 3.0f;
	}

	if((y + height) > (MAX_WIN_HEIGHT - 55))
	{
		y = (MAX_WIN_HEIGHT - 55) - height;
	}

	if(y < 3.0f)
	{
		y = 3.0f;
	}

	g_pBCustomMenuInfo->RenderToolTipItem(x,y,width,height,0x000000C0,0,0);

	int drawLine = 0;

	for(std::vector<EVENT_TIME_TOOLTIP_TEXT_INFO>::iterator it = this->m_TooltipTextInfo.begin(); it != this->m_TooltipTextInfo.end(); ++it)
	{
		if(it->TooltipIndex != tooltipIndex)
		{
			continue;
		}

		if(drawLine >= 20)
		{
			break;
		}

		DWORD color = this->GetTooltipColor(it->Color);
		HFONT font = (it->Bold != 0) ? g_hFontBold : GetSauEventTextFont();
		SEASON3B::TextDraw(font,(int)x+9,(int)(y+9+(drawLine*lineHeight)),color,0x0,(int)width-18,0,3,"%s",it->Text);
		drawLine++;
	}
}

void SauEventTime::DrawSauEventTime()
{
	float WindowW = 235.0f;
	float WindowH = 505.0f;
	float StartX = MAX_WIN_WIDTH - WindowW - 7.0f;
	float StartY = 3.0f;

	if(StartX < 0.0f)
	{
		StartX = (MAX_WIN_WIDTH/2) - (WindowW/2);
	}

	g_pBCustomMenuInfo->gDrawWindowCustom(&StartX,&StartY,WindowW,WindowH,eSauNewEvent,"Informaci\xF3n de la lista de eventos");

	if(gInterface.Data[eSauNewEvent].OnShow == false)
	{
		gInterface.Data[eSauNewEvent].X = StartX;
		return;
	}

	this->Load();
	this->UpdateTime();

	EnableAlphaTest(true);
	glColor3f(1.0f,1.0f,1.0f);

	float titleY = StartY + 51.0f;
	float headerY = StartY + 96.0f;
	float rowX = StartX + 18.0f;
	float rowY = StartY + 119.0f;
	float rowW = WindowW - 31.0f;
	float rowH = 16.0f;
	float rowStep = 18.0f;
	int visibleRows = 13;

	int maxPage = this->GetMaxPage();

	if(this->m_CurrentPage < 1)
	{
		this->m_CurrentPage = 1;
	}

	if(this->m_CurrentPage > maxPage)
	{
		this->m_CurrentPage = maxPage;
	}

	const EVENT_TIME_PAGE_INFO* pageInfo = this->GetPageInfo(this->m_CurrentPage);
	const char* pageTitle = (pageInfo != 0 && pageInfo->Title[0] != 0) ? pageInfo->Title : "Events";
	DWORD titleColor = MakeSauEventPageColor(pageInfo,MakeSauEventTextColor(172,255,56));
	DWORD headerColor = MakeSauEventTextColor(255,189,25);

	SEASON3B::TextDraw(g_hFontBig,(int)StartX,(int)titleY,titleColor,0x0,(int)WindowW,0,3,"%s",pageTitle);
	SEASON3B::TextDraw(GetSauEventTextFont(),(int)StartX+31,(int)headerY,headerColor,0x0,120,0,1,"Nombre del evento");
	SEASON3B::TextDraw(GetSauEventTextFont(),(int)StartX+139,(int)headerY,headerColor,0x0,80,0,1,"Tiempo res");

	int count = 0;
	int hoverTooltip = -1;
	float hoverTipX = 0.0f;
	float hoverTipY = 0.0f;

	for(std::vector<SendEventTime>::iterator it = this->m_ListEventTime.begin(); it != this->m_ListEventTime.end(); ++it)
	{
		if(it->Page != this->m_CurrentPage)
		{
			continue;
		}

		if(count >= visibleRows)
		{
			break;
		}

		float currentY = rowY + (count * rowStep);

		if((count % 2) == 0)
		{
			FrameTarget(rowX-5,currentY-2,rowW,rowH,RGBA(0,0,0,120));
		}

		bool mouseIn = SEASON3B::CheckMouseIn((int)rowX-5,(int)currentY-2,(int)rowW,(int)rowH);

		if(mouseIn != false)
		{
			FrameTarget(rowX-5,currentY-2,rowW,rowH,RGBA(255,255,255,35));
			hoverTooltip = this->GetTooltipIndex(it->Type,it->Index);
			hoverTipX = StartX - 244.0f;
			hoverTipY = currentY - 18.0f;
		}

		char eventName[96] = { 0 };

		if(it->MaxUser > 0)
		{
			wsprintf(eventName,"[%d/%d] %s",it->EnterCount,it->MaxUser,this->GetEventName(it->Type,it->Index));
		}
		else
		{
			wsprintf(eventName,"%s",this->GetEventName(it->Type,it->Index));
		}

		SEASON3B::TextDraw(GetSauEventTextFont(),(int)rowX,(int)currentY,MakeSauEventTextColor(255,255,255),0x0,128,0,1,"%s",eventName);
		SEASON3B::TextDraw(GetSauEventTextFont(),(int)StartX+147,(int)currentY,this->GetTimeColor(it->Time),0x0,80,0,1,"%s",this->FormatTime(it->Time));

		count++;
	}

	float pageY = StartY + WindowH - 58.0f;
	SEASON3B::TextDraw(GetSauEventTextFont(),(int)StartX,(int)pageY+5,MakeSauEventTextColor(255,255,255),0x0,(int)WindowW,0,3,"%d / %d",this->m_CurrentPage,maxPage);

	if(g_pBCustomMenuInfo->DrawButtonGUI(SEASON3B::CNewUIBCustomMenuInfo::IMAGE_LIST::ButtonPageL,StartX+55,pageY,20,22,3))
	{
		if(this->m_CurrentPage > 1)
		{
			this->m_CurrentPage--;
			PlayBuffer(25,0,0);
		}
	}

	if(g_pBCustomMenuInfo->DrawButtonGUI(SEASON3B::CNewUIBCustomMenuInfo::IMAGE_LIST::ButtonPageR,StartX+160,pageY,20,22,3))
	{
		if(this->m_CurrentPage < maxPage)
		{
			this->m_CurrentPage++;
			PlayBuffer(25,0,0);
		}
	}

	this->DrawTooltip(hoverTipX,hoverTipY,hoverTooltip);

	DisableAlphaBlend();
}

void SauEventTime::RecvListEventTime(BYTE* Recv)
{
	if(Recv == 0)
	{
		return;
	}

	this->Load();
	this->m_ListEventTime.clear();

	PMSG_SAUEVENT_SEND* lpMsg = (PMSG_SAUEVENT_SEND*)Recv;

	for(int i=0;i < lpMsg->count;i++)
	{
		SendEventTime info = *(SendEventTime*)(((BYTE*)Recv)+sizeof(PMSG_SAUEVENT_SEND)+(sizeof(SendEventTime)*i));
		this->m_ListEventTime.push_back(info);
	}

	this->m_CurrentPage = 1;

	for(std::vector<SendEventTime>::iterator it = this->m_ListEventTime.begin(); it != this->m_ListEventTime.end(); ++it)
	{
		if(it->Page > 0)
		{
			this->m_CurrentPage = it->Page;
			break;
		}
	}

	gInterface.Data[eSauNewEvent].OnShow = true;
}

void SauEventTime::RecvListItem(BYTE* Recv)
{
	UNREFERENCED_PARAMETER(Recv);
	this->m_ListItemBag.clear();
}
