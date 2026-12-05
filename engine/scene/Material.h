#ifndef MATERIAL_H
#define MATERIAL_H

#include <glm.hpp>

class Shader;

// CPU-side Phong material shared by imported and procedural models.
struct Material
{
    glm::vec3 ambient{0.2f};
    glm::vec3 diffuse{0.8f};
    glm::vec3 specular{1.0f};
    float shininess = 32.0f;

    void Apply(Shader& shader) const;
};

#endif
