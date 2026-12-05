#ifndef SHADER_H
#define SHADER_H

#include <string>
#include <map>
#include "glad.h"
#include <glm.hpp>

// Shader Manager — singleton that owns multiple named GL programs.
// Call CreateProgram / CompileShaders / LinkProgram once per program name,
// then UseProgram("name") before drawing.  All sendUniformData calls operate
// on the currently active program.
class Shader
{
public:
    static Shader* instance();

    // --- Program lifecycle ---
    bool CreateProgram(const std::string& name);
    bool CompileShaders(const std::string& name,
                        const std::string& vertPath,
                        const std::string& fragPath);
    bool LinkProgram(const std::string& name);
    bool BuildProgram(const std::string& name,
                      const std::string& vertPath,
                      const std::string& fragPath);
    void DestroyProgram(const std::string& name);

    // --- Activate a program ---
    void   UseProgram(const std::string& name);
    GLuint getProgramID(const std::string& name);
    GLuint getShaderProgramID();   // returns active program ID (backward compat)

    // --- Uniform senders (operate on active program) ---
    bool sendUniformData(const std::string& uniformName, GLfloat data);
    bool sendUniformData(const std::string& uniformName, GLint   data);
    bool sendUniformData(const std::string& uniformName, GLuint  data);

    bool sendUniformData(const std::string& uniformName, GLfloat x, GLfloat y);
    bool sendUniformData(const std::string& uniformName, GLfloat x, GLfloat y, GLfloat z);
    bool sendUniformData(const std::string& uniformName, GLfloat x, GLfloat y, GLfloat z, GLfloat w);

    bool sendUniformData(const std::string& uniformName, const glm::mat4& matrix);

private:
    Shader();
    Shader(const Shader&);
    Shader& operator=(const Shader&);

    bool loadAndCompile(GLuint shaderID, const std::string& filePath);

private:
    std::map<std::string, GLuint> m_programs;      // name -> GL program ID
    GLuint                        m_activeProgramID = 0;
};

#endif // SHADER_H
