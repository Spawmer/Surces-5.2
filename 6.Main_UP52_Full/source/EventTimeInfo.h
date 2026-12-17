#pragma once

#define MAX_EVENT_TIME_NAME_INFO 128
#define MAX_EVENT_TIME_PAGE_INFO 10
#define MAX_EVENT_TIME_TOOLTIP_LINK_INFO 128
#define MAX_EVENT_TIME_TOOLTIP_TEXT_INFO 512

struct EVENT_TIME_NAME_INFO
{
	int Type;
	int Index;
	char Name[64];
};

struct EVENT_TIME_PAGE_INFO
{
	int Page;
	char Title[64];
	float ColorR;
	float ColorG;
	float ColorB;
};

struct EVENT_TIME_TOOLTIP_LINK_INFO
{
	int Type;
	int Index;
	int TooltipIndex;
};

struct EVENT_TIME_TOOLTIP_TEXT_INFO
{
	int TooltipIndex;
	int Color;
	int Bold;
	char Text[128];
};
