#include "texture.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_image.h>
#include <iostream>

Texture::Texture() : textureID(0)
{
}

Texture::Texture(Texture&& other) noexcept : textureID(other.textureID)
{
    other.textureID = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept
{
    if (this != &other)
    {
        if (textureID != 0)
            glDeleteTextures(1, &textureID);
        textureID       = other.textureID;
        other.textureID = 0;
    }
    return *this;
}

Texture::~Texture()
{
    if (textureID != 0)
        glDeleteTextures(1, &textureID);
}

bool Texture::LoadTextureFromFile(const std::string& filePath)
{
    SDL_Surface* textureData = IMG_Load(filePath.c_str());
    if (!textureData)
    {
        std::cout << "Error loading texture: " << SDL_GetError() << std::endl;
        return false;
    }

    GLsizei width  = textureData->w;
    GLsizei height = textureData->h;
    Uint8*  pixels = static_cast<Uint8*>(textureData->pixels);
    const SDL_PixelFormatDetails* details = SDL_GetPixelFormatDetails(textureData->format);
    Uint8 depth = details ? details->bytes_per_pixel : 4;
    GLint   format = (depth == 4) ? GL_RGBA : GL_RGB;

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,     GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,     GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);

    SDL_DestroySurface(textureData);
    glBindTexture(GL_TEXTURE_2D, 0);

    return true;
}

GLuint Texture::GetID() const
{
    return textureID;
}

void Texture::Bind()
{
    glBindTexture(GL_TEXTURE_2D, textureID);
}

void Texture::Unbind()
{
    glBindTexture(GL_TEXTURE_2D, 0);
}
