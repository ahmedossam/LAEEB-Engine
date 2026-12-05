#include "Shader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <set>

static std::set<std::string> warnedUniforms;

Shader* Shader::instance()
{
    static Shader* s = new Shader();
    return s;
}

Shader::Shader() : m_activeProgramID(0)
{
}

// ─── Program lifecycle ────────────────────────────────────────────────────────

bool Shader::CreateProgram(const std::string& name)
{
    DestroyProgram(name);
    GLuint id = glCreateProgram();
    if (id == 0)
    {
        std::cout << "ERROR: Failed to create shader program '" << name << "'" << std::endl;
        return false;
    }
    m_programs[name] = id;
    return true;
}

bool Shader::BuildProgram(const std::string& name,
                          const std::string& vertPath,
                          const std::string& fragPath)
{
    return CreateProgram(name) && CompileShaders(name, vertPath, fragPath) && LinkProgram(name);
}

bool Shader::CompileShaders(const std::string& name,
                             const std::string& vertPath,
                             const std::string& fragPath)
{
    auto it = m_programs.find(name);
    if (it == m_programs.end())
    {
        std::cout << "ERROR: Program '" << name << "' not created yet." << std::endl;
        return false;
    }
    GLuint programID = it->second;

    GLuint vertID = glCreateShader(GL_VERTEX_SHADER);
    GLuint fragID = glCreateShader(GL_FRAGMENT_SHADER);

    if (!loadAndCompile(vertID, vertPath) || !loadAndCompile(fragID, fragPath))
    {
        glDeleteShader(vertID);
        glDeleteShader(fragID);
        return false;
    }

    glAttachShader(programID, vertID);
    glAttachShader(programID, fragID);

    // Store temp IDs so LinkProgram can detach & delete them
    // We encode them in a secondary map keyed by programID
    // Simple approach: link immediately here to keep it clean
    glLinkProgram(programID);

    GLint success;
    glGetProgramiv(programID, GL_LINK_STATUS, &success);
    if (!success)
    {
        char log[512];
        glGetProgramInfoLog(programID, 512, nullptr, log);
        std::cout << "ERROR: Shader program '" << name << "' link failed:\n" << log << std::endl;
        glDetachShader(programID, vertID);
        glDetachShader(programID, fragID);
        glDeleteShader(vertID);
        glDeleteShader(fragID);
        return false;
    }

    glDetachShader(programID, vertID);
    glDetachShader(programID, fragID);
    glDeleteShader(vertID);
    glDeleteShader(fragID);

    return true;
}

bool Shader::LinkProgram(const std::string& name)
{
    // Linking is already done inside CompileShaders for simplicity.
    // This method is kept for API compatibility and does nothing extra.
    return m_programs.count(name) > 0;
}

void Shader::DestroyProgram(const std::string& name)
{
    auto it = m_programs.find(name);
    if (it != m_programs.end())
    {
        if (m_activeProgramID == it->second)
            m_activeProgramID = 0;
        glDeleteProgram(it->second);
        m_programs.erase(it);
    }
}

// ─── Activate ────────────────────────────────────────────────────────────────

void Shader::UseProgram(const std::string& name)
{
    auto it = m_programs.find(name);
    if (it == m_programs.end())
    {
        std::cout << "WARNING: UseProgram — unknown program '" << name << "'" << std::endl;
        return;
    }
    m_activeProgramID = it->second;
    glUseProgram(m_activeProgramID);
}

GLuint Shader::getProgramID(const std::string& name)
{
    auto it = m_programs.find(name);
    return (it != m_programs.end()) ? it->second : 0;
}

GLuint Shader::getShaderProgramID()
{
    return m_activeProgramID;
}

// ─── Internal helpers ─────────────────────────────────────────────────────────

bool Shader::loadAndCompile(GLuint shaderID, const std::string& filePath)
{
    std::ifstream file(filePath);
    if (!file)
    {
        std::cout << "ERROR: Cannot open shader file: " << filePath << std::endl;
        return false;
    }

    std::stringstream buf;
    buf << file.rdbuf();
    std::string src = buf.str();
    const char* srcPtr = src.c_str();

    glShaderSource(shaderID, 1, &srcPtr, nullptr);
    glCompileShader(shaderID);

    GLint success;
    glGetShaderiv(shaderID, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char log[512];
        glGetShaderInfoLog(shaderID, 512, nullptr, log);
        std::cout << "ERROR: Shader compile failed (" << filePath << "):\n" << log << std::endl;
        return false;
    }
    return true;
}

// ─── Uniform senders ─────────────────────────────────────────────────────────

#define GET_LOC(name)                                                          \
    GLint location = glGetUniformLocation(m_activeProgramID, (name).c_str()); \
    if (location == -1) {                                                      \
        if (warnedUniforms.find(name) == warnedUniforms.end()) {              \
            std::cout << "WARNING: Uniform '" << (name)                       \
                      << "' not found." << std::endl;                         \
            warnedUniforms.insert(name);                                       \
        }                                                                      \
        return false;                                                          \
    }

bool Shader::sendUniformData(const std::string& uniformName, GLfloat data)
{
    GET_LOC(uniformName);
    glUniform1f(location, data);
    return true;
}

bool Shader::sendUniformData(const std::string& uniformName, GLint data)
{
    GET_LOC(uniformName);
    glUniform1i(location, data);
    return true;
}

bool Shader::sendUniformData(const std::string& uniformName, GLuint data)
{
    GET_LOC(uniformName);
    glUniform1ui(location, data);
    return true;
}

bool Shader::sendUniformData(const std::string& uniformName, GLfloat x, GLfloat y)
{
    GET_LOC(uniformName);
    glUniform2f(location, x, y);
    return true;
}

bool Shader::sendUniformData(const std::string& uniformName, GLfloat x, GLfloat y, GLfloat z)
{
    GET_LOC(uniformName);
    glUniform3f(location, x, y, z);
    return true;
}

bool Shader::sendUniformData(const std::string& uniformName, GLfloat x, GLfloat y, GLfloat z, GLfloat w)
{
    GET_LOC(uniformName);
    glUniform4f(location, x, y, z, w);
    return true;
}

bool Shader::sendUniformData(const std::string& uniformName, const glm::mat4& matrix)
{
    GET_LOC(uniformName);
    glUniformMatrix4fv(location, 1, GL_FALSE, &matrix[0][0]);
    return true;
}
