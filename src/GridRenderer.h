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
        const glm::mat4& viewProjection
    ) const;

private:
    unsigned int program = 0;

    unsigned int pointsVAO = 0;
    unsigned int pointsVBO = 0;

    unsigned int linesVAO = 0;
    unsigned int linesVBO = 0;

    unsigned int originVAO = 0;
    unsigned int originVBO = 0;

    int pointCount = 0;
    int lineVertexCount = 0;

    int matrixLocation = -1;
    int colorLocation = -1;
    int vertexColorLocation = -1;
    int pointSizeLocation = -1;

    unsigned int compileShader(
        unsigned int type,
        const char* source
    );

    bool createProgram();

    void cleanup();
};