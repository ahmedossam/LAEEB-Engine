#ifndef CUBEMAP_H
#define CUBEMAP_H

#include <array>
#include <string>
#include "glad.h"

class Cubemap
{
public:
    Cubemap() = default;
    ~Cubemap();
    Cubemap(const Cubemap&) = delete;
    Cubemap& operator=(const Cubemap&) = delete;
    bool Load(const std::array<std::string, 6>& faces);
    void Bind(GLuint unit = 0) const;
    bool IsLoaded() const { return m_texture != 0; }
private:
    GLuint m_texture = 0;
};

#endif
