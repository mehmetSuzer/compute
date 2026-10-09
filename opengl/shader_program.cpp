
#include <fstream>
#include <sstream>
#include "glad/glad.h"
#include "error.hpp"
#include <glm/gtc/type_ptr.hpp>
#include "shader_program.hpp"

std::string ShaderProgram::ReadFile(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open())
    {
        throw std::runtime_error("Failed to read file: " + filePath);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

unsigned int ShaderProgram::CreateShader(const std::string& shaderPath, unsigned int type)
{
    std::string shaderCode = ReadFile(shaderPath);
    const char* shaderCodePtr = shaderCode.c_str();
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &shaderCodePtr, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (success != GL_TRUE)
    {
        GLint infoLogLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLogLength);

        std::string infoLog;
        if (infoLogLength > 0)
        {
            infoLog.resize(static_cast<size_t>(infoLogLength));
            glGetShaderInfoLog(shader, infoLogLength, nullptr, infoLog.data());
        }
        glDeleteShader(shader);

        const std::string message = std::string("Failed to compile shader file: ") + shaderPath + "\n" + infoLog;
        throw std::runtime_error(message);
    }

    return shader;
}

void ShaderProgram::Link() const
{
    glLinkProgram(m_ID);
    GLint success = GL_FALSE;
    glGetProgramiv(m_ID, GL_LINK_STATUS, &success);
        
    if (success != GL_TRUE)
    {
        GLint infoLogLength = 0;
        glGetProgramiv(m_ID, GL_INFO_LOG_LENGTH, &infoLogLength);

        std::string infoLog;
        if (infoLogLength > 0)
        {
            infoLog.resize(static_cast<size_t>(infoLogLength));
            glGetProgramInfoLog(m_ID, infoLogLength, nullptr, infoLog.data());
        }

        const std::string message = "Failed to link the shader program:\n" + infoLog;
        throw std::runtime_error(message);
    }
}

void ShaderProgram::Validate() const
{
    glValidateProgram(m_ID);
    GLint success = GL_FALSE;
    glGetProgramiv(m_ID, GL_VALIDATE_STATUS, &success);
        
    if (success != GL_TRUE)
    {
        GLint infoLogLength = 0;
        glGetProgramiv(m_ID, GL_INFO_LOG_LENGTH, &infoLogLength);

        std::string infoLog;
        if (infoLogLength > 0)
        {
            infoLog.resize(static_cast<size_t>(infoLogLength));
            glGetProgramInfoLog(m_ID, infoLogLength, nullptr, infoLog.data());
        }

        const std::string message = "Failed to validate the shader program:\n" + infoLog;
        throw std::runtime_error(message);
    }
}

int ShaderProgram::GetUniformLocation(const char* uniform) const
{
    const GLint location = glGetUniformLocation(m_ID, uniform);
    glCheckErrors();
    assert(location != -1);
    return location;
}

ShaderProgram::ShaderProgram(const std::string& computeShaderPath)
{
    const GLuint computeShader = CreateShader(computeShaderPath, GL_COMPUTE_SHADER);
    m_ID = glCreateProgram();
    glAttachShader(m_ID, computeShader);
    Link();
    Validate();
    glDetachShader(m_ID, computeShader);
    glDeleteShader(computeShader);
}

ShaderProgram::ShaderProgram(
    const std::string& vertexShaderPath, 
    const std::string& fragmentShaderPath)
{
    const GLuint vertexShader = CreateShader(vertexShaderPath, GL_VERTEX_SHADER);
    const GLuint fragmentShader = CreateShader(fragmentShaderPath, GL_FRAGMENT_SHADER);
    m_ID = glCreateProgram();
    glAttachShader(m_ID, vertexShader);
    glAttachShader(m_ID, fragmentShader);
    Link();
    Validate();
    glDetachShader(m_ID, vertexShader);
    glDetachShader(m_ID, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

ShaderProgram::ShaderProgram(
    const std::string& vertexShaderPath, 
    const std::string& geometryShaderPath, 
    const std::string& fragmentShaderPath)
{
    const GLuint vertexShader = CreateShader(vertexShaderPath, GL_VERTEX_SHADER);
    const GLuint geometryShader = CreateShader(geometryShaderPath, GL_GEOMETRY_SHADER);
    const GLuint fragmentShader = CreateShader(fragmentShaderPath, GL_FRAGMENT_SHADER);
    m_ID = glCreateProgram();
    glAttachShader(m_ID, vertexShader);
    glAttachShader(m_ID, geometryShader);
    glAttachShader(m_ID, fragmentShader);
    Link();
    Validate();
    glDetachShader(m_ID, vertexShader);
    glDetachShader(m_ID, geometryShader);
    glDetachShader(m_ID, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(geometryShader);
    glDeleteShader(fragmentShader);
}

ShaderProgram::ShaderProgram(
    const std::string& vertexShaderPath, 
    const std::string& tessControlShaderPath, 
    const std::string& tessEvaluationShaderPath, 
    const std::string& fragmentShaderPath)
{
    const GLuint vertexShader = CreateShader(vertexShaderPath, GL_VERTEX_SHADER);
    const GLuint tessControlShader = CreateShader(tessControlShaderPath, GL_TESS_CONTROL_SHADER);
    const GLuint tessEvaluationShader = CreateShader(tessEvaluationShaderPath, GL_TESS_EVALUATION_SHADER);
    const GLuint fragmentShader = CreateShader(fragmentShaderPath, GL_FRAGMENT_SHADER);
    m_ID = glCreateProgram();
    glAttachShader(m_ID, vertexShader);
    glAttachShader(m_ID, tessControlShader);
    glAttachShader(m_ID, tessEvaluationShader);
    glAttachShader(m_ID, fragmentShader);
    Link();
    Validate();
    glDetachShader(m_ID, vertexShader);
    glDetachShader(m_ID, tessControlShader);
    glDetachShader(m_ID, tessEvaluationShader);
    glDetachShader(m_ID, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(tessControlShader);
    glDeleteShader(tessEvaluationShader);
    glDeleteShader(fragmentShader);
}

ShaderProgram::ShaderProgram(
    const std::string& vertexShaderPath, 
    const std::string& tessControlShaderPath, 
    const std::string& tessEvaluationShaderPath, 
    const std::string& geometryShaderPath,
    const std::string& fragmentShaderPath)
{
    const GLuint vertexShader = CreateShader(vertexShaderPath, GL_VERTEX_SHADER);
    const GLuint tessControlShader = CreateShader(tessControlShaderPath, GL_TESS_CONTROL_SHADER);
    const GLuint tessEvaluationShader = CreateShader(tessEvaluationShaderPath, GL_TESS_EVALUATION_SHADER);
    const GLuint geometryShader = CreateShader(geometryShaderPath, GL_GEOMETRY_SHADER);
    const GLuint fragmentShader = CreateShader(fragmentShaderPath, GL_FRAGMENT_SHADER);
    m_ID = glCreateProgram();
    glAttachShader(m_ID, vertexShader);
    glAttachShader(m_ID, tessControlShader);
    glAttachShader(m_ID, tessEvaluationShader);
    glAttachShader(m_ID, geometryShader);
    glAttachShader(m_ID, fragmentShader);
    Link();
    Validate();
    glDetachShader(m_ID, vertexShader);
    glDetachShader(m_ID, tessControlShader);
    glDetachShader(m_ID, tessEvaluationShader);
    glDetachShader(m_ID, geometryShader);
    glDetachShader(m_ID, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(tessControlShader);
    glDeleteShader(tessEvaluationShader);
    glDeleteShader(geometryShader);
    glDeleteShader(fragmentShader);
}

ShaderProgram::~ShaderProgram() noexcept
{
    glDeleteProgram(m_ID);
}

void ShaderProgram::Use() const noexcept
{
    glUseProgram(m_ID);
}

void ShaderProgram::SetUniform(const char* uniform, int value)
{
    glUniform1i(GetUniformLocation(uniform), value);
}

void ShaderProgram::SetUniform(const char* uniform, unsigned int value)
{
    glUniform1ui(GetUniformLocation(uniform), value);
}

void ShaderProgram::SetUniform(const char* uniform, float value)
{
    glUniform1f(GetUniformLocation(uniform), value);
}

void ShaderProgram::SetUniform(const char* uniform, const glm::ivec2& vector)
{
    glUniform2i(GetUniformLocation(uniform), vector[0], vector[1]);
}

void ShaderProgram::SetUniform(const char* uniform, const glm::ivec3& vector)
{
    glUniform3i(GetUniformLocation(uniform), vector[0], vector[1], vector[2]);
}

void ShaderProgram::SetUniform(const char* uniform, const glm::ivec4& vector)
{
    glUniform4i(GetUniformLocation(uniform), vector[0], vector[1], vector[2], vector[3]);
}

void ShaderProgram::SetUniform(const char* uniform, const glm::vec2& vector)
{
    glUniform2f(GetUniformLocation(uniform), vector[0], vector[1]);
}

void ShaderProgram::SetUniform(const char* uniform, const glm::vec3& vector)
{
    glUniform3f(GetUniformLocation(uniform), vector[0], vector[1], vector[2]);
}

void ShaderProgram::SetUniform(const char* uniform, const glm::vec4& vector)
{
    glUniform4f(GetUniformLocation(uniform), vector[0], vector[1], vector[2], vector[3]);
}
    
void ShaderProgram::SetUniform(const char* uniform, const glm::mat2& matrix)
{
    glUniformMatrix2fv(GetUniformLocation(uniform), 1, GL_FALSE, glm::value_ptr(matrix));
}

void ShaderProgram::SetUniform(const char* uniform, const glm::mat2x3& matrix)
{
    glUniformMatrix2x3fv(GetUniformLocation(uniform), 1, GL_FALSE, glm::value_ptr(matrix));
}

void ShaderProgram::SetUniform(const char* uniform, const glm::mat2x4& matrix)
{
    glUniformMatrix2x4fv(GetUniformLocation(uniform), 1, GL_FALSE, glm::value_ptr(matrix));
}

void ShaderProgram::SetUniform(const char* uniform, const glm::mat3x2& matrix)
{
    glUniformMatrix3x2fv(GetUniformLocation(uniform), 1, GL_FALSE, glm::value_ptr(matrix));
}

void ShaderProgram::SetUniform(const char* uniform, const glm::mat3& matrix)
{
    glUniformMatrix3fv(GetUniformLocation(uniform), 1, GL_FALSE, glm::value_ptr(matrix));
}

void ShaderProgram::SetUniform(const char* uniform, const glm::mat3x4& matrix)
{
    glUniformMatrix3x4fv(GetUniformLocation(uniform), 1, GL_FALSE, glm::value_ptr(matrix));
}

void ShaderProgram::SetUniform(const char* uniform, const glm::mat4x2& matrix)
{
    glUniformMatrix4x2fv(GetUniformLocation(uniform), 1, GL_FALSE, glm::value_ptr(matrix));
}

void ShaderProgram::SetUniform(const char* uniform, const glm::mat4x3& matrix)
{
    glUniformMatrix4x3fv(GetUniformLocation(uniform), 1, GL_FALSE, glm::value_ptr(matrix));
}

void ShaderProgram::SetUniform(const char* uniform, const glm::mat4& matrix)
{
    glUniformMatrix4fv(GetUniformLocation(uniform), 1, GL_FALSE, glm::value_ptr(matrix));
}

