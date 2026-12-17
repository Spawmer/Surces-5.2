#pragma once

#include <windows.h>

// CURSOR EXPERIMENT / OGL330 TEST
// Isolated WGL OpenGL 3.3 Compatibility context upgrade helpers.
// Does not replace the legacy renderer; only upgrades the active HGLRC when possible.

enum OGL330ContextMode
{
	OGL330_CONTEXT_NONE = 0,
	OGL330_CONTEXT_LEGACY,
	OGL330_CONTEXT_OGL330_COMPATIBILITY,
};

struct OGL330ContextInfo
{
	OGL330ContextMode mode;
	bool glewInitialized;
	bool smokeReady;
	char lastError[512];
};

// Attempt to replace a current legacy bootstrap RC with GL 3.3 Compatibility.
// On failure, leaves the existing legacy context current and returns false.
bool OGL330_TryUpgradeToCompatibility(HDC hdc, HGLRC* inoutRC);

// Initialize GLEW on the current context. Safe to call once.
bool OGL330_InitGlew();

const OGL330ContextInfo& OGL330_GetInfo();

OGL330ContextMode OGL330_GetContextMode();

bool OGL330_IsCompatibilityActive();

void OGL330_Log(const char* fmt, ...);
void OGL330_Reset();
