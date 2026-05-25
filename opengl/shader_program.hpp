
#pragma once

#include <iostream>
#include <glm/glm.hpp>

class ShaderProgram final
{
private:
    unsigned int m_ID = 0u;

    static std::string ReadFile(const std::string& filePath);
    static unsigned int CreateShader(const std::string& shaderPath, unsigned int type);

    void Link() const;
    void Validate() const;

    int GetUniformLocation(const char* uniform) const;

public:
    ShaderProgram(
        const std::string& computeShaderPath);
    ShaderProgram(
        const std::string& vertexShaderPath, 
        const std::string& fragmentShaderPath);
    ShaderProgram(
        const std::string& vertexShaderPath, 
        const std::string& geometryShaderPath, 
        const std::string& fragmentShaderPath);
    ShaderProgram(
        const std::string& vertexShaderPath, 
        const std::string& tessControlShaderPath, 
        const std::string& tessEvaluationShaderPath, 
        const std::string& fragmentShaderPath);
    ShaderProgram(
        const std::string& vertexShaderPath, 
        const std::string& tessControlShaderPath, 
        const std::string& tessEvaluationShaderPath, 
        const std::string& geometryShaderPath,
        const std::string& fragmentShaderPath);

    ~ShaderProgram() noexcept;

    void Use() const noexcept;

    void SetUniform(const char* uniform, int value);
    void SetUniform(const char* uniform, unsigned int value);
    void SetUniform(const char* uniform, float value);

    void SetUniform(const char* uniform, const glm::ivec2& vector);
    void SetUniform(const char* uniform, const glm::ivec3& vector);
    void SetUniform(const char* uniform, const glm::ivec4& vector);

    void SetUniform(const char* uniform, const glm::vec2& vector);
    void SetUniform(const char* uniform, const glm::vec3& vector);
    void SetUniform(const char* uniform, const glm::vec4& vector);
    
    void SetUniform(const char* uniform, const glm::mat2& matrix);
    void SetUniform(const char* uniform, const glm::mat2x3& matrix);
    void SetUniform(const char* uniform, const glm::mat2x4& matrix);
    void SetUniform(const char* uniform, const glm::mat3x2& matrix);
    void SetUniform(const char* uniform, const glm::mat3& matrix);
    void SetUniform(const char* uniform, const glm::mat3x4& matrix);
    void SetUniform(const char* uniform, const glm::mat4x2& matrix);
    void SetUniform(const char* uniform, const glm::mat4x3& matrix);
    void SetUniform(const char* uniform, const glm::mat4& matrix);
};

