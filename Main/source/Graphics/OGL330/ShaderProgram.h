#pragma once

#include <string>

// Minimal GLSL program helper for the OGL330 smoke test.

class ShaderProgram
{
public:
	ShaderProgram();
	~ShaderProgram();
	ShaderProgram(const ShaderProgram&) = delete;
	ShaderProgram& operator=(const ShaderProgram&) = delete;

	bool LoadFromFiles(const char* vertexPath, const char* fragmentPath);
	void Use() const;
	void Unuse() const;
	void Destroy();

	GLuint GetHandle() const { return m_program; }
	bool IsValid() const { return m_program != 0; }

	GLint GetUniformLocation(const char* name) const;

private:
	GLuint m_program;
	HGLRC m_context = nullptr;
	std::string m_lastError;

	static bool ReadFileText(const char* path, std::string& outText);
	static GLuint CompileShader(GLenum type, const char* source, const char* label);
	bool LinkProgram(GLuint vs, GLuint fs);
};
