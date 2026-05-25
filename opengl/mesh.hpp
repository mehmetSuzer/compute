
#pragma once

#include "vertex.hpp"

enum class DrawMode
{
    Points        = 0, // Treats each individual vertex as an isolated, standalone point in space.
    Lines         = 1, // Groups every pair of vertices into separate, independent line segments.
    LineStrip     = 2, // Connects the vertices sequentially in a single continuous line from the first vertex to the last.
    LineLoop      = 3, // Connects the vertices sequentially in a single continuous line, automatically drawing a final line from the last vertex back to the first to close the shape.
    Triangles     = 4, // Groups every triplet of vertices into separate, independent triangles.
    TriangleStrip = 5, // Creates a connected ribbon of triangles where each new triangle shares its first two vertices with the preceding one.
    TriangleFan   = 6, // Creates a fan-like structure of connected triangles where all triangles share a single, central starting vertex.
};

class Mesh final
{
private:
    unsigned int m_VAO = 0u;
    unsigned int m_VBO = 0u;
    unsigned int m_EBO = 0u;
    DrawMode m_drawMode = DrawMode::Triangles;
    size_t m_indexCount = 0ul;

    static unsigned int DrawModeToGL(DrawMode drawMode) noexcept;

public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, DrawMode drawMode) noexcept;

    ~Mesh() noexcept;

    void Draw() const noexcept;
};

