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
    const char* source
)
{
    unsigned int shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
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
    unsigned int vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexSource);

    if (!vertexShader)
        return false;

    unsigned int fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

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
        glGetUniformLocation(program, "viewProjection");

    colorLocation =
        glGetUniformLocation(program, "uniformColor");

    vertexColorLocation =
        glGetUniformLocation(program, "useVertexColor");

    pointSizeLocation =
        glGetUniformLocation(program, "pointSize");

    return true;
}

bool GridRenderer::createPointMesh(
    Mesh& mesh,
    const std::vector<GridVertex>& vertices
)
{
    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            vertices.size() * sizeof(GridVertex)
        ),
        vertices.data(),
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

    mesh.count = static_cast<int>(vertices.size());

    return mesh.vao != 0 &&
           mesh.vbo != 0 &&
           glGetError() == GL_NO_ERROR;
}

bool GridRenderer::createLineMesh(
    Mesh& mesh,
    const std::vector<GridLineVertex>& vertices
)
{
    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            vertices.size() * sizeof(GridLineVertex)
        ),
        vertices.data(),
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

    mesh.count = static_cast<int>(vertices.size());

    return mesh.vao != 0 &&
           mesh.vbo != 0 &&
           glGetError() == GL_NO_ERROR;
}

void GridRenderer::destroyMesh(Mesh& mesh)
{
    if (mesh.vbo)
        glDeleteBuffers(1, &mesh.vbo);

    if (mesh.vao)
        glDeleteVertexArrays(1, &mesh.vao);

    mesh = {};
}

bool GridRenderer::initialize(const Grid& grid)
{
    if (program)
        return true;

    if (!createProgram())
        return false;

    while (glGetError() != GL_NO_ERROR)
    {
    }

    const std::vector<GridVertex> center
    {
        {0.0f, 0.0f, 0.0f}
    };

    if (!createPointMesh(origin, center) ||
        !rebuild(grid))
    {
        cleanup();

        return false;
    }

    return true;
}

bool GridRenderer::rebuild(const Grid& grid)
{
    if (!program)
        return false;

    Mesh newPoints;
    Mesh newLines;
    Mesh newAxes;

    try
    {
        const auto pointVertices =
            grid.generatePoints();

        const auto lineVertices =
            grid.generateLines();

        const auto axisVertices =
            grid.generateAxes();

        while (glGetError() != GL_NO_ERROR)
        {
        }

        if (!createPointMesh(newPoints, pointVertices) ||
            !createLineMesh(newLines, lineVertices) ||
            !createLineMesh(newAxes, axisVertices))
        {
            destroyMesh(newPoints);
            destroyMesh(newLines);
            destroyMesh(newAxes);

            std::cerr
                << "Failed to rebuild grid buffers.\n";

            return false;
        }

        destroyMesh(points);
        destroyMesh(lines);
        destroyMesh(axes);

        points = newPoints;
        lines = newLines;
        axes = newAxes;

        const auto dimensions = grid.getDimensions();

        std::cout
            << "Grid: "
            << dimensions.x << " x "
            << dimensions.y << " x "
            << dimensions.z << " A | "
            << points.count << " points\n";

        return true;
    }
    catch (const std::exception& error)
    {
        destroyMesh(newPoints);
        destroyMesh(newLines);
        destroyMesh(newAxes);

        std::cerr
            << "Grid error: "
            << error.what() << '\n';

        return false;
    }
}

void GridRenderer::drawPoints(
    const Mesh& mesh,
    float size,
    float r,
    float g,
    float b
) const
{
    glUniform1i(vertexColorLocation, GL_FALSE);
    glUniform3f(colorLocation, r, g, b);
    glUniform1f(pointSizeLocation, size);

    glBindVertexArray(mesh.vao);

    glDrawArrays(
        GL_POINTS,
        0,
        mesh.count
    );
}

void GridRenderer::drawLines(
    const Mesh& mesh
) const
{
    glUniform1i(vertexColorLocation, GL_TRUE);
    glUniform1f(pointSizeLocation, 1.0f);

    glBindVertexArray(mesh.vao);

    glDrawArrays(
        GL_LINES,
        0,
        mesh.count
    );
}

void GridRenderer::render(
    const glm::mat4& viewProjection,
    const GridVisibility& visibility
) const
{
    if (!program)
        return;

    const GLboolean previousDepthTest =
        glIsEnabled(GL_DEPTH_TEST);

    const GLboolean previousPointSize =
        glIsEnabled(GL_PROGRAM_POINT_SIZE);

    GLboolean previousDepthMask = GL_TRUE;

    glGetBooleanv(
        GL_DEPTH_WRITEMASK,
        &previousDepthMask
    );

    glUseProgram(program);

    glUniformMatrix4fv(
        matrixLocation,
        1,
        GL_FALSE,
        glm::value_ptr(viewProjection)
    );

    glEnable(GL_PROGRAM_POINT_SIZE);

    if (visibility.showPoints)
    {
        glDepthMask(GL_FALSE);

        drawPoints(
            points,
            1.0f,
            0.20f,
            0.20f,
            0.20f
        );
    }

    glDepthMask(GL_TRUE);

    if (visibility.showGrid)
        drawLines(lines);

    if (visibility.showAxes)
        drawLines(axes);

    if (visibility.showCenter)
    {
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);

        drawPoints(
            origin,
            7.0f,
            1.0f,
            1.0f,
            1.0f
        );
    }

    glBindVertexArray(0);

    glDepthMask(previousDepthMask);

    if (previousDepthTest)
        glEnable(GL_DEPTH_TEST);
    else
        glDisable(GL_DEPTH_TEST);

    if (previousPointSize)
        glEnable(GL_PROGRAM_POINT_SIZE);
    else
        glDisable(GL_PROGRAM_POINT_SIZE);

    glUseProgram(0);
}

void GridRenderer::cleanup()
{
    destroyMesh(points);
    destroyMesh(lines);
    destroyMesh(axes);
    destroyMesh(origin);

    if (program)
        glDeleteProgram(program);

    program = 0;

    matrixLocation = -1;
    colorLocation = -1;
    vertexColorLocation = -1;
    pointSizeLocation = -1;
}