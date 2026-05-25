
#pragma once

#include <glm/glm.hpp>

struct Vertex final
{
    glm::vec3 position;
    glm::vec2 texCoord;

    static void LinkAttributes() noexcept;
};

