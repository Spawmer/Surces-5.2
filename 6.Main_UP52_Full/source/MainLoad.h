#pragma once


class MainLoad
{
public:
	MainLoad();
	virtual ~MainLoad();
	bool Load();
	bool ReloadEncodedData(int type);
public:
}; extern MainLoad gMainLoad;
