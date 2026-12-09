#include "GridRenderer.h"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include <cstddef>
#include <iostream>
#include <exception>

namespace
{
    const char* vertexSource = R"(
        #version 330 core

        layout(location = 0) in vec3 position;
        layout(location = 1) in vec3 vertexColor;

        uniform mat4 viewProjection;
        uniform vec3 uniformColor;
        uniform bool useVertexColor;
        uniform float pointSize;

        out vec3 fragmentColor;

        void main()
        {
            gl_Position =
                viewProjection * vec4(position, 1.0);

            gl_PointSize = pointSize;

            fragmentColor =
                useVertexColor
                ? vertexColor
                : uniformColor;
        }
    )";

    const char* fragmentSource = R"(
        #version 330 core

        in vec3 fragmentColor;

        out vec4 color;

        void main()
        {
            color = vec4(fragmentColor, 1.0);
        }
    )";
}

GridRenderer::~GridRenderer()
{
    cleanup();
}

unsigned int GridRenderer::compileShader(
    unsigned int type,
    const char* source)
{
    const unsigned int shader =
        glCreateShader(type);

    glShaderSource(
        shader,
        1,
        &source,
        nullptr
    );

    glCompileShader(shader);

    int success = 0;

    glGetShaderiv(
        shader,
        GL_COMPILE_STATUS,
        &success
    );

    if (!success)
    {
        char log[2048]{};

        glGetShaderInfoLog(
            shader,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr
            << "Grid shader error:\n"
            << log << '\n';

        glDeleteShader(shader);

        return 0;
    }

    return shader;
}

bool GridRenderer::createProgram()
{
    const unsigned int vertexShader =
        compileShader(
            GL_VERTEX_SHADER,
            vertexSource
        );

    if (!vertexShader)
    {
        return false;
    }

    const unsigned int fragmentShader =
        compileShader(
            GL_FRAGMENT_SHADER,
            fragmentSource
        );

    if (!fragmentShader)
    {
        glDeleteShader(vertexShader);
        return false;
    }

    program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    glLinkProgram(program);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int success = 0;

    glGetProgramiv(
        program,
        GL_LINK_STATUS,
        &success
    );

    if (!success)
    {
        char log[2048]{};

        glGetProgramInfoLog(
            program,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr
            << "Grid program error:\n"
            << log << '\n';

        glDeleteProgram(program);

        program = 0;

        return false;
    }

    matrixLocation =
        glGetUniformLocation(
            program,
            "viewProjection"
        );

    colorLocation =
        glGetUniformLocation(
            program,
            "uniformColor"
        );

    vertexColorLocation =
        glGetUniformLocation(
            program,
            "useVertexColor"
        );

    pointSizeLocation =
        glGetUniformLocation(
            program,
            "pointSize"
        );

    return true;
}

bool GridRenderer::initialize(
    const Grid& grid)
{
    if (program)
    {
        return true;
    }

    if (!createProgram())
    {
        return false;
    }

    glGenVertexArrays(1, &pointsVAO);
    glGenBuffers(1, &pointsVBO);

    glBindVertexArray(pointsVAO);
    glBindBuffer(GL_ARRAY_BUFFER, pointsVBO);

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(GridVertex),
        nullptr
    );

    glEnableVertexAttribArray(0);

    glGenVertexArrays(1, &linesVAO);
    glGenBuffers(1, &linesVBO);

    glBindVertexArray(linesVAO);
    glBindBuffer(GL_ARRAY_BUFFER, linesVBO);

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(GridLineVertex),
        nullptr
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(GridLineVertex),
        reinterpret_cast<void*>(
            offsetof(GridLineVertex, r)
        )
    );

    glEnableVertexAttribArray(1);

    const GridVertex origin
    {
        0.0f, 0.0f, 0.0f
    };

    glGenVertexArrays(1, &originVAO);
    glGenBuffers(1, &originVBO);

    glBindVertexArray(originVAO);
    glBindBuffer(GL_ARRAY_BUFFER, originVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(origin),
        &origin,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(GridVertex),
        nullptr
    );

    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if (!rebuild(grid))
    {
        cleanup();
        return false;
    }

    return true;
}

bool GridRenderer::rebuild(
    const Grid& grid)
{
    if (!program)
    {
        return false;
    }

    unsigned int newPointsVAO = 0;
    unsigned int newPointsVBO = 0;

    unsigned int newLinesVAO = 0;
    unsigned int newLinesVBO = 0;

    try
    {
        const auto points =
            grid.generatePoints();

        const auto lines =
            grid.generateLines();

        while (glGetError() != GL_NO_ERROR)
        {
        }

        glGenVertexArrays(1, &newPointsVAO);
        glGenBuffers(1, &newPointsVBO);

        glBindVertexArray(newPointsVAO);

        glBindBuffer(
            GL_ARRAY_BUFFER,
            newPointsVBO
        );

        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(
                points.size() * sizeof(GridVertex)
            ),
            points.data(),
            GL_STATIC_DRAW
        );

        glVertexAttribPointer(
            0,
            3,
            GL_FLOAT,
            GL_FALSE,
            sizeof(GridVertex),
            nullptr
        );

        glEnableVertexAttribArray(0);

        glGenVertexArrays(1, &newLinesVAO);
        glGenBuffers(1, &newLinesVBO);

        glBindVertexArray(newLinesVAO);

        glBindBuffer(
            GL_ARRAY_BUFFER,
            newLinesVBO
        );

        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(
                lines.size() * sizeof(GridLineVertex)
            ),
            lines.data(),
            GL_STATIC_DRAW
        );

        glVertexAttribPointer(
            0,
            3,
            GL_FLOAT,
            GL_FALSE,
            sizeof(GridLineVertex),
            nullptr
        );

        glEnableVertexAttribArray(0);

        glVertexAttribPointer(
            1,
            3,
            GL_FLOAT,
            GL_FALSE,
            sizeof(GridLineVertex),
            reinterpret_cast<void*>(
                offsetof(GridLineVertex, r)
            )
        );

        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        if (glGetError() != GL_NO_ERROR)
        {
            glDeleteBuffers(1, &newPointsVBO);
            glDeleteBuffers(1, &newLinesVBO);

            glDeleteVertexArrays(1, &newPointsVAO);
            glDeleteVertexArrays(1, &newLinesVAO);

            std::cerr
                << "Failed to rebuild grid buffers.\n";

            return false;
        }

        glDeleteBuffers(1, &pointsVBO);
        glDeleteBuffers(1, &linesVBO);

        glDeleteVertexArrays(1, &pointsVAO);
        glDeleteVertexArrays(1, &linesVAO);

        pointsVAO = newPointsVAO;
        pointsVBO = newPointsVBO;

        linesVAO = newLinesVAO;
        linesVBO = newLinesVBO;

        pointCount =
            static_cast<int>(points.size());

        lineVertexCount =
            static_cast<int>(lines.size());

        const auto dimensions =
            grid.getDimensions();

        std::cout
            << "Grid: "
            << dimensions.x << " x "
            << dimensions.y << " x "
            << dimensions.z << " A | "
            << pointCount << " points\n";

        return true;
    }
    catch (const std::exception& error)
    {
        glDeleteBuffers(1, &newPointsVBO);
        glDeleteBuffers(1, &newLinesVBO);

        glDeleteVertexArrays(1, &newPointsVAO);
        glDeleteVertexArrays(1, &newLinesVAO);

        std::cerr
            << "Grid error: "
            << error.what() << '\n';

        return false;
    }
}

void GridRenderer::render(
    const glm::mat4& viewProjection) const
{
    if (!program)
    {
        return;
    }

    glUseProgram(program);

    glUniformMatrix4fv(
        matrixLocation,
        1,
        GL_FALSE,
        glm::value_ptr(viewProjection)
    );

    glEnable(GL_PROGRAM_POINT_SIZE);

    glUniform1i(vertexColorLocation, GL_FALSE);

    glUniform3f(
        colorLocation,
        0.20f,
        0.20f,
        0.20f
    );

    glUniform1f(pointSizeLocation, 1.0f);

    glDepthMask(GL_FALSE);

    glBindVertexArray(pointsVAO);

    glDrawArrays(
        GL_POINTS,
        0,
        pointCount
    );

    glDepthMask(GL_TRUE);

    glUniform1i(vertexColorLocation, GL_TRUE);

    glBindVertexArray(linesVAO);

    glDrawArrays(
        GL_LINES,
        0,
        lineVertexCount
    );

    glDisable(GL_DEPTH_TEST);

    glUniform1i(vertexColorLocation, GL_FALSE);

    glUniform3f(
        colorLocation,
        1.0f,
        1.0f,
        1.0f
    );

    glUniform1f(pointSizeLocation, 7.0f);

    glBindVertexArray(originVAO);

    glDrawArrays(
        GL_POINTS,
        0,
        1
    );

    glBindVertexArray(0);

    glDisable(GL_PROGRAM_POINT_SIZE);

    glUseProgram(0);
}

void GridRenderer::cleanup()
{
    if (pointsVBO)
        glDeleteBuffers(1, &pointsVBO);

    if (linesVBO)
        glDeleteBuffers(1, &linesVBO);

    if (originVBO)
        glDeleteBuffers(1, &originVBO);

    if (pointsVAO)
        glDeleteVertexArrays(1, &pointsVAO);

    if (linesVAO)
        glDeleteVertexArrays(1, &linesVAO);

    if (originVAO)
        glDeleteVertexArrays(1, &originVAO);

    if (program)
        glDeleteProgram(program);

    pointsVBO = 0;
    linesVBO = 0;
    originVBO = 0;

    pointsVAO = 0;
    linesVAO = 0;
    originVAO = 0;

    program = 0;

    pointCount = 0;
    lineVertexCount = 0;
}