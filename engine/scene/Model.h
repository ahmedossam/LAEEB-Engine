#ifndef MODEL_H
#define MODEL_H

#include <string>
#include <vector>
#include <glm.hpp>
#include "Mesh.h"
#include "Transform.h"
#include "Material.h"

// Forward-declare Assimp types so Model.h doesn't pull in assimp headers





// Loads a 3D model from any format Assimp supports (.obj, .fbx, .gltf, etc.)
// Each loaded mesh is stored internally. Call Load() then Render() every frame.
class Model
{
public:
    Model();
    ~Model() = default;

    // Loads the model file.  Returns true on success.
    bool Load(const std::string& filePath);

    // Rebuilds the model matrix from current position/scale/rotation.
    void Update();

    // Sends uniforms and draws all meshes.
    void Render();

    // Transform setters (called each frame from ImGui controls)
    void SetPosition(float x, float y, float z);
    void SetScale(float x, float y, float z);
    void SetRotation(float angleDeg, glm::vec3 axis);

    // Material setters
    void SetMaterial(glm::vec3 ambient, glm::vec3 diffuse,
                     glm::vec3 specular, float shininess);

private:
    
    
    

private:
    std::vector<Mesh> m_meshes;

    Transform m_transform;
    glm::mat4 m_modelMatrix = glm::mat4(1.0f);

    Material m_material;

    bool m_loaded = false;
};

#endif // MODEL_H
