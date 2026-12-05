#include "Material.h"
#include "Shader.h"

void Material::Apply(Shader& shader) const
{
    shader.sendUniformData("material.ambient", ambient.r, ambient.g, ambient.b);
    shader.sendUniformData("material.diffuse", diffuse.r, diffuse.g, diffuse.b);
    shader.sendUniformData("material.specular", specular.r, specular.g, specular.b);
    shader.sendUniformData("material.shininess", shininess);
}
