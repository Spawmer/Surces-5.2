#pragma once

// Minimal ATL-compatible CTime/CTimeSpan replacement for build environments
// where the ATL header <atltime.h> is not installed.  The GameServer only uses
// date construction, current time, comparisons, GetTime(), date parts and
// CTimeSpan additions; keep this intentionally small.

#include <time.h>
#include <windows.h>

#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

class CTimeSpan
{
public:
	CTimeSpan()
	{
		this->m_span = 0;
	}

	CTimeSpan(LONG lDays, int nHours, int nMins, int nSecs)
	{
		this->m_span = (((__time64_t)lDays * 24 + nHours) * 60 + nMins) * 60 + nSecs;
	}

	__time64_t GetTimeSpan() const
	{
		return this->m_span;
	}

private:
	__time64_t m_span;
};

class CTime
{
public:
	CTime()
	{
		this->m_time = 0;
	}

	CTime(__time64_t time)
	{
		this->m_time = time;
	}

	CTime(int nYear, int nMonth, int nDay, int nHour, int nMin, int nSec, int nDST = -1)
	{
		struct tm atm;
		memset(&atm, 0, sizeof(atm));

		atm.tm_year = nYear - 1900;
		atm.tm_mon = nMonth - 1;
		atm.tm_mday = nDay;
		atm.tm_hour = nHour;
		atm.tm_min = nMin;
		atm.tm_sec = nSec;
		atm.tm_isdst = nDST;

		this->m_time = _mktime64(&atm);
	}

	static CTime GetCurrentTime()
	{
		return CTime(_time64(0));
	}

	static CTime GetTickCount()
	{
		return CTime(_time64(0));
	}

	__time64_t GetTime() const
	{
		return this->m_time;
	}

	int GetYear() const
	{
		return this->GetLocalTm().tm_year + 1900;
	}

	int GetMonth() const
	{
		return this->GetLocalTm().tm_mon + 1;
	}

	int GetDay() const
	{
		return this->GetLocalTm().tm_mday;
	}

	int GetHour() const
	{
		return this->GetLocalTm().tm_hour;
	}

	int GetMinute() const
	{
		return this->GetLocalTm().tm_min;
	}

	int GetSecond() const
	{
		return this->GetLocalTm().tm_sec;
	}

	int GetDayOfWeek() const
	{
		return this->GetLocalTm().tm_wday + 1; // Sunday = 1, same as ATL/MFC CTime.
	}

	CTime& operator+=(const CTimeSpan& span)
	{
		this->m_time += span.GetTimeSpan();
		return *this;
	}

	friend CTime operator+(const CTime& time, const CTimeSpan& span)
	{
		return CTime(time.m_time + span.GetTimeSpan());
	}

	friend CTimeSpan operator-(const CTime& left, const CTime& right)
	{
		return CTimeSpan(0, 0, 0, (int)(left.m_time - right.m_time));
	}

	bool operator<(const CTime& other) const
	{
		return this->m_time < other.m_time;
	}

	bool operator>(const CTime& other) const
	{
		return this->m_time > other.m_time;
	}

	bool operator<=(const CTime& other) const
	{
		return this->m_time <= other.m_time;
	}

	bool operator>=(const CTime& other) const
	{
		return this->m_time >= other.m_time;
	}

	bool operator==(const CTime& other) const
	{
		return this->m_time == other.m_time;
	}

	bool operator!=(const CTime& other) const
	{
		return this->m_time != other.m_time;
	}

private:
	struct tm GetLocalTm() const
	{
		struct tm atm;
		memset(&atm, 0, sizeof(atm));
		_localtime64_s(&atm, &this->m_time);
		return atm;
	}

	__time64_t m_time;
};
