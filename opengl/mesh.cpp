
#include "glad/glad.h"
#include "mesh.hpp"

unsigned int Mesh::DrawModeToGL(DrawMode drawMode) noexcept
{
    switch (drawMode)
    {
        case DrawMode::Points:        return GL_POINTS;
        case DrawMode::Lines:         return GL_LINES;
        case DrawMode::LineStrip:     return GL_LINE_STRIP;
        case DrawMode::LineLoop:      return GL_LINE_LOOP;
        case DrawMode::Triangles:     return GL_TRIANGLES;
        case DrawMode::TriangleStrip: return GL_TRIANGLE_STRIP;
        case DrawMode::TriangleFan:   return GL_TRIANGLE_FAN;
    }

    assert(0);
    return GL_POINTS;
}

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, DrawMode drawMode) noexcept : 
    m_drawMode(drawMode), 
    m_indexCount(indices.size())
{
    glGenVertexArrays(1, &m_VAO);
    glGenBuffers(1, &m_VBO);
    glGenBuffers(1, &m_EBO);

    glBindVertexArray(m_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    Vertex::LinkAttributes();
    glBindVertexArray(0u);
}

Mesh::~Mesh() noexcept
{
    glDeleteBuffers(1, &m_EBO);
    glDeleteBuffers(1, &m_VBO);
    glDeleteVertexArrays(1, &m_VAO);
}

void Mesh::Draw() const noexcept
{
    glBindVertexArray(m_VAO);
    glDrawElements(DrawModeToGL(m_drawMode), m_indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0u);
}

