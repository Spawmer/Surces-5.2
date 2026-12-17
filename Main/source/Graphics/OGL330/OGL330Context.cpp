#include "stdafx.h"

#include "Graphics/OGL330/OGL330Config.h"
#include "Graphics/OGL330/OGL330Context.h"
#include "./Utilities/Log/ErrorReport.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#if defined(__SANITIZE_ADDRESS__)
extern "C" const char* __asan_default_options()
{
	return "log_path=../Validation/asan:halt_on_error=1:alloc_dealloc_mismatch=1:symbolize=1";
}
#endif

#if ENABLE_OGL330

#ifndef WGL_CONTEXT_MAJOR_VERSION_ARB
#define WGL_CONTEXT_MAJOR_VERSION_ARB 0x2091
#endif
#ifndef WGL_CONTEXT_MINOR_VERSION_ARB
#define WGL_CONTEXT_MINOR_VERSION_ARB 0x2092
#endif
#ifndef WGL_CONTEXT_PROFILE_MASK_ARB
#define WGL_CONTEXT_PROFILE_MASK_ARB 0x9126
#endif
#ifndef WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB
#define WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB 0x00000002
#endif
#ifndef WGL_CONTEXT_FLAGS_ARB
#define WGL_CONTEXT_FLAGS_ARB 0x2094
#endif

typedef HGLRC(WINAPI* PFNWGLCREATECONTEXTATTRIBSARBPROC)(HDC hDC, HGLRC hShareContext, const int* attribList);

#endif // ENABLE_OGL330

namespace
{
OGL330ContextInfo g_ogl330 = {};
HANDLE g_ogl330LogFile = INVALID_HANDLE_VALUE;

#if ENABLE_OGL330
void APIENTRY DiagnosticGlMessage(GLenum source, GLenum type, GLuint id, GLenum severity,
                                 GLsizei length, const GLchar* message, const void*)
{
	if (type != GL_DEBUG_TYPE_ERROR) return;
	static unsigned count = 0;
	if (++count > 32) return;
	OGL330_Log("GL DIAGNOSTIC tid=%lu tick=%llu source=0x%x type=0x%x id=%u severity=0x%x: %.*s",
	           GetCurrentThreadId(), GetTickCount64(), source, type, id, severity, length, message);
	void* frames[24] = {};
	const USHORT n = CaptureStackBackTrace(0, 24, frames, nullptr);
	for (USHORT i = 0; i < n; ++i)
	{
		HMODULE module = nullptr;
		char path[MAX_PATH] = {};
		GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		                   reinterpret_cast<LPCSTR>(frames[i]), &module);
		if (module) GetModuleFileNameA(module, path, MAX_PATH);
		OGL330_Log("GL STACK %u %p %s+0x%Ix", i, frames[i], path,
		           reinterpret_cast<size_t>(frames[i]) - reinterpret_cast<size_t>(module));
	}
}
#endif

void EnsureOgl330LogFile()
{
	if (g_ogl330LogFile != INVALID_HANDLE_VALUE)
		return;
	g_ogl330LogFile = CreateFileA("OGL330_Test.log", GENERIC_WRITE, FILE_SHARE_READ, NULL,
	                              OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (g_ogl330LogFile != INVALID_HANDLE_VALUE)
		SetFilePointer(g_ogl330LogFile, 0, NULL, FILE_END);
}

bool IsValidWglProc(PROC proc)
{
	if (proc == nullptr)
		return false;
	if (proc == reinterpret_cast<PROC>(1) || proc == reinterpret_cast<PROC>(2) ||
	    proc == reinterpret_cast<PROC>(3) || proc == reinterpret_cast<PROC>(-1))
	{
		return false;
	}
	return true;
}
} // namespace

void OGL330_Log(const char* fmt, ...)
{
	char buffer[1024];
	va_list args;
	va_start(args, fmt);
	_vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, fmt, args);
	va_end(args);

	g_ErrorReport.Write("[OGL330] %s\r\n", buffer);

	EnsureOgl330LogFile();
	if (g_ogl330LogFile != INVALID_HANDLE_VALUE)
	{
		char line[1100];
		_snprintf_s(line, _TRUNCATE, "[OGL330] %s\r\n", buffer);
		DWORD written = 0;
		WriteFile(g_ogl330LogFile, line, static_cast<DWORD>(strlen(line)), &written, NULL);
		FlushFileBuffers(g_ogl330LogFile);
	}
}

void OGL330_Reset()
{
	g_ogl330 = {};
	if (g_ogl330LogFile != INVALID_HANDLE_VALUE)
	{
		CloseHandle(g_ogl330LogFile);
		g_ogl330LogFile = INVALID_HANDLE_VALUE;
	}
}

const OGL330ContextInfo& OGL330_GetInfo()
{
	return g_ogl330;
}

OGL330ContextMode OGL330_GetContextMode()
{
	return g_ogl330.mode;
}

bool OGL330_IsCompatibilityActive()
{
	return g_ogl330.mode == OGL330_CONTEXT_OGL330_COMPATIBILITY;
}

#if ENABLE_OGL330

bool OGL330_TryUpgradeToCompatibility(HDC hdc, HGLRC* inoutRC)
{
	if (hdc == nullptr || inoutRC == nullptr || *inoutRC == nullptr)
	{
		OGL330_Log("TryUpgrade failed: invalid HDC/HGLRC");
		strncpy_s(g_ogl330.lastError, "invalid HDC/HGLRC", _TRUNCATE);
		g_ogl330.mode = OGL330_CONTEXT_LEGACY;
		return false;
	}

	g_ogl330 = {};
	g_ogl330.mode = OGL330_CONTEXT_LEGACY;
	OGL330_Log("SESSION pid=%lu; legacy bootstrap context created", GetCurrentProcessId());
	if (GetPrivateProfileIntA("OGL330Test", "ForceLegacy", 0, ".\\config.ini"))
	{
		OGL330_Log("Forced legacy fallback for validation");
		return false;
	}

	PROC raw = wglGetProcAddress("wglCreateContextAttribsARB");
	if (!IsValidWglProc(raw))
	{
		OGL330_Log("wglCreateContextAttribsARB NOT available — keeping legacy context");
		strncpy_s(g_ogl330.lastError, "wglCreateContextAttribsARB unavailable", _TRUNCATE);
		g_ogl330.mode = OGL330_CONTEXT_LEGACY;
		return false;
	}

	OGL330_Log("wglCreateContextAttribsARB available");

	PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB =
		reinterpret_cast<PFNWGLCREATECONTEXTATTRIBSARBPROC>(raw);

	const int attribs[] = {
		WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
		WGL_CONTEXT_MINOR_VERSION_ARB, 3,
		WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,
		WGL_CONTEXT_FLAGS_ARB, 0,
		0
	};

	HGLRC newRC = wglCreateContextAttribsARB(hdc, nullptr, attribs);
	if (newRC == nullptr)
	{
		const DWORD err = GetLastError();
		OGL330_Log("OpenGL 3.3 compatibility context FAILED (GetLastError=%lu) — keeping legacy",
		           static_cast<unsigned long>(err));
		_snprintf_s(g_ogl330.lastError, _TRUNCATE,
		            "wglCreateContextAttribsARB failed err=%lu", static_cast<unsigned long>(err));
		g_ogl330.mode = OGL330_CONTEXT_LEGACY;
		return false;
	}

	if (!wglMakeCurrent(hdc, newRC))
	{
		const DWORD err = GetLastError();
		OGL330_Log("wglMakeCurrent(3.3) FAILED (GetLastError=%lu) — deleting new RC, keeping legacy",
		           static_cast<unsigned long>(err));
		wglDeleteContext(newRC);
		wglMakeCurrent(hdc, *inoutRC);
		_snprintf_s(g_ogl330.lastError, _TRUNCATE,
		            "wglMakeCurrent 3.3 failed err=%lu", static_cast<unsigned long>(err));
		g_ogl330.mode = OGL330_CONTEXT_LEGACY;
		return false;
	}

	GLint major = 0, minor = 0, profile = 0;
	glGetIntegerv(GL_MAJOR_VERSION, &major);
	glGetIntegerv(GL_MINOR_VERSION, &minor);
	glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
	const GLenum queryError = glGetError();
	OGL330_Log("Actual context: %d.%d profileMask=0x%x queryError=0x%x", major, minor, profile, queryError);
	if (queryError != GL_NO_ERROR || major < 3 || (major == 3 && minor < 3) ||
	    !(profile & GL_CONTEXT_COMPATIBILITY_PROFILE_BIT) || !OGL330_InitGlew() || !GLEW_VERSION_3_3)
	{
		OGL330_Log("Upgrade validation failed; restoring bootstrap legacy context");
		g_ogl330.glewInitialized = false;
		const BOOL restored = wglMakeCurrent(hdc, *inoutRC);
		if (!restored) wglMakeCurrent(nullptr, nullptr);
		wglDeleteContext(newRC);
		strncpy_s(g_ogl330.lastError, "Upgrade validation failed", _TRUNCATE);
		return false;
	}
	HGLRC oldRC = *inoutRC;
	*inoutRC = newRC;
	wglDeleteContext(oldRC);

	OGL330_Log("OpenGL 3.3 compatibility context created");
	g_ogl330.mode = OGL330_CONTEXT_OGL330_COMPATIBILITY;
	g_ogl330.lastError[0] = '\0';
	return true;
}

bool OGL330_InitGlew()
{
	if (g_ogl330.glewInitialized)
		return true;

	if (wglGetCurrentContext() == nullptr)
	{
		OGL330_Log("GLEW init skipped: no current context");
		strncpy_s(g_ogl330.lastError, "glewInit: no current context", _TRUNCATE);
		return false;
	}

	glewExperimental = GL_TRUE;
	const GLenum err = glewInit();
	// GLEW may report GL_INVALID_ENUM on core/compat; clear and accept GLEW_OK only.
	while (glGetError() != GL_NO_ERROR)
	{
	}

	if (err != GLEW_OK)
	{
		const char* msg = reinterpret_cast<const char*>(glewGetErrorString(err));
		OGL330_Log("GLEW init FAILED: %s", msg ? msg : "(null)");
		_snprintf_s(g_ogl330.lastError, _TRUNCATE, "glewInit failed: %s", msg ? msg : "(null)");
		return false;
	}

	g_ogl330.glewInitialized = true;
	OGL330_Log("GLEW initialized");
	if (GetFileAttributesA("OGL330_Diagnostics.flag") != INVALID_FILE_ATTRIBUTES &&
	    (GLEW_VERSION_4_3 || GLEW_KHR_debug) && glDebugMessageCallback)
	{
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageCallback(DiagnosticGlMessage, nullptr);
		OGL330_Log("Synchronous GL error diagnostic callback enabled");
	}

	const char* vendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
	const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
	const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
	const char* glsl = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));
	const char* glewVer = reinterpret_cast<const char*>(glewGetString(GLEW_VERSION));

	OGL330_Log("Vendor: %s", vendor ? vendor : "(null)");
	OGL330_Log("Renderer: %s", renderer ? renderer : "(null)");
	OGL330_Log("Version: %s", version ? version : "(null)");
	OGL330_Log("GLSL: %s", glsl ? glsl : "(null)");
	OGL330_Log("GLEW_VERSION: %s", glewVer ? glewVer : "(null)");

	return true;
}

#else // !ENABLE_OGL330

bool OGL330_TryUpgradeToCompatibility(HDC /*hdc*/, HGLRC* /*inoutRC*/)
{
	g_ogl330.mode = OGL330_CONTEXT_LEGACY;
	OGL330_Log("ENABLE_OGL330=0 — using legacy context only");
	return false;
}

bool OGL330_InitGlew()
{
	OGL330_Log("ENABLE_OGL330=0 — GLEW init skipped");
	return false;
}

#endif // ENABLE_OGL330
