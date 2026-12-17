#include "stdafx.h"
#include <setjmp.h>
#include "CustomLoginScreen.h"
#include "Jpeglib.h"
#include "./Utilities/Log/ErrorReport.h"

CCustomLoginScreen gCustomLoginScreen;

namespace
{
	struct CustomLoginJpegError
	{
		jpeg_error_mgr pub;
		jmp_buf setjmp_buffer;
	};

	typedef CustomLoginJpegError* CustomLoginJpegErrorPtr;

	METHODDEF(void) CustomLoginJpegErrorExit(j_common_ptr cinfo)
	{
		CustomLoginJpegErrorPtr myerr = (CustomLoginJpegErrorPtr)cinfo->err;
		longjmp(myerr->setjmp_buffer, 1);
	}

	struct CustomLoginJpegSource
	{
		jpeg_source_mgr pub;
		const JOCTET* data;
		size_t len;
		bool startOfFile;
	};

	METHODDEF(void) CustomLoginInitSource(j_decompress_ptr cinfo)
	{
		CustomLoginJpegSource* src = (CustomLoginJpegSource*)cinfo->src;
		src->startOfFile = true;
	}

	METHODDEF(j_boolean) CustomLoginFillInputBuffer(j_decompress_ptr cinfo)
	{
		static const JOCTET eoiBuffer[2] = { 0xFF, JPEG_EOI };
		CustomLoginJpegSource* src = (CustomLoginJpegSource*)cinfo->src;
		src->pub.next_input_byte = eoiBuffer;
		src->pub.bytes_in_buffer = 2;
		src->startOfFile = false;
		return TRUE;
	}

	METHODDEF(void) CustomLoginSkipInputData(j_decompress_ptr cinfo, long numBytes)
	{
		CustomLoginJpegSource* src = (CustomLoginJpegSource*)cinfo->src;

		if (numBytes <= 0)
		{
			return;
		}

		while (numBytes > (long)src->pub.bytes_in_buffer)
		{
			numBytes -= (long)src->pub.bytes_in_buffer;
			CustomLoginFillInputBuffer(cinfo);
		}

		src->pub.next_input_byte += numBytes;
		src->pub.bytes_in_buffer -= numBytes;
	}

	METHODDEF(void) CustomLoginTermSource(j_decompress_ptr)
	{
	}

	void CustomLoginJpegMemorySource(j_decompress_ptr cinfo, const BYTE* data, size_t len)
	{
		if (cinfo->src == NULL)
		{
			cinfo->src = (jpeg_source_mgr*)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT, sizeof(CustomLoginJpegSource));
		}

		CustomLoginJpegSource* src = (CustomLoginJpegSource*)cinfo->src;
		src->data = (const JOCTET*)data;
		src->len = len;
		src->pub.init_source = CustomLoginInitSource;
		src->pub.fill_input_buffer = CustomLoginFillInputBuffer;
		src->pub.skip_input_data = CustomLoginSkipInputData;
		src->pub.resync_to_restart = jpeg_resync_to_restart;
		src->pub.term_source = CustomLoginTermSource;
		src->pub.bytes_in_buffer = len;
		src->pub.next_input_byte = (const JOCTET*)data;
	}

	DWORD ReadDword(const std::vector<BYTE>& buffer, DWORD offset)
	{
		DWORD value = 0;
		memcpy(&value, &buffer[offset], sizeof(value));
		return value;
	}
}

CCustomLoginScreen::CCustomLoginScreen()
{
	m_Loaded = false;
	m_Disabled = false;
	m_LastFrameTick = 0;
	m_FrameTime = 33;
	m_CurrentFrame = 0;
	m_TextureWidth = 0;
	m_TextureHeight = 0;
	m_ImageWidth = 0;
	m_ImageHeight = 0;
	m_U = 1.0f;
	m_V = 1.0f;
	m_Texture = 0;
}

CCustomLoginScreen::~CCustomLoginScreen()
{
	Release();
}

void CCustomLoginScreen::Disable()
{
	m_Disabled = true;
	m_Loaded = false;
	m_FileBuffer.clear();
	m_Frames.clear();
}

void CCustomLoginScreen::Release()
{
	if (m_Texture != 0)
	{
		glDeleteTextures(1, &m_Texture);
		m_Texture = 0;
	}

	m_Loaded = false;
	m_Disabled = false;
	m_LastFrameTick = 0;
	m_CurrentFrame = 0;
	m_TextureWidth = 0;
	m_TextureHeight = 0;
	m_ImageWidth = 0;
	m_ImageHeight = 0;
	m_U = 1.0f;
	m_V = 1.0f;
	m_FileBuffer.clear();
	m_Frames.clear();
}

bool CCustomLoginScreen::IsActive()
{
	if (m_Disabled)
	{
		return false;
	}

	return (GetFileAttributes("Data\\loginscreen.exi") != INVALID_FILE_ATTRIBUTES);
}

bool CCustomLoginScreen::Load()
{
	if (m_Disabled)
	{
		return false;
	}

	if (m_Loaded)
	{
		return true;
	}

	FILE* fp = fopen("Data\\loginscreen.exi", "rb");
	if (fp == NULL)
	{
		Disable();
		return false;
	}

	fseek(fp, 0, SEEK_END);
	long fileSize = ftell(fp);
	fseek(fp, 0, SEEK_SET);

	if (fileSize <= 16)
	{
		fclose(fp);
		Disable();
		return false;
	}

	m_FileBuffer.resize(fileSize);
	fread(&m_FileBuffer[0], 1, fileSize, fp);
	fclose(fp);

	DWORD frameCount = ReadDword(m_FileBuffer, 0);
	DWORD recordOffset = 4;

	if (frameCount == 0 || frameCount > 10000)
	{
		Disable();
		return false;
	}

	m_Frames.clear();
	m_Frames.reserve(frameCount);

	for (DWORD n = 0; n < frameCount; n++)
	{
		if (recordOffset + 8 > (DWORD)m_FileBuffer.size())
		{
			break;
		}

		DWORD frameSize = ReadDword(m_FileBuffer, recordOffset);
		DWORD frameOffset = recordOffset + 8;

		if (frameSize < 4 || frameOffset + frameSize > (DWORD)m_FileBuffer.size())
		{
			break;
		}

		if (m_FileBuffer[frameOffset] != 0xFF || m_FileBuffer[frameOffset + 1] != 0xD8)
		{
			break;
		}

		EXI_FRAME_INFO info;
		info.Offset = frameOffset;
		info.Size = frameSize;
		m_Frames.push_back(info);

		recordOffset = frameOffset + frameSize;
	}

	if (m_Frames.empty())
	{
		Disable();
		return false;
	}

	m_Loaded = true;
	m_CurrentFrame = 0;
	m_LastFrameTick = GetTickCount();

	if (!DecodeFrame(0))
	{
		Disable();
		return false;
	}

	return true;
}

bool CCustomLoginScreen::DecodeFrame(int FrameIndex)
{
	if (FrameIndex < 0 || FrameIndex >= (int)m_Frames.size())
	{
		return false;
	}

	const EXI_FRAME_INFO& frame = m_Frames[FrameIndex];
	return DecodeJpegToTexture(&m_FileBuffer[frame.Offset], frame.Size);
}

bool CCustomLoginScreen::DecodeJpegToTexture(const BYTE* Buffer, DWORD Size)
{
	jpeg_decompress_struct cinfo;
	CustomLoginJpegError jerr;
	JSAMPARRAY rowBuffer;

	cinfo.err = jpeg_std_error(&jerr.pub);
	jerr.pub.error_exit = CustomLoginJpegErrorExit;

	if (setjmp(jerr.setjmp_buffer))
	{
		jpeg_destroy_decompress(&cinfo);
		return false;
	}

	jpeg_create_decompress(&cinfo);
	CustomLoginJpegMemorySource(&cinfo, Buffer, Size);
	jpeg_read_header(&cinfo, TRUE);
	jpeg_start_decompress(&cinfo);

	int sourceWidth = cinfo.output_width;
	int sourceHeight = cinfo.output_height;
	int components = cinfo.output_components;
	int rowStride = sourceWidth * components;

	if (sourceWidth <= 0 || sourceHeight <= 0 || components < 3)
	{
		jpeg_finish_decompress(&cinfo);
		jpeg_destroy_decompress(&cinfo);
		return false;
	}

	std::vector<BYTE> imageBuffer(sourceWidth * sourceHeight * 3);
	rowBuffer = (*cinfo.mem->alloc_sarray)((j_common_ptr)&cinfo, JPOOL_IMAGE, rowStride, 1);

	while (cinfo.output_scanline < cinfo.output_height)
	{
		DWORD scanline = cinfo.output_scanline;
		jpeg_read_scanlines(&cinfo, rowBuffer, 1);

		BYTE* out = &imageBuffer[scanline * sourceWidth * 3];
		if (components == 3)
		{
			memcpy(out, rowBuffer[0], sourceWidth * 3);
		}
		else
		{
			for (int x = 0; x < sourceWidth; x++)
			{
				out[x * 3 + 0] = rowBuffer[0][x * components + 0];
				out[x * 3 + 1] = rowBuffer[0][x * components + 1];
				out[x * 3 + 2] = rowBuffer[0][x * components + 2];
			}
		}
	}

	jpeg_finish_decompress(&cinfo);
	jpeg_destroy_decompress(&cinfo);

	GLint maxTextureSize = 2048;
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);

	int imageWidth = sourceWidth;
	int imageHeight = sourceHeight;

	if (maxTextureSize > 0 && (sourceWidth > maxTextureSize || sourceHeight > maxTextureSize))
	{
		float scaleX = (float)maxTextureSize / (float)sourceWidth;
		float scaleY = (float)maxTextureSize / (float)sourceHeight;
		float scale = min(scaleX, scaleY);

		imageWidth = max(1, (int)((float)sourceWidth * scale));
		imageHeight = max(1, (int)((float)sourceHeight * scale));

		std::vector<BYTE> scaledBuffer;
		BuildScaledBuffer(imageBuffer, sourceWidth, sourceHeight, imageWidth, imageHeight, scaledBuffer);
		imageBuffer.swap(scaledBuffer);
	}

	int textureWidth = GetPowerOfTwo(imageWidth);
	int textureHeight = GetPowerOfTwo(imageHeight);

	std::vector<BYTE> textureBuffer(textureWidth * textureHeight * 3);

	for (int y = 0; y < imageHeight; y++)
	{
		memcpy(&textureBuffer[y * textureWidth * 3], &imageBuffer[y * imageWidth * 3], imageWidth * 3);
	}

	if (m_Texture == 0)
	{
		glGenTextures(1, &m_Texture);
	}

	glBindTexture(GL_TEXTURE_2D, m_Texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexImage2D(GL_TEXTURE_2D, 0, 3, textureWidth, textureHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, &textureBuffer[0]);

	m_TextureWidth = textureWidth;
	m_TextureHeight = textureHeight;
	m_ImageWidth = imageWidth;
	m_ImageHeight = imageHeight;
	m_U = (float)imageWidth / (float)textureWidth;
	m_V = (float)imageHeight / (float)textureHeight;

	return true;
}

void CCustomLoginScreen::Render()
{
	if (!Load())
	{
		return;
	}

	if (m_Texture == 0 || m_Frames.empty())
	{
		return;
	}

	DWORD now = GetTickCount();

	if (m_LastFrameTick == 0)
	{
		m_LastFrameTick = now;
	}

	if (now - m_LastFrameTick >= m_FrameTime)
	{
		DWORD step = (now - m_LastFrameTick) / m_FrameTime;
		if (step == 0)
		{
			step = 1;
		}

		m_CurrentFrame = (m_CurrentFrame + step) % (int)m_Frames.size();
		m_LastFrameTick += step * m_FrameTime;

		if (!DecodeFrame(m_CurrentFrame))
		{
			Disable();
			return;
		}
	}

	RenderTexture();
}

void CCustomLoginScreen::RenderTexture()
{
	DisableAlphaBlend();
	glDisable(GL_BLEND);
	glDisable(GL_ALPHA_TEST);
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, m_Texture);
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

	float width = (float)WindowWidth;
	float height = (float)WindowHeight;

	glBegin(GL_QUADS);
	glTexCoord2f(0.0f, 0.0f);
	glVertex2f(0.0f, height);
	glTexCoord2f(0.0f, m_V);
	glVertex2f(0.0f, 0.0f);
	glTexCoord2f(m_U, m_V);
	glVertex2f(width, 0.0f);
	glTexCoord2f(m_U, 0.0f);
	glVertex2f(width, height);
	glEnd();

	EnableAlphaTest();
}

int CCustomLoginScreen::GetPowerOfTwo(int Value) const
{
	int result = 1;

	while (result < Value)
	{
		result <<= 1;
	}

	return result;
}

void CCustomLoginScreen::BuildScaledBuffer(const std::vector<BYTE>& Source, int SourceWidth, int SourceHeight, int TargetWidth, int TargetHeight, std::vector<BYTE>& Target) const
{
	Target.resize(TargetWidth * TargetHeight * 3);

	for (int y = 0; y < TargetHeight; y++)
	{
		int sourceY = (y * SourceHeight) / TargetHeight;

		for (int x = 0; x < TargetWidth; x++)
		{
			int sourceX = (x * SourceWidth) / TargetWidth;

			const BYTE* src = &Source[(sourceY * SourceWidth + sourceX) * 3];
			BYTE* dst = &Target[(y * TargetWidth + x) * 3];

			dst[0] = src[0];
			dst[1] = src[1];
			dst[2] = src[2];
		}
	}
}
