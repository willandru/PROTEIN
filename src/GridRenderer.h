#pragma once

#include "Grid.h"

#include <glm/glm.hpp>

class GridRenderer
{
public:
    GridRenderer() = default;

    ~GridRenderer();

    GridRenderer(const GridRenderer&) = delete;

    GridRenderer& operator=(
        const GridRenderer&
    ) = delete;

    bool initialize(const Grid& grid);

    bool rebuild(const Grid& grid);

    void render(
        const glm::mat4& viewProjection,
        const GridVisibility& visibility
    ) const;

private:
    struct Mesh
    {
        unsigned int vao = 0;
        unsigned int vbo = 0;
        int count = 0;
    };

    unsigned int program = 0;

    Mesh points;
    Mesh lines;
    Mesh axes;
    Mesh origin;

    int matrixLocation = -1;
    int colorLocation = -1;
    int vertexColorLocation = -1;
    int pointSizeLocation = -1;

    unsigned int compileShader(
        unsigned int type,
        const char* source
    );

    bool createProgram();

    static bool createPointMesh(
        Mesh& mesh,
        const std::vector<GridVertex>& vertices
    );

    static bool createLineMesh(
        Mesh& mesh,
        const std::vector<GridLineVertex>& vertices
    );

    static void destroyMesh(Mesh& mesh);

    void drawPoints(
        const Mesh& mesh,
        float size,
        float r,
        float g,
        float b
    ) const;

    void drawLines(const Mesh& mesh) const;

    void cleanup();
};