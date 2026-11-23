#include "Shader.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <glad/gl.h>

#include "TrackerMacros.h"

namespace
{
	std::string ReadFile(const std::filesystem::path& path)
	{
		std::ifstream file(path);
		if (!file)
		{
			throw std::runtime_error("Unable to open shader " + path.string());
		}

		std::stringstream contents;
		contents << file.rdbuf();
		return contents.str();
	}

	GLuint CompileShader(GLenum type, const std::filesystem::path& path)
	{
		const std::string source = ReadFile(path);
		const char* sourcePointer = source.c_str();

		GLuint shader = glCreateShader(type);
		glShaderSource(shader, 1, &sourcePointer, nullptr);
		glCompileShader(shader);

		GLint compiled = GL_FALSE;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
		if (compiled == GL_FALSE)
		{
			char log[1024] = {};
			glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
			glDeleteShader(shader);
			throw std::runtime_error("Failed to compile " + path.string() + ":\n" + log);
		}

		return shader;
	}
}

uint32_t LoadShaderProgram(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath)
{
	GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexPath);
	GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentPath);

	GLuint program = glCreateProgram();
	glAttachShader(program, vertexShader);
	glAttachShader(program, fragmentShader);
	glLinkProgram(program);

	// shader objects are no longer needed
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	GLint linked = GL_FALSE;
	glGetProgramiv(program, GL_LINK_STATUS, &linked);
	if (linked == GL_FALSE)
	{
		char log[1024] = {};
		glGetProgramInfoLog(program, sizeof(log), nullptr, log);
		glDeleteProgram(program);
		throw std::runtime_error("Failed to link " + vertexPath.string() + ":\n" + log);
	}

	return program;
}
