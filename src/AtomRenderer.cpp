#include "AtomRenderer.h"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>

namespace
{
    const char* vertexSource = R"(
        #version 330 core

        layout(location = 0) in vec3 position;
        layout(location = 1) in vec4 color;
        layout(location = 2) in float size;
        layout(location = 3) in float outline;

        uniform mat4 viewProjection;
        uniform vec3 atomCenter;
        uniform float geometryScale;
        uniform float sizeMultiplier;

        out vec4 vertexColor;
        out float vertexOutline;

        void main()
        {
            vec3 worldPosition =
                atomCenter + position * geometryScale;

            gl_Position =
                viewProjection * vec4(worldPosition, 1.0);

            gl_PointSize = size * sizeMultiplier;

            vertexColor = color;
            vertexOutline = outline;
        }
    )";

    const char* fragmentSource = R"(
        #version 330 core

        in vec4 vertexColor;
        in float vertexOutline;

        out vec4 fragmentColor;

        void main()
        {
            float radius =
                length(gl_PointCoord * 2.0 - 1.0);

            if (radius > 1.0)
                discard;

            if (vertexOutline > 1.5)
            {
                if (radius < 0.88)
                    discard;

                fragmentColor =
                    vec4(1.0, 0.82, 0.25, 1.0);

                return;
            }

            if (vertexOutline > 0.5 && radius > 0.72)
            {
                fragmentColor =
                    vec4(0.65, 0.65, 0.65, 1.0);

                return;
            }

            fragmentColor = vertexColor;
        }
    )";
}

AtomRenderer::~AtomRenderer()
{
    cleanup();
}

unsigned int AtomRenderer::compileShader(
    unsigned int type,
    const char* source
)
{
    unsigned int shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success = 0;

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        char log[2048];

        glGetShaderInfoLog(
            shader,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr << log << '\n';

        glDeleteShader(shader);

        return 0;
    }

    return shader;
}

bool AtomRenderer::createProgram()
{
    unsigned int vertex =
        compileShader(GL_VERTEX_SHADER, vertexSource);

    unsigned int fragment =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (!vertex || !fragment)
    {
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);

        return false;
    }

    program = glCreateProgram();

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    int success = 0;

    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        char log[2048];

        glGetProgramInfoLog(
            program,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr << log << '\n';

        return false;
    }

    matrixLocation =
        glGetUniformLocation(program, "viewProjection");

    centerLocation =
        glGetUniformLocation(program, "atomCenter");

    scaleLocation =
        glGetUniformLocation(program, "geometryScale");

    sizeLocation =
        glGetUniformLocation(program, "sizeMultiplier");

    return true;
}

AtomRenderer::Mesh AtomRenderer::createMesh(
    const std::vector<Vertex>& vertices
)
{
    Mesh mesh;

    if (vertices.empty())
        return mesh;

    mesh.count = static_cast<int>(vertices.size());

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(Vertex),
        vertices.data(),
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, position))
    );

    glVertexAttribPointer(
        1, 4, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, color))
    );

    glVertexAttribPointer(
        2, 1, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, size))
    );

    glVertexAttribPointer(
        3, 1, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, outline))
    );

    for (unsigned int i = 0; i < 4; ++i)
        glEnableVertexAttribArray(i);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return mesh;
}

void AtomRenderer::destroyMesh(Mesh& mesh)
{
    if (mesh.vbo)
        glDeleteBuffers(1, &mesh.vbo);

    if (mesh.vao)
        glDeleteVertexArrays(1, &mesh.vao);

    mesh = {};
}

std::vector<AtomRenderer::Vertex>
AtomRenderer::generateNucleus(
    const AtomicSpecies& species
)
{
    std::vector<Vertex> vertices;

    int count = species.protons + species.neutrons;

    if (count <= 0)
        return vertices;

    if (count == 1)
    {
        vertices.push_back({
            glm::vec3(0.0f),
            glm::vec4(0.10f, 0.35f, 1.0f, 1.0f),
            3.0f,
            0.0f
        });

        return vertices;
    }

    std::vector<glm::vec3> candidates;

    int extent = static_cast<int>(
        std::ceil(std::cbrt(static_cast<float>(count)))
    );

    for (int z = -extent; z <= extent; ++z)
    {
        for (int y = -extent; y <= extent; ++y)
        {
            for (int x = -extent; x <= extent; ++x)
            {
                candidates.emplace_back(
                    static_cast<float>(x),
                    static_cast<float>(y),
                    static_cast<float>(z)
                );
            }
        }
    }

    std::stable_sort(
        candidates.begin(),
        candidates.end(),
        [](const glm::vec3& a, const glm::vec3& b)
        {
            return glm::dot(a, a) < glm::dot(b, b);
        }
    );

    glm::vec3 center(0.0f);

    for (int i = 0; i < count; ++i)
        center += candidates[i];

    center /= static_cast<float>(count);

    float maxRadius = 0.0f;

    for (int i = 0; i < count; ++i)
    {
        candidates[i] -= center;

        maxRadius = std::max(
            maxRadius,
            glm::length(candidates[i])
        );
    }

    for (int i = 0; i < count; ++i)
    {
        bool proton =
            (i + 1) * species.protons / count >
            i * species.protons / count;

        glm::vec4 color = proton
            ? glm::vec4(0.10f, 0.35f, 1.0f, 1.0f)
            : glm::vec4(1.0f);

        vertices.push_back({
            candidates[i] / std::max(maxRadius, 0.001f),
            color,
            3.0f,
            0.0f
        });
    }

    return vertices;
}

bool AtomRenderer::initialize(
    const AtomicCatalog& catalog
)
{
    cleanup();

    if (!createProgram())
        return false;

    for (const auto& species : catalog.getSpecies())
    {
        Geometry geometry;

        geometry.nucleus = createMesh(
            generateNucleus(species)
        );

        geometry.nuclearRadius =
            species.mass_number == 1
            ? 0.84e-5f
            : 1.2e-5f * std::cbrt(
                static_cast<float>(species.mass_number)
            );

        std::vector<Vertex> cloud;
        std::vector<Vertex> occupancy;

        auto orbitals = OrbitalGeometry::generate(species);

        for (const auto& orbital : orbitals)
        {
            geometry.radius = std::max(
                geometry.radius,
                orbital.radius
            );

            for (const auto& position : orbital.cloud)
            {
                cloud.push_back({
                    position,
                    glm::vec4(1.0f, 0.68f, 0.80f, 0.13f),
                    2.0f,
                    0.0f
                });
            }

            for (const auto& position : orbital.electronPositions)
            {
                occupancy.push_back({
                    position,
                    glm::vec4(1.0f, 0.015f, 0.015f, 1.0f),
                    5.0f,
                    0.0f
                });
            }

            for (const auto& position : orbital.vacancyPositions)
            {
                occupancy.push_back({
                    position,
                    glm::vec4(0.0f, 0.0f, 0.0f, 1.0f),
                    5.0f,
                    1.0f
                });
            }
        }

        geometry.cloud = createMesh(cloud);
        geometry.occupancy = createMesh(occupancy);

        geometry.radius = std::max(
            geometry.radius,
            geometry.nuclearRadius
        );

        geometries.emplace(species.species_id, geometry);
    }

    return true;
}

float AtomRenderer::getRadius(int speciesId) const
{
    auto it = geometries.find(speciesId);

    if (it == geometries.end())
        return 0.0f;

    return it->second.radius;
}

void AtomRenderer::drawMesh(
    const Mesh& mesh,
    const glm::vec3& center,
    float scale,
    float sizeMultiplier
) const
{
    if (!mesh.vao || mesh.count == 0)
        return;

    glUniform3fv(
        centerLocation,
        1,
        glm::value_ptr(center)
    );

    glUniform1f(scaleLocation, scale);
    glUniform1f(sizeLocation, sizeMultiplier);

    glBindVertexArray(mesh.vao);

    glDrawArrays(GL_POINTS, 0, mesh.count);
}

void AtomRenderer::render(
    const AtomicScene& scene,
    const glm::mat4& viewProjection,
    int viewportWidth,
    int viewportHeight
) const
{
    if (!program || viewportWidth <= 0 || viewportHeight <= 0)
        return;

    glUseProgram(program);

    glUniformMatrix4fv(
        matrixLocation,
        1,
        GL_FALSE,
        glm::value_ptr(viewProjection)
    );

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_DEPTH_TEST);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);

    for (const auto& instance : scene.getInstances())
    {
        auto it = geometries.find(instance.species_id);

        if (it == geometries.end())
            continue;

        const Geometry& geometry = it->second;

        glm::vec3 center(instance.position);

        float visualRadius = std::max(
            geometry.nuclearRadius,
            0.025f * std::cbrt(
                static_cast<float>(geometry.nucleus.count)
            )
        );

        drawMesh(
            geometry.nucleus,
            center,
            visualRadius,
            1.0f
        );
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    for (const auto& instance : scene.getInstances())
    {
        auto it = geometries.find(instance.species_id);

        if (it == geometries.end())
            continue;

        drawMesh(
            it->second.cloud,
            glm::vec3(instance.position),
            1.0f,
            1.0f
        );
    }

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);

    for (const auto& instance : scene.getInstances())
    {
        auto it = geometries.find(instance.species_id);

        if (it == geometries.end())
            continue;

        drawMesh(
            it->second.occupancy,
            glm::vec3(instance.position),
            1.0f,
            1.0f
        );
    }

    const AtomicInstance* selected = scene.getSelectedAtom();

    if (selected)
    {
        auto it = geometries.find(selected->species_id);

        if (it != geometries.end())
        {
            glm::vec3 center(selected->position);

            glm::vec4 clip =
                viewProjection * glm::vec4(center, 1.0f);

            if (clip.w > 0.0f)
            {
                float projectionScale = glm::length(
                    glm::vec3(
                        viewProjection[0][1],
                        viewProjection[1][1],
                        viewProjection[2][1]
                    )
                );

                float radiusPixels =
                    viewportHeight * 0.5f *
                    projectionScale *
                    it->second.radius / clip.w;

                float diameter = std::clamp(
                    radiusPixels * 2.0f + 12.0f,
                    18.0f,
                    60.0f
                );

                std::vector<Vertex> marker =
                {
                    {
                        glm::vec3(0.0f),
                        glm::vec4(1.0f, 0.82f, 0.25f, 1.0f),
                        diameter,
                        2.0f
                    }
                };

                Mesh mesh = createMesh(marker);

                glDisable(GL_DEPTH_TEST);

                drawMesh(mesh, center, 1.0f, 1.0f);

                glEnable(GL_DEPTH_TEST);

                destroyMesh(mesh);
            }
        }
    }

    glBindVertexArray(0);

    glDisable(GL_PROGRAM_POINT_SIZE);
    glUseProgram(0);
}

void AtomRenderer::cleanup()
{
    for (auto& entry : geometries)
    {
        destroyMesh(entry.second.nucleus);
        destroyMesh(entry.second.cloud);
        destroyMesh(entry.second.occupancy);
    }

    geometries.clear();

    if (program)
        glDeleteProgram(program);

    program = 0;
}