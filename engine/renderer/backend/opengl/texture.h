#ifndef TEXTURE_H
#define TEXTURE_H

#include <string>
#include "glad.h"

class Texture
{
public:
    Texture();
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;
    ~Texture();

    // No copying — each Texture owns its GL handle
    Texture(const Texture&)            = delete;
    Texture& operator=(const Texture&) = delete;

    bool   LoadTextureFromFile(const std::string& filePath);
    GLuint GetID() const;
    void   Bind();
    void   Unbind();

private:
    GLuint textureID;
};

#endif // TEXTURE_H
