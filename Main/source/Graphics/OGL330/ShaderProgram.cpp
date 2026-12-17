#include "stdafx.h"

#include "Graphics/OGL330/OGL330Config.h"
#include "Graphics/OGL330/ShaderProgram.h"
#include "Graphics/OGL330/OGL330Context.h"

#include <fstream>
#include <sstream>
#include <vector>

ShaderProgram::ShaderProgram()
	: m_program(0)
{
}

ShaderProgram::~ShaderProgram()
{
	Destroy();
}

void ShaderProgram::Destroy()
{
	if (m_program != 0)
	{
		if (wglGetCurrentContext() == m_context && glDeleteProgram)
			glDeleteProgram(m_program);
		m_program = 0;
		m_context = nullptr;
	}
}

bool ShaderProgram::ReadFileText(const char* path, std::string& outText)
{
	outText.clear();
	if (path == nullptr || path[0] == '\0')
		return false;

	std::ifstream file(path, std::ios::in | std::ios::binary);
	if (!file.is_open())
		return false;

	std::ostringstream ss;
	ss << file.rdbuf();
	outText = ss.str();
	return !outText.empty();
}

GLuint ShaderProgram::CompileShader(GLenum type, const char* source, const char* label)
{
	GLuint shader = glCreateShader(type);
	if (shader == 0)
	{
		OGL330_Log("%s: glCreateShader failed", label ? label : "shader");
		return 0;
	}

	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);

	GLint status = GL_FALSE;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
	if (status != GL_TRUE)
	{
		GLint logLen = 0;
		glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
		std::vector<char> info(static_cast<size_t>(logLen > 1 ? logLen : 1));
		info[0] = '\0';
		if (logLen > 1)
			glGetShaderInfoLog(shader, logLen, nullptr, info.data());
		OGL330_Log("%s compile FAILED: %s", label ? label : "shader", info.data());
		glDeleteShader(shader);
		return 0;
	}

	OGL330_Log("%s compiled", label ? label : "shader");
	return shader;
}

bool ShaderProgram::LinkProgram(GLuint vs, GLuint fs)
{
	m_context = wglGetCurrentContext();
	m_program = glCreateProgram();
	if (m_program == 0)
	{
		OGL330_Log("glCreateProgram failed");
		return false;
	}

	glAttachShader(m_program, vs);
	glAttachShader(m_program, fs);
	glLinkProgram(m_program);

	GLint status = GL_FALSE;
	glGetProgramiv(m_program, GL_LINK_STATUS, &status);
	if (status != GL_TRUE)
	{
		GLint logLen = 0;
		glGetProgramiv(m_program, GL_INFO_LOG_LENGTH, &logLen);
		std::vector<char> info(static_cast<size_t>(logLen > 1 ? logLen : 1));
		info[0] = '\0';
		if (logLen > 1)
			glGetProgramInfoLog(m_program, logLen, nullptr, info.data());
		OGL330_Log("program link FAILED: %s", info.data());
		glDeleteProgram(m_program);
		m_program = 0;
		return false;
	}

	OGL330_Log("program linked");
	return true;
}

bool ShaderProgram::LoadFromFiles(const char* vertexPath, const char* fragmentPath)
{
	Destroy();
	if (!wglGetCurrentContext() || !OGL330_GetInfo().glewInitialized) return false;

	std::string vsSrc;
	std::string fsSrc;
	if (!ReadFileText(vertexPath, vsSrc))
	{
		OGL330_Log("failed to read vertex shader: %s", vertexPath ? vertexPath : "(null)");
		return false;
	}
	if (!ReadFileText(fragmentPath, fsSrc))
	{
		OGL330_Log("failed to read fragment shader: %s", fragmentPath ? fragmentPath : "(null)");
		return false;
	}

	GLuint vs = CompileShader(GL_VERTEX_SHADER, vsSrc.c_str(), "basic.vs");
	if (vs == 0)
		return false;

	GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fsSrc.c_str(), "basic.fs");
	if (fs == 0)
	{
		glDeleteShader(vs);
		return false;
	}

	const bool ok = LinkProgram(vs, fs);
	glDeleteShader(vs);
	glDeleteShader(fs);
	return ok;
}

void ShaderProgram::Use() const
{
	if (m_program != 0)
		glUseProgram(m_program);
}

void ShaderProgram::Unuse() const
{
	glUseProgram(0);
}

GLint ShaderProgram::GetUniformLocation(const char* name) const
{
	if (m_program == 0 || name == nullptr)
		return -1;
	return glGetUniformLocation(m_program, name);
}
