#include "Cubemap.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_image.h>
#include <iostream>

Cubemap::~Cubemap() { if (m_texture) glDeleteTextures(1, &m_texture); }

bool Cubemap::Load(const std::array<std::string, 6>& faces)
{
    if (m_texture) glDeleteTextures(1, &m_texture);
    glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (std::size_t i = 0; i < faces.size(); ++i)
    {
        SDL_Surface* surface = IMG_Load(faces[i].c_str());
        if (!surface)
        {
            std::cerr << "Cubemap face failed to load: " << faces[i] << '\n';
            glDeleteTextures(1, &m_texture); m_texture = 0;
            return false;
        }
        const SDL_PixelFormatDetails* details = SDL_GetPixelFormatDetails(surface->format);
        const GLenum format = details && details->bytes_per_pixel == 4 ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(i), 0, format,
                     surface->w, surface->h, 0, format, GL_UNSIGNED_BYTE, surface->pixels);
        SDL_DestroySurface(surface);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    return true;
}

void Cubemap::Bind(GLuint unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_texture);
}
