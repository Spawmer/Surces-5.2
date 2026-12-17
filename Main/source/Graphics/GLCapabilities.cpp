#include "stdafx.h"

#include "Graphics/GLCapabilities.h"
#include "Graphics/OGL330/OGL330Context.h"
#include "./Utilities/Log/ErrorReport.h"

#include <cstring>
#include <cstdlib>
#include <cctype>

#ifndef GL_SHADING_LANGUAGE_VERSION
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C
#endif

#ifndef GL_NUM_EXTENSIONS
#define GL_NUM_EXTENSIONS 0x821D
#endif

namespace
{
GLCapabilitiesInfo g_caps = {};

typedef const GLubyte*(APIENTRY* PFN_glGetStringi)(GLenum name, GLuint index);

// Single helper for wglGetProcAddress results (Windows ICD sentinels).
bool IsValidGLProc(PROC proc)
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

PROC GetGLProcAddress(const char* name)
{
	if (name == nullptr || name[0] == '\0')
		return nullptr;
	PROC proc = wglGetProcAddress(name);
	return IsValidGLProc(proc) ? proc : nullptr;
}

bool HasProc(const char* name)
{
	return GetGLProcAddress(name) != nullptr;
}

bool HasAllProcs(const char* const* names, size_t count)
{
	for (size_t i = 0; i < count; ++i)
	{
		if (!HasProc(names[i]))
			return false;
	}
	return true;
}

void CopyCString(char* dest, size_t destSize, const char* src)
{
	if (destSize == 0)
		return;
	if (src == nullptr)
	{
		dest[0] = '\0';
		return;
	}
	strncpy_s(dest, destSize, src, _TRUNCATE);
}

bool ParseVersion(const char* versionString, int* outMajor, int* outMinor)
{
	if (outMajor)
		*outMajor = 0;
	if (outMinor)
		*outMinor = 0;
	if (versionString == nullptr || versionString[0] == '\0')
		return false;

	const char* p = versionString;
	while (*p && !isdigit(static_cast<unsigned char>(*p)))
		++p;

	char* endMajor = nullptr;
	const long major = strtol(p, &endMajor, 10);
	if (endMajor == p)
		return false;
	long minor = 0;
	if (*endMajor == '.')
	{
		char* endMinor = nullptr;
		minor = strtol(endMajor + 1, &endMinor, 10);
	}
	if (outMajor)
		*outMajor = static_cast<int>(major);
	if (outMinor)
		*outMinor = static_cast<int>(minor);
	return true;
}

bool VersionAtLeast(int major, int minor, int reqMajor, int reqMinor)
{
	if (major > reqMajor)
		return true;
	if (major < reqMajor)
		return false;
	return minor >= reqMinor;
}

bool HasExtensionToken(const char* extensions, const char* name)
{
	if (extensions == nullptr || name == nullptr || name[0] == '\0')
		return false;

	const size_t nameLen = strlen(name);
	const char* p = extensions;
	while (*p)
	{
		while (*p == ' ')
			++p;
		if (*p == '\0')
			break;
		const char* start = p;
		while (*p && *p != ' ')
			++p;
		const size_t tokenLen = static_cast<size_t>(p - start);
		if (tokenLen == nameLen && strncmp(start, name, nameLen) == 0)
			return true;
	}
	return false;
}

// Indexed extension query is OpenGL 3.0+. Never call on older contexts (avoids GL_INVALID_ENUM).
bool QueryExtensionIndexed(const char* name)
{
	GLint count = 0;
	glGetIntegerv(GL_NUM_EXTENSIONS, &count);
	if (count <= 0)
		return false;

	PFN_glGetStringi glGetStringi =
		reinterpret_cast<PFN_glGetStringi>(GetGLProcAddress("glGetStringi"));
	if (glGetStringi == nullptr)
		return false;

	for (GLint i = 0; i < count; ++i)
	{
		const char* ext = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i)));
		if (ext != nullptr && strcmp(ext, name) == 0)
			return true;
	}
	return false;
}

bool HasExtension(const char* name, int versionMajor, int versionMinor)
{
	const char* extensions = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
	if (extensions != nullptr && HasExtensionToken(extensions, name))
		return true;

	// Only fall back to glGetStringi on OpenGL 3.0+ (e.g. when GL_EXTENSIONS is empty).
	if (VersionAtLeast(versionMajor, versionMinor, 3, 0))
		return QueryExtensionIndexed(name);

	return false;
}

bool DetectVbo(int versionMajor, int versionMinor)
{
	const bool apiPresent =
		VersionAtLeast(versionMajor, versionMinor, 1, 5) ||
		HasExtension("GL_ARB_vertex_buffer_object", versionMajor, versionMinor);
	if (!apiPresent)
		return false;

	static const char* const kCore[] = {
		"glGenBuffers", "glBindBuffer", "glBufferData", "glBufferSubData", "glDeleteBuffers",
	};
	if (HasAllProcs(kCore, sizeof(kCore) / sizeof(kCore[0])))
		return true;

	// ARB entry points only when the ARB extension is advertised.
	if (!HasExtension("GL_ARB_vertex_buffer_object", versionMajor, versionMinor))
		return false;

	static const char* const kArb[] = {
		"glGenBuffersARB", "glBindBufferARB", "glBufferDataARB", "glBufferSubDataARB",
		"glDeleteBuffersARB",
	};
	return HasAllProcs(kArb, sizeof(kArb) / sizeof(kArb[0]));
}

bool DetectUbo(int versionMajor, int versionMinor)
{
	const bool apiPresent =
		VersionAtLeast(versionMajor, versionMinor, 3, 1) ||
		HasExtension("GL_ARB_uniform_buffer_object", versionMajor, versionMinor);
	if (!apiPresent)
		return false;

	// UBO entry points are unprefixed on desktop (core 3.1 and ARB_uniform_buffer_object).
	// Do not accept glBindBufferBaseEXT: that belongs to transform-feedback / other EXT paths
	// and is not a justified substitute for ARB_uniform_buffer_object semantics.
	static const char* const kRequired[] = {
		"glBindBufferBase",
		"glGetUniformBlockIndex",
		"glUniformBlockBinding",
	};
	return HasAllProcs(kRequired, sizeof(kRequired) / sizeof(kRequired[0]));
}

bool DetectGlslShaders(int versionMajor, int versionMinor)
{
	const bool apiPresent =
		VersionAtLeast(versionMajor, versionMinor, 2, 0) ||
		(HasExtension("GL_ARB_shader_objects", versionMajor, versionMinor) &&
		 HasExtension("GL_ARB_vertex_shader", versionMajor, versionMinor) &&
		 HasExtension("GL_ARB_fragment_shader", versionMajor, versionMinor));
	if (!apiPresent)
		return false;

	static const char* const kCore[] = {
		"glCreateShader",
		"glShaderSource",
		"glCompileShader",
		"glGetShaderiv",
		"glGetShaderInfoLog",
		"glCreateProgram",
		"glAttachShader",
		"glLinkProgram",
		"glGetProgramiv",
		"glGetProgramInfoLog",
		"glUseProgram",
		"glGetUniformLocation",
		"glGetAttribLocation",
		"glVertexAttribPointer",
		"glEnableVertexAttribArray",
		"glDisableVertexAttribArray",
	};
	if (HasAllProcs(kCore, sizeof(kCore) / sizeof(kCore[0])))
		return true;

	// Legacy ARB object API only when the ARB shader extensions are present.
	if (!(HasExtension("GL_ARB_shader_objects", versionMajor, versionMinor) &&
	      HasExtension("GL_ARB_vertex_shader", versionMajor, versionMinor) &&
	      HasExtension("GL_ARB_fragment_shader", versionMajor, versionMinor)))
	{
		return false;
	}

	static const char* const kArb[] = {
		"glCreateShaderObjectARB",
		"glShaderSourceARB",
		"glCompileShaderARB",
		"glGetObjectParameterivARB",
		"glGetInfoLogARB",
		"glCreateProgramObjectARB",
		"glAttachObjectARB",
		"glLinkProgramARB",
		"glUseProgramObjectARB",
		"glGetUniformLocationARB",
		"glGetAttribLocationARB",
		"glVertexAttribPointerARB",
		"glEnableVertexAttribArrayARB",
		"glDisableVertexAttribArrayARB",
	};
	return HasAllProcs(kArb, sizeof(kArb) / sizeof(kArb[0]));
}

bool DetectVao(int versionMajor, int versionMinor)
{
	const bool apiPresent =
		VersionAtLeast(versionMajor, versionMinor, 3, 0) ||
		HasExtension("GL_ARB_vertex_array_object", versionMajor, versionMinor);
	if (!apiPresent)
		return false;

	// ARB_vertex_array_object uses the same unprefixed entry point names on Windows ICDs.
	static const char* const kRequired[] = {
		"glGenVertexArrays",
		"glBindVertexArray",
		"glDeleteVertexArrays",
	};
	return HasAllProcs(kRequired, sizeof(kRequired) / sizeof(kRequired[0]));
}

bool DetectFbo(int versionMajor, int versionMinor)
{
	const bool apiPresent =
		VersionAtLeast(versionMajor, versionMinor, 3, 0) ||
		HasExtension("GL_ARB_framebuffer_object", versionMajor, versionMinor) ||
		HasExtension("GL_EXT_framebuffer_object", versionMajor, versionMinor);
	if (!apiPresent)
		return false;

	if (HasProc("glBindFramebuffer") && HasProc("glGenFramebuffers") && HasProc("glDeleteFramebuffers"))
		return true;

	if (HasExtension("GL_EXT_framebuffer_object", versionMajor, versionMinor) &&
	    HasProc("glBindFramebufferEXT") && HasProc("glGenFramebuffersEXT") &&
	    HasProc("glDeleteFramebuffersEXT"))
	{
		return true;
	}

	return false;
}

bool DetectInstancing(int versionMajor, int versionMinor)
{
	const bool apiPresent =
		VersionAtLeast(versionMajor, versionMinor, 3, 1) ||
		HasExtension("GL_ARB_draw_instanced", versionMajor, versionMinor) ||
		HasExtension("GL_ARB_instanced_arrays", versionMajor, versionMinor);
	if (!apiPresent)
		return false;

	return HasProc("glDrawArraysInstanced") || HasProc("glDrawArraysInstancedARB");
}

bool DetectSsbo(int versionMajor, int versionMinor)
{
	// SSBO is GL 4.3 / ARB_shader_storage_buffer_object — typically false on pure 3.3.
	const bool apiPresent =
		VersionAtLeast(versionMajor, versionMinor, 4, 3) ||
		HasExtension("GL_ARB_shader_storage_buffer_object", versionMajor, versionMinor);
	if (!apiPresent)
		return false;
	return HasProc("glBindBufferBase") && HasProc("glShaderStorageBlockBinding");
}

bool DetectCompute(int versionMajor, int versionMinor)
{
	const bool apiPresent =
		VersionAtLeast(versionMajor, versionMinor, 4, 3) ||
		HasExtension("GL_ARB_compute_shader", versionMajor, versionMinor);
	if (!apiPresent)
		return false;
	return HasProc("glDispatchCompute");
}

const char* ContextModeToString(GLContextMode mode)
{
	switch (mode)
	{
	case GL_CONTEXT_MODE_LEGACY: return "LEGACY";
	case GL_CONTEXT_MODE_OGL330_COMPATIBILITY: return "OGL330_COMPATIBILITY";
	default: return "UNKNOWN";
	}
}

void LogCapabilities(const GLCapabilitiesInfo& caps)
{
	g_ErrorReport.Write("<OpenGL capabilities probe>\r\n");
	g_ErrorReport.Write("ContextMode\t: %s\r\n", ContextModeToString(caps.contextMode));
	g_ErrorReport.Write("Vendor\t\t: %s\r\n", caps.vendor);
	g_ErrorReport.Write("Renderer\t\t: %s\r\n", caps.renderer);
	g_ErrorReport.Write("GL_VERSION\t: %s\r\n", caps.version);
	g_ErrorReport.Write("Parsed version\t: %d.%d\r\n", caps.versionMajor, caps.versionMinor);
	g_ErrorReport.Write("GLSL version\t: %s\r\n",
	                    caps.glslVersion[0] ? caps.glslVersion : "(unavailable)");
	g_ErrorReport.Write("VBO\t\t: %s\r\n", caps.hasVbo ? "yes" : "no");
	g_ErrorReport.Write("VAO\t\t: %s\r\n", caps.hasVao ? "yes" : "no");
	g_ErrorReport.Write("UBO\t\t: %s\r\n", caps.hasUbo ? "yes" : "no");
	g_ErrorReport.Write("GLSL shaders\t: %s\r\n", caps.hasGlslShaders ? "yes" : "no");
	g_ErrorReport.Write("FBO\t\t: %s\r\n", caps.hasFbo ? "yes" : "no");
	g_ErrorReport.Write("glDrawArrays\t: %s\r\n", caps.hasDrawArrays ? "yes" : "no");
	g_ErrorReport.Write("glDrawElements\t: %s\r\n", caps.hasDrawElements ? "yes" : "no");
	g_ErrorReport.Write("Instancing\t: %s\r\n", caps.hasInstancing ? "yes" : "no");
	g_ErrorReport.Write("SSBO\t\t: %s\r\n", caps.hasSsbo ? "yes" : "no");
	g_ErrorReport.Write("Compute\t\t: %s\r\n", caps.hasCompute ? "yes" : "no");
	g_ErrorReport.Write("GPU skinning prerequisites (VBO+GLSL+UBO+DrawArrays)\t: %s\r\n",
	                    caps.supportsGpuSkinningPrerequisites ? "yes" : "no");
	g_ErrorReport.Write(
		"Note\t\t: probe only; legacy immediate-mode renderer remains the default path.\r\n");
}
} // namespace

void GLCapabilities_Initialize(bool forceReinit)
{
	if (g_caps.initialized && !forceReinit)
		return;

	memset(&g_caps, 0, sizeof(g_caps));

	if (wglGetCurrentContext() == nullptr || wglGetCurrentDC() == nullptr)
	{
		g_ErrorReport.Write("<OpenGL capabilities probe>\r\n");
		g_ErrorReport.Write("Skipped\t\t: no current WGL context.\r\n");
		return;
	}

	// Drop any pre-existing GL error so the probe does not inherit stale state.
	while (glGetError() != GL_NO_ERROR)
	{
	}

	CopyCString(g_caps.vendor, sizeof(g_caps.vendor),
	            reinterpret_cast<const char*>(glGetString(GL_VENDOR)));
	CopyCString(g_caps.renderer, sizeof(g_caps.renderer),
	            reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
	CopyCString(g_caps.version, sizeof(g_caps.version),
	            reinterpret_cast<const char*>(glGetString(GL_VERSION)));
	ParseVersion(g_caps.version, &g_caps.versionMajor, &g_caps.versionMinor);

	if (OGL330_IsCompatibilityActive())
		g_caps.contextMode = GL_CONTEXT_MODE_OGL330_COMPATIBILITY;
	else
		g_caps.contextMode = GL_CONTEXT_MODE_LEGACY;

	// Core 1.1 entry points from opengl32 — available whenever a GL context is current.
	g_caps.hasDrawArrays = true;
	g_caps.hasDrawElements = true;

	g_caps.hasVbo = DetectVbo(g_caps.versionMajor, g_caps.versionMinor);
	g_caps.hasVao = DetectVao(g_caps.versionMajor, g_caps.versionMinor);
	g_caps.hasUbo = DetectUbo(g_caps.versionMajor, g_caps.versionMinor);
	g_caps.hasGlslShaders = DetectGlslShaders(g_caps.versionMajor, g_caps.versionMinor);
	g_caps.hasFbo = DetectFbo(g_caps.versionMajor, g_caps.versionMinor);
	g_caps.hasInstancing = DetectInstancing(g_caps.versionMajor, g_caps.versionMinor);
	g_caps.hasSsbo = DetectSsbo(g_caps.versionMajor, g_caps.versionMinor);
	g_caps.hasCompute = DetectCompute(g_caps.versionMajor, g_caps.versionMinor);

	if (g_caps.hasGlslShaders)
	{
		CopyCString(g_caps.glslVersion, sizeof(g_caps.glslVersion),
		            reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION)));
	}

	g_caps.supportsGpuSkinningPrerequisites =
		g_caps.hasVbo && g_caps.hasGlslShaders && g_caps.hasUbo && g_caps.hasDrawArrays;

	// Clear errors raised by optional queries (e.g. GLSL string on odd drivers).
	while (glGetError() != GL_NO_ERROR)
	{
	}

	g_caps.initialized = true;
	LogCapabilities(g_caps);
}

const GLCapabilitiesInfo& GLCapabilities_Get()
{
	return g_caps;
}

bool GLCapabilities_SupportsFutureGpuSkinning()
{
	return g_caps.initialized && g_caps.supportsGpuSkinningPrerequisites;
}
