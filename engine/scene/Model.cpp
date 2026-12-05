#include "Model.h"
#include "Shader.h"
#include <iostream>
#include <gtc/matrix_transform.hpp>

Model::Model() {}
bool Model::Load(const std::string& filePath) {
    m_meshes.clear();
    m_loaded = false;
    std::cout << "ERROR: Assimp not available, cannot load '" << filePath << "'\n";
    return false;
}
void Model::Update() { m_modelMatrix = m_transform.Matrix(); }
void Model::Render() {
    if (!m_loaded) return;
    Shader* myShader = Shader::instance();
    myShader->UseProgram("main");
    myShader->sendUniformData("model", m_modelMatrix);
    myShader->sendUniformData("islit", (int)1);
    m_material.Apply(*myShader);
    for (auto& mesh : m_meshes) mesh.Render();
}
void Model::SetPosition(float x, float y, float z) { m_transform.SetPosition({ x, y, z }); }
void Model::SetScale(float x, float y, float z)    { m_transform.SetScale({ x, y, z }); }
void Model::SetRotation(float angleDeg, glm::vec3 axis) { m_transform.SetRotationDegrees(axis * angleDeg); }
void Model::SetMaterial(glm::vec3 ambient, glm::vec3 diffuse, glm::vec3 specular, float shininess) {
    m_material.ambient = ambient; m_material.diffuse = diffuse; m_material.specular = specular; m_material.shininess = glm::max(shininess, 1.0f);
}
