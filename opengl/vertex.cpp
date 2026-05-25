
#include "glad/glad.h"
#include "vertex.hpp"

void Vertex::LinkAttributes() noexcept
{
    glEnableVertexAttribArray(0u);
    glVertexAttribPointer(0u, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, position)));

    glEnableVertexAttribArray(1u);
    glVertexAttribPointer(1u, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<const void*>(offsetof(Vertex, texCoord)));
}

