#include "AtomRenderer.h"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace
{
    using Json = nlohmann::json;

    const char* vertexSource = R"(
        #version 330 core

        layout(location = 0) in vec3 position;
        layout(location = 1) in vec3 normal;
        layout(location = 2) in vec4 color;
        layout(location = 3) in float size;
        layout(location = 4) in float outline;

        uniform mat4 viewProjection;
        uniform vec3 atomCenter;
        uniform float geometryScale;
        uniform float sizeMultiplier;

        out vec3 vertexNormal;
        out vec4 vertexColor;
        out float vertexOutline;

        void main()
        {
            vec3 worldPosition =
                atomCenter + position * geometryScale;

            gl_Position =
                viewProjection * vec4(worldPosition, 1.0);

            gl_PointSize =
                max(1.0, size * sizeMultiplier);

            vertexNormal = normal;
            vertexColor = color;
            vertexOutline = outline;
        }
    )";

    const char* fragmentSource = R"(
        #version 330 core

        in vec3 vertexNormal;
        in vec4 vertexColor;
        in float vertexOutline;

        uniform vec4 objectColor;
        uniform float opacity;
        uniform bool pointMode;
        uniform bool useLighting;

        out vec4 fragmentColor;

        void main()
        {
            vec4 color = vertexColor * objectColor;

            if (pointMode)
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
                        vec4(color.rgb, 1.0);

                    return;
                }

                if (vertexOutline > 0.5 && radius > 0.72)
                {
                    fragmentColor =
                        vec4(0.65, 0.65, 0.65, opacity);

                    return;
                }
            }

            float illumination = 1.0;

            if (useLighting)
            {
                vec3 N = normalize(vertexNormal);

                vec3 L = normalize(
                    vec3(0.45, 0.65, 1.0)
                );

                if (!gl_FrontFacing)
                    N = -N;

                illumination =
                    0.35 + 0.65 * max(dot(N, L), 0.0);
            }

            fragmentColor = vec4(
                color.rgb * illumination,
                color.a * opacity
            );
        }
    )";

    glm::vec3 readPosition(const Json& position)
    {
        return glm::vec3(
            position.at(0).get<float>(),
            position.at(1).get<float>(),
            position.at(2).get<float>()
        );
    }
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
        if (vertex)
            glDeleteShader(vertex);

        if (fragment)
            glDeleteShader(fragment);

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

        glDeleteProgram(program);

        program = 0;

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

    colorLocation =
        glGetUniformLocation(program, "objectColor");

    opacityLocation =
        glGetUniformLocation(program, "opacity");

    pointModeLocation =
        glGetUniformLocation(program, "pointMode");

    lightingLocation =
        glGetUniformLocation(program, "useLighting");

    return true;
}

AtomRenderer::Mesh AtomRenderer::createMesh(
    const std::vector<Vertex>& vertices,
    const std::vector<std::uint32_t>& indices,
    unsigned int primitive
)
{
    Mesh mesh;

    if (vertices.empty())
        return mesh;

    std::size_t count =
        indices.empty() ? vertices.size() : indices.size();

    if (
        count >
        static_cast<std::size_t>(
            std::numeric_limits<int>::max()
        )
    )
    {
        throw std::runtime_error("Mesh count overflow");
    }

    mesh.primitive = primitive;
    mesh.indexed = !indices.empty();
    mesh.count = static_cast<int>(count);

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

    if (mesh.indexed)
    {
        glGenBuffers(1, &mesh.ebo);

        glBindBuffer(
            GL_ELEMENT_ARRAY_BUFFER,
            mesh.ebo
        );

        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            indices.size() * sizeof(std::uint32_t),
            indices.data(),
            GL_STATIC_DRAW
        );
    }

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, position))
    );

    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, normal))
    );

    glVertexAttribPointer(
        2, 4, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, color))
    );

    glVertexAttribPointer(
        3, 1, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, size))
    );

    glVertexAttribPointer(
        4, 1, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex, outline))
    );

    for (unsigned int i = 0; i < 5; ++i)
        glEnableVertexAttribArray(i);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if (
        !mesh.vao ||
        !mesh.vbo ||
        (mesh.indexed && !mesh.ebo) ||
        glGetError() != GL_NO_ERROR
    )
    {
        destroyMesh(mesh);

        throw std::runtime_error(
            "GPU mesh creation failed"
        );
    }

    return mesh;
}

AtomRenderer::Mesh AtomRenderer::createSurface(
    const GeometryMesh& geometry,
    bool usePhase
)
{
    if (geometry.vertices.empty())
        return {};

    std::vector<Vertex> vertices;

    vertices.reserve(
        geometry.vertices.size()
    );

    for (
        std::size_t i = 0;
        i < geometry.vertices.size();
        ++i
    )
    {
        Vertex vertex;

        vertex.position = geometry.vertices[i];
        vertex.normal = geometry.normals.at(i);

        vertex.color = glm::vec4(1.0f);

        if (
            usePhase &&
            geometry.phase.size() ==
                geometry.vertices.size()
        )
        {
            vertex.color =
                geometry.phase[i] > 0
                ? glm::vec4(0.20f, 0.55f, 1.0f, 1.0f)
                : glm::vec4(1.0f, 0.25f, 0.35f, 1.0f);
        }

        vertices.push_back(vertex);
    }

    return createMesh(
        vertices,
        geometry.indices,
        GL_TRIANGLES
    );
}

AtomRenderer::Mesh AtomRenderer::createMarkers(
    const Json& markers
)
{
    std::vector<Vertex> vertices;

    vertices.reserve(markers.size());

    for (const auto& marker : markers)
    {
        Vertex vertex;

        vertex.position =
            readPosition(marker.at("position"));

        vertex.color =
            glm::vec4(1.0f, 0.05f, 0.05f, 1.0f);

        vertex.size = 5.0f;

        vertices.push_back(vertex);
    }

    return createMesh(
        vertices,
        {},
        GL_POINTS
    );
}

AtomRenderer::Mesh AtomRenderer::createNucleus(
    const Json& nuclearGeometry
)
{
    const auto& nucleons =
        nuclearGeometry.at("nucleons");

    std::vector<Vertex> vertices;

    vertices.reserve(nucleons.size());

    for (const auto& nucleon : nucleons)
    {
        Vertex vertex;

        vertex.position =
            readPosition(nucleon.at("position"));

        bool proton =
            nucleon.at("type") == "proton";

        vertex.color = proton
            ? glm::vec4(0.10f, 0.35f, 1.0f, 1.0f)
            : glm::vec4(1.0f);

        vertex.size = 3.0f;

        vertices.push_back(vertex);
    }

    return createMesh(
        vertices,
        {},
        GL_POINTS
    );
}

AtomRenderer::Mesh AtomRenderer::createCloud(
    const Orbital& orbital
)
{
    std::vector<Vertex> vertices;

    vertices.reserve(orbital.cloud.size());

    for (const auto& position : orbital.cloud)
    {
        Vertex vertex;

        vertex.position = position;

        vertex.color =
            glm::vec4(1.0f, 0.68f, 0.80f, 1.0f);

        vertex.size = 1.0f;

        vertices.push_back(vertex);
    }

    return createMesh(
        vertices,
        {},
        GL_POINTS
    );
}

AtomRenderer::SphereReference
AtomRenderer::readSphereReference(
    const Json& reference
)
{
    SphereReference result;

    if (reference.is_null())
        return result;

    result.meshId =
        reference.at("mesh_id").get<std::string>();

    result.radius =
        reference.at("radius").get<float>();

    result.available = true;

    return result;
}

AtomRenderer::SphereCollection
AtomRenderer::readSphereCollection(
    const Json& references
)
{
    SphereCollection result;

    static const std::array<const char*, 6> keys =
    {
        "mean",
        "90",
        "95",
        "99",
        "covalent",
        "vdw"
    };

    for (std::size_t i = 0; i < keys.size(); ++i)
    {
        if (references.contains(keys[i]))
        {
            result[i] = readSphereReference(
                references.at(keys[i])
            );
        }
    }

    return result;
}

glm::vec4 AtomRenderer::getShellColor(int n)
{
    static const std::array<glm::vec4, 7> colors =
    {
        glm::vec4(0.25f, 0.55f, 1.00f, 1.0f),
        glm::vec4(0.20f, 0.85f, 0.65f, 1.0f),
        glm::vec4(1.00f, 0.75f, 0.20f, 1.0f),
        glm::vec4(1.00f, 0.35f, 0.35f, 1.0f),
        glm::vec4(0.75f, 0.40f, 1.00f, 1.0f),
        glm::vec4(0.30f, 0.85f, 1.00f, 1.0f),
        glm::vec4(0.90f, 0.90f, 0.90f, 1.0f)
    };

    int index = std::clamp(n - 1, 0, 6);

    return colors[static_cast<std::size_t>(index)];
}

glm::vec4 AtomRenderer::getSubshellColor(int l)
{
    static const std::array<glm::vec4, 4> colors =
    {
        glm::vec4(0.25f, 0.55f, 1.00f, 1.0f),
        glm::vec4(0.25f, 0.90f, 0.45f, 1.0f),
        glm::vec4(1.00f, 0.65f, 0.20f, 1.0f),
        glm::vec4(0.80f, 0.35f, 1.00f, 1.0f)
    };

    int index = std::clamp(l, 0, 3);

    return colors[static_cast<std::size_t>(index)];
}

bool AtomRenderer::initialize(
    const AtomicCatalog& catalog
)
{
    cleanup();

    if (!createProgram())
        return false;

    try
    {
        while (glGetError() != GL_NO_ERROR)
        {
        }

        Vertex selectionVertex;

        selectionVertex.color =
            glm::vec4(1.0f, 0.82f, 0.25f, 1.0f);

        selectionVertex.size = 1.0f;
        selectionVertex.outline = 2.0f;

        selectionMarker = createMesh(
            {selectionVertex},
            {},
            GL_POINTS
        );

        geometries.reserve(
            catalog.getSpeciesCount()
        );

        std::size_t shellCount = 0;
        std::size_t subshellCount = 0;
        std::size_t orbitalCount = 0;
        std::size_t cloudPoints = 0;
        std::size_t surfaceCount = 0;

        for (const auto& species : catalog.getSpecies())
        {
            auto insertion =
                geometries.try_emplace(species.species_id);

            Geometry& geometry =
                insertion.first->second;

            const auto& electronic =
                species.electronic_geometry;

            const auto& nuclear =
                species.nuclear_geometry;

            const auto& sharedMeshes =
                electronic.at("shared_meshes");

            for (
                auto it = sharedMeshes.begin();
                it != sharedMeshes.end();
                ++it
            )
            {
                auto meshInsertion =
                    geometry.sharedMeshes.try_emplace(it.key());

                meshInsertion.first->second = createSurface(
                    OrbitalGeometry::readMesh(it.value()),
                    false
                );
            }

            geometry.nuclearSurface =
                readSphereReference(
                    nuclear.at("surface")
                );

            geometry.nuclearRadius =
                nuclear.at("rms_radius").get<float>();

            geometry.nucleus =
                createNucleus(nuclear);

            geometry.atomicSpheres =
                readSphereCollection(
                    electronic.at("spheres")
                );

            geometry.radius = static_cast<float>(
                species.electronic_radius_95.value_or(
                    geometry.nuclearSurface.radius
                )
            );

            geometry.shells.reserve(
                species.shell_geometry.size()
            );

            for (const auto& shell : species.shell_geometry)
            {
                geometry.shells.emplace_back();

                ElectronicGroup& group =
                    geometry.shells.back();

                group.n =
                    shell.at("n").get<int>();

                group.electrons =
                    shell.at("electrons").get<int>();

                group.spheres =
                    readSphereCollection(
                        shell.at("spheres")
                    );

                group.markers = createMarkers(
                    shell.at("electron_markers")
                );

                ++shellCount;
            }

            geometry.subshells.reserve(
                species.subshell_geometry.size()
            );

            for (
                const auto& subshell :
                species.subshell_geometry
            )
            {
                geometry.subshells.emplace_back();

                ElectronicGroup& group =
                    geometry.subshells.back();

                group.n =
                    subshell.at("n").get<int>();

                group.l =
                    subshell.at("l").get<int>();

                group.electrons =
                    subshell.at("electrons").get<int>();

                group.spheres =
                    readSphereCollection(
                        subshell.at("spheres")
                    );

                group.markers = createMarkers(
                    subshell.at("electron_markers")
                );

                ++subshellCount;
            }

            auto orbitals =
                OrbitalGeometry::generate(species);

            geometry.orbitals.reserve(orbitals.size());

            for (
                std::size_t i = 0;
                i < orbitals.size();
                ++i
            )
            {
                const Orbital& orbital = orbitals[i];

                geometry.orbitals.emplace_back();

                OrbitalRenderData& data =
                    geometry.orbitals.back();

                data.n = orbital.n;
                data.l = orbital.l;
                data.index = orbital.index;

                data.electrons = orbital.electrons;
                data.occupied = orbital.occupied;

                data.surface = createSurface(
                    orbital.surface,
                    true
                );

                data.cloud = createCloud(orbital);

                data.markers = createMarkers(
                    species.orbital_geometry.at(i)
                        .at("electron_markers")
                );

                ++orbitalCount;
                ++surfaceCount;

                cloudPoints += orbital.cloud.size();
            }

            const auto& totalSurface =
                electronic.at("surface");

            if (!totalSurface.is_null())
            {
                geometry.totalDensity = createSurface(
                    OrbitalGeometry::readMesh(totalSurface),
                    false
                );

                ++surfaceCount;
            }
        }

        std::cout
            << "\n========================================\n"
            << "          ATOMIC GPU GEOMETRY\n"
            << "========================================\n"
            << "Species:             "
            << geometries.size() << '\n'
            << "Shells:              "
            << shellCount << '\n'
            << "Subshells:           "
            << subshellCount << '\n'
            << "Spatial orbitals:    "
            << orbitalCount << '\n'
            << "Probability points:  "
            << cloudPoints << '\n'
            << "Isosurfaces:         "
            << surfaceCount << '\n'
            << "Render modes:        6\n"
            << "========================================\n";
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "Atom renderer initialization error: "
            << error.what()
            << '\n';

        cleanup();

        return false;
    }

    return true;
}

void AtomRenderer::setRenderMode(
    AtomicRenderMode mode
)
{
    int value = static_cast<int>(mode);

    if (value >= 1 && value <= 6)
        settings.mode = mode;
}

AtomicRenderMode AtomRenderer::getRenderMode() const
{
    return settings.mode;
}

void AtomRenderer::setRadiusMode(
    AtomicRadiusMode mode
)
{
    int value = static_cast<int>(mode);

    if (value >= 0 && value <= 5)
        settings.radiusMode = mode;
}

AtomicRadiusMode AtomRenderer::getRadiusMode() const
{
    return settings.radiusMode;
}

void AtomRenderer::setSettings(
    const AtomicRenderSettings& value
)
{
    AtomicRenderSettings updated = value;

    int mode = static_cast<int>(updated.mode);

    if (mode < 1 || mode > 6)
        updated.mode = settings.mode;

    int radiusMode =
        static_cast<int>(updated.radiusMode);

    if (radiusMode < 0 || radiusMode > 5)
        updated.radiusMode = settings.radiusMode;

    if (!std::isfinite(updated.nuclearScale))
        updated.nuclearScale = 1.0f;

    if (!std::isfinite(updated.surfaceOpacity))
        updated.surfaceOpacity = 0.30f;

    if (!std::isfinite(updated.cloudOpacity))
        updated.cloudOpacity = 0.13f;

    if (!std::isfinite(updated.pointSize))
        updated.pointSize = 2.0f;

    updated.nuclearScale =
        std::clamp(
            updated.nuclearScale,
            1.0f,
            100000.0f
        );

    updated.surfaceOpacity =
        std::clamp(
            updated.surfaceOpacity,
            0.0f,
            1.0f
        );

    updated.cloudOpacity =
        std::clamp(
            updated.cloudOpacity,
            0.0f,
            1.0f
        );

    updated.pointSize =
        std::clamp(
            updated.pointSize,
            1.0f,
            16.0f
        );

    settings = updated;
}

const AtomicRenderSettings&
AtomRenderer::getSettings() const
{
    return settings;
}

const AtomRenderer::SphereReference*
AtomRenderer::selectSphere(
    const SphereCollection& spheres,
    bool atomicSphere
) const
{
    std::size_t index =
        static_cast<std::size_t>(settings.radiusMode);

    if (!atomicSphere && index > 3)
    {
        index = static_cast<std::size_t>(
            AtomicRadiusMode::Probability95
        );
    }

    if (index >= spheres.size())
        return nullptr;

    if (!spheres[index].available)
        return nullptr;

    return &spheres[index];
}

float AtomRenderer::getRadius(int speciesId) const
{
    auto it = geometries.find(speciesId);

    if (it == geometries.end())
        return 0.0f;

    const Geometry& geometry = it->second;

    if (settings.mode == AtomicRenderMode::AtomicSphere)
    {
        const SphereReference* sphere =
            selectSphere(
                geometry.atomicSpheres,
                true
            );

        if (sphere)
            return sphere->radius;

        return geometry.nuclearSurface.radius;
    }

    return geometry.radius;
}

void AtomRenderer::drawMesh(
    const Mesh& mesh,
    const glm::vec3& center,
    float scale,
    float sizeMultiplier,
    const glm::vec4& color,
    float opacity,
    bool lighting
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

    glUniform1f(
        sizeLocation,
        sizeMultiplier
    );

    glUniform4fv(
        colorLocation,
        1,
        glm::value_ptr(color)
    );

    glUniform1f(opacityLocation, opacity);

    glUniform1i(
        pointModeLocation,
        mesh.primitive == GL_POINTS ? 1 : 0
    );

    glUniform1i(
        lightingLocation,
        lighting ? 1 : 0
    );

    glBindVertexArray(mesh.vao);

    if (mesh.indexed)
    {
        glDrawElements(
            mesh.primitive,
            mesh.count,
            GL_UNSIGNED_INT,
            nullptr
        );
    }
    else
    {
        glDrawArrays(
            mesh.primitive,
            0,
            mesh.count
        );
    }
}

void AtomRenderer::drawSphere(
    const Geometry& geometry,
    const SphereReference& sphere,
    const glm::vec3& center,
    const glm::vec4& color,
    float opacity,
    float scaleMultiplier
) const
{
    if (!sphere.available)
        return;

    auto it =
        geometry.sharedMeshes.find(sphere.meshId);

    if (it == geometry.sharedMeshes.end())
        return;

    drawMesh(
        it->second,
        center,
        sphere.radius * scaleMultiplier,
        1.0f,
        color,
        opacity,
        true
    );
}

void AtomRenderer::renderNucleus(
    const Geometry& geometry,
    const glm::vec3& center
) const
{
    if (!settings.showNucleus)
        return;

    drawSphere(
        geometry,
        geometry.nuclearSurface,
        center,
        glm::vec4(0.25f, 0.45f, 0.95f, 1.0f),
        1.0f,
        settings.nuclearScale
    );

    drawMesh(
        geometry.nucleus,
        center,
        settings.nuclearScale,
        1.0f,
        glm::vec4(1.0f),
        1.0f,
        false
    );
}

void AtomRenderer::renderElectronicGeometry(
    const Geometry& geometry,
    const glm::vec3& center
) const
{
    switch (settings.mode)
    {
        case AtomicRenderMode::AtomicSphere:
        {
            const SphereReference* sphere =
                selectSphere(
                    geometry.atomicSpheres,
                    true
                );

            if (sphere)
            {
                drawSphere(
                    geometry,
                    *sphere,
                    center,
                    glm::vec4(0.45f, 0.70f, 0.95f, 1.0f),
                    settings.surfaceOpacity
                );
            }

            break;
        }

        case AtomicRenderMode::Shells:
        {
            for (const auto& shell : geometry.shells)
            {
                const SphereReference* sphere =
                    selectSphere(
                        shell.spheres,
                        false
                    );

                if (sphere)
                {
                    drawSphere(
                        geometry,
                        *sphere,
                        center,
                        getShellColor(shell.n),
                        settings.surfaceOpacity
                    );
                }
            }

            break;
        }

        case AtomicRenderMode::Subshells:
        {
            for (const auto& subshell : geometry.subshells)
            {
                const SphereReference* sphere =
                    selectSphere(
                        subshell.spheres,
                        false
                    );

                if (sphere)
                {
                    drawSphere(
                        geometry,
                        *sphere,
                        center,
                        getSubshellColor(subshell.l),
                        settings.surfaceOpacity
                    );
                }
            }

            break;
        }

        case AtomicRenderMode::Orbitals:
        {
            for (const auto& orbital : geometry.orbitals)
            {
                if (
                    !orbital.occupied &&
                    !settings.showVacantOrbitals
                )
                    continue;

                float opacity =
                    orbital.occupied
                    ? settings.surfaceOpacity
                    : settings.surfaceOpacity * 0.35f;

                drawMesh(
                    orbital.surface,
                    center,
                    1.0f,
                    1.0f,
                    glm::vec4(1.0f),
                    opacity,
                    true
                );
            }

            break;
        }

        case AtomicRenderMode::ProbabilityCloud:
        {
            for (const auto& orbital : geometry.orbitals)
            {
                if (
                    !orbital.occupied &&
                    !settings.showVacantOrbitals
                )
                    continue;

                float opacity =
                    orbital.occupied
                    ? 1.0f - std::pow(
                        1.0f - settings.cloudOpacity,
                        static_cast<float>(orbital.electrons)
                    )
                    : settings.cloudOpacity * 0.20f;

                drawMesh(
                    orbital.cloud,
                    center,
                    1.0f,
                    settings.pointSize,
                    glm::vec4(1.0f),
                    opacity,
                    false
                );
            }

            break;
        }

        case AtomicRenderMode::TotalDensity:
        {
            drawMesh(
                geometry.totalDensity,
                center,
                1.0f,
                1.0f,
                glm::vec4(0.70f, 0.45f, 0.95f, 1.0f),
                settings.surfaceOpacity,
                true
            );

            break;
        }
    }
}

void AtomRenderer::renderElectronMarkers(
    const Geometry& geometry,
    const glm::vec3& center
) const
{
    if (!settings.showElectronMarkers)
        return;

    auto drawMarkers =
        [&](const Mesh& markers)
        {
            drawMesh(
                markers,
                center,
                1.0f,
                1.0f,
                glm::vec4(1.0f),
                1.0f,
                false
            );
        };

    switch (settings.mode)
    {
        case AtomicRenderMode::Shells:
        {
            for (const auto& shell : geometry.shells)
                drawMarkers(shell.markers);

            break;
        }

        case AtomicRenderMode::Subshells:
        {
            for (const auto& subshell : geometry.subshells)
                drawMarkers(subshell.markers);

            break;
        }

        case AtomicRenderMode::Orbitals:
        case AtomicRenderMode::ProbabilityCloud:
        {
            for (const auto& orbital : geometry.orbitals)
            {
                if (orbital.occupied)
                    drawMarkers(orbital.markers);
            }

            break;
        }

        case AtomicRenderMode::AtomicSphere:
        case AtomicRenderMode::TotalDensity:
            break;
    }
}

void AtomRenderer::renderSelection(
    const AtomicScene& scene,
    const glm::mat4& viewProjection,
    int viewportHeight
) const
{
    if (!settings.showSelection)
        return;

    const AtomicInstance* selected =
        scene.getSelectedAtom();

    if (!selected)
        return;

    glm::vec3 center(selected->position);

    glm::vec4 clip =
        viewProjection * glm::vec4(center, 1.0f);

    if (clip.w <= 0.0f)
        return;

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
        getRadius(selected->species_id) /
        clip.w;

    float diameter = std::clamp(
        radiusPixels * 2.0f + 12.0f,
        18.0f,
        60.0f
    );

    glDisable(GL_DEPTH_TEST);

    glDepthMask(GL_FALSE);

    drawMesh(
        selectionMarker,
        center,
        1.0f,
        diameter,
        glm::vec4(1.0f),
        1.0f,
        false
    );

    glDepthMask(GL_TRUE);

    glEnable(GL_DEPTH_TEST);
}

void AtomRenderer::render(
    const AtomicScene& scene,
    const glm::mat4& viewProjection,
    int viewportWidth,
    int viewportHeight
) const
{
    if (
        !program ||
        viewportWidth <= 0 ||
        viewportHeight <= 0
    )
        return;

    GLboolean previousDepthTest =
        glIsEnabled(GL_DEPTH_TEST);

    GLboolean previousBlend =
        glIsEnabled(GL_BLEND);

    GLboolean previousCull =
        glIsEnabled(GL_CULL_FACE);

    GLboolean previousPointSize =
        glIsEnabled(GL_PROGRAM_POINT_SIZE);

    GLboolean previousDepthMask;

    GLint previousProgram = 0;
    GLint previousVAO = 0;

    GLint previousBlendSourceRGB = 0;
    GLint previousBlendDestinationRGB = 0;
    GLint previousBlendSourceAlpha = 0;
    GLint previousBlendDestinationAlpha = 0;

    glGetBooleanv(
        GL_DEPTH_WRITEMASK,
        &previousDepthMask
    );

    glGetIntegerv(
        GL_CURRENT_PROGRAM,
        &previousProgram
    );

    glGetIntegerv(
        GL_VERTEX_ARRAY_BINDING,
        &previousVAO
    );

    glGetIntegerv(
        GL_BLEND_SRC_RGB,
        &previousBlendSourceRGB
    );

    glGetIntegerv(
        GL_BLEND_DST_RGB,
        &previousBlendDestinationRGB
    );

    glGetIntegerv(
        GL_BLEND_SRC_ALPHA,
        &previousBlendSourceAlpha
    );

    glGetIntegerv(
        GL_BLEND_DST_ALPHA,
        &previousBlendDestinationAlpha
    );

    glUseProgram(program);

    glUniformMatrix4fv(
        matrixLocation,
        1,
        GL_FALSE,
        glm::value_ptr(viewProjection)
    );

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_DEPTH_TEST);

    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glDepthMask(GL_TRUE);

    for (const auto& instance : scene.getInstances())
    {
        auto it =
            geometries.find(instance.species_id);

        if (it == geometries.end())
            continue;

        glm::vec3 center(instance.position);

        renderNucleus(
            it->second,
            center
        );

        renderElectronMarkers(
            it->second,
            center
        );
    }

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_FALSE);

    std::vector<const AtomicInstance*> ordered;

    ordered.reserve(
        scene.getInstanceCount()
    );

    for (const auto& instance : scene.getInstances())
        ordered.push_back(&instance);

    std::stable_sort(
        ordered.begin(),
        ordered.end(),
        [&](const AtomicInstance* a, const AtomicInstance* b)
        {
            glm::vec4 clipA =
                viewProjection *
                glm::vec4(glm::vec3(a->position), 1.0f);

            glm::vec4 clipB =
                viewProjection *
                glm::vec4(glm::vec3(b->position), 1.0f);

            return clipA.w > clipB.w;
        }
    );

    for (const AtomicInstance* instance : ordered)
    {
        auto it =
            geometries.find(instance->species_id);

        if (it == geometries.end())
            continue;

        renderElectronicGeometry(
            it->second,
            glm::vec3(instance->position)
        );
    }

    glDisable(GL_BLEND);

    glDepthMask(GL_TRUE);

    renderSelection(
        scene,
        viewProjection,
        viewportHeight
    );

    glBindVertexArray(
        static_cast<unsigned int>(previousVAO)
    );

    glUseProgram(
        static_cast<unsigned int>(previousProgram)
    );

    glDepthMask(previousDepthMask);

    glBlendFuncSeparate(
        previousBlendSourceRGB,
        previousBlendDestinationRGB,
        previousBlendSourceAlpha,
        previousBlendDestinationAlpha
    );

    if (previousDepthTest)
        glEnable(GL_DEPTH_TEST);
    else
        glDisable(GL_DEPTH_TEST);

    if (previousBlend)
        glEnable(GL_BLEND);
    else
        glDisable(GL_BLEND);

    if (previousCull)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);

    if (previousPointSize)
        glEnable(GL_PROGRAM_POINT_SIZE);
    else
        glDisable(GL_PROGRAM_POINT_SIZE);
}

void AtomRenderer::destroyMesh(Mesh& mesh)
{
    if (mesh.ebo)
        glDeleteBuffers(1, &mesh.ebo);

    if (mesh.vbo)
        glDeleteBuffers(1, &mesh.vbo);

    if (mesh.vao)
        glDeleteVertexArrays(1, &mesh.vao);

    mesh = {};
}

void AtomRenderer::destroyGeometry(
    Geometry& geometry
)
{
    for (auto& entry : geometry.sharedMeshes)
        destroyMesh(entry.second);

    geometry.sharedMeshes.clear();

    destroyMesh(geometry.nucleus);

    for (auto& shell : geometry.shells)
        destroyMesh(shell.markers);

    for (auto& subshell : geometry.subshells)
        destroyMesh(subshell.markers);

    for (auto& orbital : geometry.orbitals)
    {
        destroyMesh(orbital.surface);
        destroyMesh(orbital.cloud);
        destroyMesh(orbital.markers);
    }

    destroyMesh(geometry.totalDensity);

    geometry.shells.clear();
    geometry.subshells.clear();
    geometry.orbitals.clear();
}

void AtomRenderer::cleanup()
{
    for (auto& entry : geometries)
        destroyGeometry(entry.second);

    geometries.clear();

    destroyMesh(selectionMarker);

    if (program)
        glDeleteProgram(program);

    program = 0;
}