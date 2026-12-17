#pragma once

// Runtime OpenGL capability probe for the legacy WGL context.
// Detection only: does not create VBO/VAO/UBO/FBO/shader objects and does not
// install a permanent extension loader (no glewInit / GLAD).
// Entry points are validated via wglGetProcAddress with ICD sentinel rejection.

struct GLCapabilitiesInfo
{
	bool initialized;

	char vendor[256];
	char renderer[256];
	char version[256];
	char glslVersion[256];

	int versionMajor;
	int versionMinor;

	bool hasVbo;
	bool hasVao;
	bool hasUbo;
	bool hasGlslShaders;
	bool hasFbo;
	bool hasDrawArrays;
	bool hasDrawElements;

	// Future GPU skinning gate (VBO + GLSL + UBO + DrawArrays).
	// VAO/FBO are reported separately and are not required by this flag.
	bool supportsGpuSkinningPrerequisites;
};

// Call once after wglMakeCurrent succeeds. Safe to call again (no-op if already initialized).
void GLCapabilities_Initialize();

const GLCapabilitiesInfo& GLCapabilities_Get();

// True only when the probe ran and the future skinning prerequisites are present.
// Missing features must keep the existing immediate-mode / CPU path.
bool GLCapabilities_SupportsFutureGpuSkinning();
