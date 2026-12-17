#pragma once

class CCustomLoginScreen
{
public:
	CCustomLoginScreen();
	~CCustomLoginScreen();

	void Render();
	void Release();
	bool IsActive();

private:
	struct EXI_FRAME_INFO
	{
		DWORD Offset;
		DWORD Size;
	};

	bool Load();
	bool DecodeFrame(int FrameIndex);
	bool DecodeJpegToTexture(const BYTE* Buffer, DWORD Size);
	void RenderTexture();
	void Disable();

	int GetPowerOfTwo(int Value) const;
	void BuildScaledBuffer(const std::vector<BYTE>& Source, int SourceWidth, int SourceHeight, int TargetWidth, int TargetHeight, std::vector<BYTE>& Target) const;

private:
	bool m_Loaded;
	bool m_Disabled;
	DWORD m_LastFrameTick;
	DWORD m_FrameTime;
	int m_CurrentFrame;
	int m_TextureWidth;
	int m_TextureHeight;
	int m_ImageWidth;
	int m_ImageHeight;
	float m_U;
	float m_V;
	GLuint m_Texture;
	std::vector<BYTE> m_FileBuffer;
	std::vector<EXI_FRAME_INFO> m_Frames;
};

extern CCustomLoginScreen gCustomLoginScreen;
