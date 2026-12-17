#pragma once

// Runtime OpenGL capability probe for the active WGL context.
// Detection only: does not create VBO/VAO/UBO/FBO/shader objects as part of the probe.
// When OGL330 path is active, GLEW may already be initialized before this runs.

enum GLContextMode
{
	GL_CONTEXT_MODE_UNKNOWN = 0,
	GL_CONTEXT_MODE_LEGACY,
	GL_CONTEXT_MODE_OGL330_COMPATIBILITY,
};

struct GLCapabilitiesInfo
{
	bool initialized;

	char vendor[256];
	char renderer[256];
	char version[256];
	char glslVersion[256];

	int versionMajor;
	int versionMinor;

	GLContextMode contextMode;

	bool hasVbo;
	bool hasVao;
	bool hasUbo;
	bool hasGlslShaders;
	bool hasFbo;
	bool hasDrawArrays;
	bool hasDrawElements;
	bool hasInstancing;
	bool hasSsbo;
	bool hasCompute;

	// Future GPU skinning gate (VBO + GLSL + UBO + DrawArrays).
	// VAO/FBO are reported separately and are not required by this flag.
	bool supportsGpuSkinningPrerequisites;
};

// Call once after wglMakeCurrent succeeds. Safe to call again (no-op if already initialized).
// Pass forceReinit=true after an OGL330 context upgrade to refresh strings/flags.
void GLCapabilities_Initialize(bool forceReinit = false);

const GLCapabilitiesInfo& GLCapabilities_Get();

// True only when the probe ran and the future skinning prerequisites are present.
// Missing features must keep the existing immediate-mode / CPU path.
bool GLCapabilities_SupportsFutureGpuSkinning();
