
#include <cassert>
#include "glad/glad.h"
#include "texture.hpp"

Texture::Texture(int width, int height)
{
    glGenTextures(1, &m_ID);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_ID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA32F, width, height);
}

Texture::~Texture() noexcept
{
    glDeleteTextures(1, &m_ID);
}

// void Texture::Bind(unsigned int unit) const noexcept
// {
//     assert(unit < 32u);
//     glBindImageTexture(unit, m_ID, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA32F);
//     glActiveTexture(GL_TEXTURE0 + unit);
//     glBindTexture(GL_TEXTURE_2D, m_ID);
// }

// For Compute Shaders (Image Load/Store)
void Texture::BindImage(unsigned int unit) const noexcept
{
    assert(unit < 32u);
    glBindImageTexture(unit, m_ID, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
}

// For Fragment/Vertex Shaders (Standard Sampling)
void Texture::BindSampler(unsigned int unit) const noexcept
{
    assert(unit < 32u);
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, m_ID);
}