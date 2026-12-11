#include "AtomRenderer.h"

#include <glad/glad.h>

#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>


namespace
{
    constexpr float PI =
        3.14159265358979323846f;

    constexpr float ELECTRON_MARKER_SIZE = 6.0f;
    constexpr float VACANCY_MARKER_SIZE = 6.0f;

    const glm::vec4 PROTON_COLOR(
        0.12f, 0.35f, 1.0f, 1.0f
    );

    const glm::vec4 NEUTRON_COLOR(
        0.95f, 0.95f, 0.95f, 1.0f
    );

    const glm::vec4 ELECTRON_COLOR(
        1.0f, 0.08f, 0.08f, 1.0f
    );

    const glm::vec4 VACANCY_COLOR(
        0.0f, 0.0f, 0.0f, 1.0f
    );

    const glm::vec4 DENSITY_COLOR(
        0.55f, 0.35f, 0.85f, 1.0f
    );

    const glm::vec4 CLOUD_COLOR(
        0.65f, 0.55f, 0.95f, 1.0f
    );

    const glm::vec4 ATOMIC_COLOR(
        0.45f, 0.65f, 0.85f, 1.0f
    );

    const glm::vec4 SELECTION_COLOR(
        1.0f, 0.85f, 0.20f, 1.0f
    );

    const char* VERTEX_SHADER = R"GLSL(
        #version 330 core

        layout(location = 0) in vec3 aPosition;
        layout(location = 1) in vec3 aNormal;
        layout(location = 2) in float aPhase;

        uniform mat4 uViewProjection;
        uniform mat4 uModel;

        uniform float uPointSize;
        uniform bool uReverseNormal;

        out vec3 vNormal;
        out float vPhase;

        void main()
        {
            vec4 worldPosition =
                uModel * vec4(aPosition, 1.0);

            gl_Position =
                uViewProjection * worldPosition;

            vec3 normal =
                mat3(uModel) * aNormal;

            float magnitude = length(normal);

            vNormal = magnitude > 0.0
                ? normal / magnitude
                : vec3(0.0, 0.0, 1.0);

            if (uReverseNormal)
                vNormal = -vNormal;

            vPhase = aPhase;

            gl_PointSize = uPointSize;
        }
    )GLSL";

    const char* FRAGMENT_SHADER = R"GLSL(
        #version 330 core

        in vec3 vNormal;
        in float vPhase;

        uniform vec4 uColor;
        uniform float uOpacity;

        uniform bool uPointMode;
        uniform bool uLighting;
        uniform bool uUsePhase;

        out vec4 fragmentColor;

        void main()
        {
            vec3 color = uColor.rgb;
            float alpha = uColor.a * uOpacity;

            if (uUsePhase)
            {
                if (vPhase > 0.1)
                {
                    color = vec3(
                        0.18, 0.42, 0.95
                    );
                }
                else if (vPhase < -0.1)
                {
                    color = vec3(
                        0.95, 0.22, 0.20
                    );
                }
            }

            if (uPointMode)
            {
                vec2 coordinate =
                    gl_PointCoord * 2.0 - 1.0;

                float radius =
                    length(coordinate);

                if (radius > 1.0)
                    discard;

                float edge =
                    1.0 - smoothstep(
                        0.78,
                        1.0,
                        radius
                    );

                alpha *= edge;

                if (
                    max(
                        color.r,
                        max(color.g, color.b)
                    ) < 0.05
                )
                {
                    float outline =
                        smoothstep(
                            0.58,
                            0.82,
                            radius
                        );

                    color = mix(
                        color,
                        vec3(0.55),
                        outline
                    );
                }
            }
            else if (uLighting)
            {
                vec3 normal =
                    normalize(vNormal);

                vec3 lightDirection =
                    normalize(
                        vec3(0.45, 0.65, 1.0)
                    );

                float diffuse =
                    abs(
                        dot(
                            normal,
                            lightDirection
                        )
                    );

                float intensity =
                    0.35 + 0.65 * diffuse;

                color *= intensity;
            }

            fragmentColor =
                vec4(color, alpha);
        }
    )GLSL";


    glm::mat4 translation(
        const glm::vec3& position
    ) noexcept
    {
        glm::mat4 result(1.0f);

        result[3] =
            glm::vec4(position, 1.0f);

        return result;
    }


    glm::mat4 uniformScale(
        float scale
    ) noexcept
    {
        glm::mat4 result(1.0f);

        result[0][0] = scale;
        result[1][1] = scale;
        result[2][2] = scale;

        return result;
    }


    float optionalRadius(
        const std::optional<double>& radius,
        float fallback
    ) noexcept
    {
        return radius
            ? static_cast<float>(*radius)
            : fallback;
    }


    bool markerMode(
        AtomicRenderMode mode
    ) noexcept
    {
        return
            mode == AtomicRenderMode::Shells ||
            mode == AtomicRenderMode::Subshells ||
            mode == AtomicRenderMode::Orbitals ||
            mode == AtomicRenderMode::ProbabilityCloud;
    }
}


AtomRenderer::~AtomRenderer()
{
    cleanup();
}


bool AtomRenderer::initialize(
    const AtomicCatalog& catalog
)
{
    cleanup();

    try
    {
        if (!geometry.initialize(catalog))
        {
            throw std::runtime_error(
                "Invalid atomic geometry catalog"
            );
        }

        if (!createProgram())
        {
            throw std::runtime_error(
                "Cannot create atomic shader program"
            );
        }

        unitSphere = createUnitSphere();

        uploadResources();

        prepareSpecies(catalog);

        std::cout
            << "Atomic renderer initialized\n"
            << "Species: "
            << speciesData.size() << '\n'
            << "Uploaded geometry meshes: "
            << resources.size() << '\n';

        return true;
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "Atomic renderer initialization failed: "
            << error.what()
            << '\n';

        cleanup();

        return false;
    }
}


bool AtomRenderer::initialize(
    const AtomicCatalog& catalog,
    const std::string& geometryPath
)
{
    static_cast<void>(geometryPath);

    return initialize(catalog);
}


bool AtomRenderer::initialize(
    const AtomicCatalog& catalog,
    const OrbitalGeometry& library
)
{
    static_cast<void>(library);

    return initialize(catalog);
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

    const std::size_t count =
        indices.empty()
            ? vertices.size()
            : indices.size();

    if (
        count >
        static_cast<std::size_t>(
            std::numeric_limits<int>::max()
        )
    )
    {
        throw std::runtime_error(
            "Geometry exceeds OpenGL draw limits"
        );
    }

    mesh.primitive = primitive;

    mesh.indexed = !indices.empty();

    mesh.count = static_cast<int>(count);

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);

    glBindVertexArray(mesh.vao);

    glBindBuffer(
        GL_ARRAY_BUFFER,
        mesh.vbo
    );

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            vertices.size() * sizeof(Vertex)
        ),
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
            static_cast<GLsizeiptr>(
                indices.size() *
                sizeof(std::uint32_t)
            ),
            indices.data(),
            GL_STATIC_DRAW
        );
    }

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(
            offsetof(Vertex, position)
        )
    );

    glEnableVertexAttribArray(1);

    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(
            offsetof(Vertex, normal)
        )
    );

    glEnableVertexAttribArray(2);

    glVertexAttribPointer(
        2,
        1,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(
            offsetof(Vertex, phase)
        )
    );

    glBindVertexArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return mesh;
}


AtomRenderer::Mesh AtomRenderer::createUnitSphere()
{
    constexpr int latitudeCount = 24;
    constexpr int longitudeCount = 48;

    std::vector<Vertex> vertices;

    std::vector<std::uint32_t> indices;

    vertices.reserve(
        2 +
        (latitudeCount - 1) *
        longitudeCount
    );

    indices.reserve(
        6 *
        longitudeCount *
        (latitudeCount - 1)
    );

    vertices.push_back({
        glm::vec3(0.0f, 1.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        0.0f
    });

    for (
        int latitude = 1;
        latitude < latitudeCount;
        ++latitude
    )
    {
        const float theta =
            PI *
            static_cast<float>(latitude) /
            latitudeCount;

        const float y = std::cos(theta);

        const float radial = std::sin(theta);

        for (
            int longitude = 0;
            longitude < longitudeCount;
            ++longitude
        )
        {
            const float phi =
                2.0f * PI *
                static_cast<float>(longitude) /
                longitudeCount;

            const glm::vec3 position(
                radial * std::cos(phi),
                y,
                radial * std::sin(phi)
            );

            vertices.push_back({
                position,
                position,
                0.0f
            });
        }
    }

    const auto bottomIndex =
        static_cast<std::uint32_t>(
            vertices.size()
        );

    vertices.push_back({
        glm::vec3(0.0f, -1.0f, 0.0f),
        glm::vec3(0.0f, -1.0f, 0.0f),
        0.0f
    });

    for (
        int longitude = 0;
        longitude < longitudeCount;
        ++longitude
    )
    {
        const auto current =
            static_cast<std::uint32_t>(
                1 + longitude
            );

        const auto next =
            static_cast<std::uint32_t>(
                1 +
                (longitude + 1) %
                longitudeCount
            );

        indices.insert(
            indices.end(),
            {0, next, current}
        );
    }

    for (
        int latitude = 0;
        latitude < latitudeCount - 2;
        ++latitude
    )
    {
        const int upper =
            1 + latitude * longitudeCount;

        const int lower =
            upper + longitudeCount;

        for (
            int longitude = 0;
            longitude < longitudeCount;
            ++longitude
        )
        {
            const int next =
                (longitude + 1) %
                longitudeCount;

            const auto a =
                static_cast<std::uint32_t>(
                    upper + longitude
                );

            const auto b =
                static_cast<std::uint32_t>(
                    upper + next
                );

            const auto c =
                static_cast<std::uint32_t>(
                    lower + longitude
                );

            const auto d =
                static_cast<std::uint32_t>(
                    lower + next
                );

            indices.insert(
                indices.end(),
                {a, b, c, b, d, c}
            );
        }
    }

    const int finalRing =
        1 +
        (latitudeCount - 2) *
        longitudeCount;

    for (
        int longitude = 0;
        longitude < longitudeCount;
        ++longitude
    )
    {
        const auto current =
            static_cast<std::uint32_t>(
                finalRing + longitude
            );

        const auto next =
            static_cast<std::uint32_t>(
                finalRing +
                (longitude + 1) %
                longitudeCount
            );

        indices.insert(
            indices.end(),
            {current, next, bottomIndex}
        );
    }

    return createMesh(
        vertices,
        indices,
        GL_TRIANGLES
    );
}


AtomRenderer::Mesh AtomRenderer::createResourceMesh(
    const AtomicGeometryResource& resource
)
{
    std::vector<Vertex> vertices;

    vertices.reserve(
        resource.vertices.size()
    );

    const bool hasNormals =
        resource.normals.size() ==
        resource.vertices.size();

    const bool hasPhase =
        resource.phase.size() ==
        resource.vertices.size();

    for (
        std::size_t i = 0;
        i < resource.vertices.size();
        ++i
    )
    {
        Vertex vertex;

        vertex.position =
            OrbitalGeometry::toVector(
                resource.vertices[i]
            );

        if (hasNormals)
        {
            vertex.normal =
                OrbitalGeometry::toVector(
                    resource.normals[i]
                );
        }

        if (hasPhase)
        {
            vertex.phase =
                static_cast<float>(
                    resource.phase[i]
                );
        }

        vertices.push_back(vertex);
    }

    std::vector<std::uint32_t> indices;

    indices.reserve(
        resource.indices.size() * 3
    );

    for (const auto& triangle : resource.indices)
    {
        indices.push_back(triangle[0]);
        indices.push_back(triangle[1]);
        indices.push_back(triangle[2]);
    }

    const unsigned int primitive =
        resource.primitive ==
            AtomicGeometryPrimitive::Points
        ? GL_POINTS
        : GL_TRIANGLES;

    return createMesh(
        vertices,
        indices,
        primitive
    );
}


AtomRenderer::Mesh AtomRenderer::createPointMesh(
    const std::vector<glm::vec3>& points
)
{
    std::vector<Vertex> vertices;

    vertices.reserve(points.size());

    for (const auto& point : points)
    {
        vertices.push_back({
            point,
            glm::vec3(0.0f),
            0.0f
        });
    }

    return createMesh(
        vertices,
        {},
        GL_POINTS
    );
}


void AtomRenderer::uploadResources()
{
    resources.reserve(
        geometry.getResourceCount()
    );

    for (const auto& entry : speciesData)
    {
        static_cast<void>(entry);
    }

    const auto upload =
        [this](int geometryId)
        {
            if (
                resources.find(geometryId) !=
                resources.end()
            )
            {
                return;
            }

            const auto* resource =
                geometry.find(geometryId);

            if (!resource)
            {
                throw std::runtime_error(
                    "Missing geometry resource"
                );
            }

            if (
                resource->primitive !=
                    AtomicGeometryPrimitive::Triangles &&
                resource->primitive !=
                    AtomicGeometryPrimitive::Points
            )
            {
                return;
            }

            auto inserted =
                resources.try_emplace(geometryId);

            inserted.first->second.mesh =
                createResourceMesh(*resource);
        };

    const auto* sphere =
        geometry.getUnitSphere();

    if (!sphere)
    {
        throw std::runtime_error(
            "Missing shared unit sphere"
        );
    }

    static_cast<void>(upload);
}


void AtomRenderer::prepareSpecies(
    const AtomicCatalog& catalog
)
{
    speciesData.reserve(
        catalog.getSpeciesCount()
    );

    for (
        const auto& resource :
        catalog.getGeometryResources()
    )
    {
        if (
            resource.primitive ==
                AtomicGeometryPrimitive::Triangles ||
            resource.primitive ==
                AtomicGeometryPrimitive::Points
        )
        {
            auto inserted =
                resources.try_emplace(
                    resource.geometry_id
                );

            if (inserted.second)
            {
                inserted.first->second.mesh =
                    createResourceMesh(resource);
            }
        }
    }

    for (const auto& species : catalog.getSpecies())
    {
        auto inserted =
            speciesData.try_emplace(
                species.species_id
            );

        auto& data =
            inserted.first->second;

        data.species = &species;

        data.displayRadius =
            optionalRadius(
                species.atomic_radius,
                static_cast<float>(
                    species.nuclear_radius
                )
            );

        const auto orbitals =
            geometry.generate(species);

        data.orbitals.reserve(
            orbitals.size()
        );

        std::vector<glm::vec3>
            electronPositions;

        std::vector<glm::vec3>
            vacancyPositions;

        electronPositions.reserve(
            static_cast<std::size_t>(
                species.electrons
            )
        );

        vacancyPositions.reserve(
            static_cast<std::size_t>(
                species.vacancyCount()
            )
        );

        for (const auto& orbital : orbitals)
        {
            OrbitalInstance instance;

            instance.n = orbital.n;
            instance.l = orbital.l;

            instance.electrons =
                orbital.electrons;

            instance.surfaceId =
                orbital.data->surface_id;

            instance.cloudId =
                orbital.data->cloud_id;

            instance.transform =
                orbital.modelMatrix(
                    glm::vec3(0.0f)
                );

            data.orbitals.push_back(instance);

            for (int slot = 0; slot < 2; ++slot)
            {
                const glm::vec3 position =
                    orbital.markerPosition(
                        static_cast<std::size_t>(
                            slot
                        )
                    );

                if (slot < orbital.electrons)
                {
                    electronPositions.push_back(
                        position
                    );
                }
                else
                {
                    vacancyPositions.push_back(
                        position
                    );
                }
            }
        }

        data.electronMarkers =
            createPointMesh(
                electronPositions
            );

        data.vacancyMarkers =
            createPointMesh(
                vacancyPositions
            );

        const auto* nucleus =
            geometry.find(
                species.nuclear_geometry_id
            );

        if (!nucleus)
        {
            throw std::runtime_error(
                "Missing nuclear geometry"
            );
        }

        data.nucleons.reserve(
            nucleus->vertices.size()
        );

        for (
            std::size_t i = 0;
            i < nucleus->vertices.size();
            ++i
        )
        {
            Marker marker;

            marker.position =
                OrbitalGeometry::toVector(
                    nucleus->vertices[i]
                );

            marker.color =
                nucleus->parameters.particle_types[i] ==
                    AtomicParticleType::Proton
                ? PROTON_COLOR
                : NEUTRON_COLOR;

            data.nucleons.push_back(marker);
        }
    }
}


unsigned int AtomRenderer::compileShader(
    unsigned int type,
    const char* source
)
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

    int success = GL_FALSE;

    glGetShaderiv(
        shader,
        GL_COMPILE_STATUS,
        &success
    );

    if (success == GL_TRUE)
        return shader;

    int length = 0;

    glGetShaderiv(
        shader,
        GL_INFO_LOG_LENGTH,
        &length
    );

    std::string message(
        static_cast<std::size_t>(
            std::max(length, 1)
        ),
        '\0'
    );

    glGetShaderInfoLog(
        shader,
        length,
        nullptr,
        message.data()
    );

    std::cerr
        << "Atomic shader compilation failed:\n"
        << message
        << '\n';

    glDeleteShader(shader);

    return 0;
}


bool AtomRenderer::createProgram()
{
    const unsigned int vertex =
        compileShader(
            GL_VERTEX_SHADER,
            VERTEX_SHADER
        );

    if (!vertex)
        return false;

    const unsigned int fragment =
        compileShader(
            GL_FRAGMENT_SHADER,
            FRAGMENT_SHADER
        );

    if (!fragment)
    {
        glDeleteShader(vertex);

        return false;
    }

    program = glCreateProgram();

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);

    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    int success = GL_FALSE;

    glGetProgramiv(
        program,
        GL_LINK_STATUS,
        &success
    );

    if (success != GL_TRUE)
    {
        int length = 0;

        glGetProgramiv(
            program,
            GL_INFO_LOG_LENGTH,
            &length
        );

        std::string message(
            static_cast<std::size_t>(
                std::max(length, 1)
            ),
            '\0'
        );

        glGetProgramInfoLog(
            program,
            length,
            nullptr,
            message.data()
        );

        std::cerr
            << "Atomic shader linking failed:\n"
            << message
            << '\n';

        glDeleteProgram(program);

        program = 0;

        return false;
    }

    locations.viewProjection =
        glGetUniformLocation(
            program,
            "uViewProjection"
        );

    locations.model =
        glGetUniformLocation(
            program,
            "uModel"
        );

    locations.color =
        glGetUniformLocation(
            program,
            "uColor"
        );

    locations.opacity =
        glGetUniformLocation(
            program,
            "uOpacity"
        );

    locations.pointSize =
        glGetUniformLocation(
            program,
            "uPointSize"
        );

    locations.pointMode =
        glGetUniformLocation(
            program,
            "uPointMode"
        );

    locations.lighting =
        glGetUniformLocation(
            program,
            "uLighting"
        );

    locations.usePhase =
        glGetUniformLocation(
            program,
            "uUsePhase"
        );

    locations.reverseNormal =
        glGetUniformLocation(
            program,
            "uReverseNormal"
        );

    return true;
}


void AtomRenderer::draw(
    const DrawCommand& command
) const
{
    if (
        !command.mesh ||
        !command.mesh->vao ||
        command.mesh->count <= 0 ||
        command.opacity <= 0.0f
    )
    {
        return;
    }

    const auto& mesh =
        *command.mesh;

    glUniformMatrix4fv(
        locations.model,
        1,
        GL_FALSE,
        glm::value_ptr(command.model)
    );

    glUniform4fv(
        locations.color,
        1,
        glm::value_ptr(command.color)
    );

    glUniform1f(
        locations.opacity,
        command.opacity
    );

    glUniform1f(
        locations.pointSize,
        command.pointSize
    );

    glUniform1i(
        locations.pointMode,
        mesh.primitive == GL_POINTS
    );

    glUniform1i(
        locations.lighting,
        command.lighting
    );

    glUniform1i(
        locations.usePhase,
        command.usePhase
    );

    glUniform1i(
        locations.reverseNormal,
        command.reverseNormal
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
    const glm::vec3& center,
    float radius,
    const glm::vec4& color,
    float opacity,
    bool lighting
) const
{
    if (radius <= 0.0f)
        return;

    DrawCommand command;

    command.mesh = &unitSphere;

    command.model =
        translation(center) *
        uniformScale(radius);

    command.color = color;
    command.opacity = opacity;
    command.lighting = lighting;

    draw(command);
}


void AtomRenderer::drawResource(
    int geometryId,
    const glm::mat4& transform,
    const glm::vec4& color,
    float opacity,
    float pointSize,
    bool usePhase
) const
{
    const auto* resource =
        geometry.find(geometryId);

    if (!resource)
        return;

    const auto& parameters =
        resource->parameters;

    switch (resource->primitive)
    {
        case AtomicGeometryPrimitive::Triangles:
        case AtomicGeometryPrimitive::Points:
        {
            const auto it =
                resources.find(geometryId);

            if (it == resources.end())
                return;

            DrawCommand command;

            command.mesh =
                &it->second.mesh;

            command.model = transform;
            command.color = color;
            command.opacity = opacity;
            command.pointSize = pointSize;

            command.lighting =
                resource->primitive ==
                AtomicGeometryPrimitive::Triangles;

            command.usePhase =
                usePhase && resource->hasPhase();

            draw(command);

            break;
        }

        case AtomicGeometryPrimitive::AnalyticSphere:
        {
            if (!parameters.radius)
                return;

            DrawCommand command;

            command.mesh = &unitSphere;

            command.model =
                transform *
                uniformScale(
                    static_cast<float>(
                        *parameters.radius
                    )
                );

            command.color = color;
            command.opacity = opacity;
            command.lighting = true;

            draw(command);

            break;
        }

        case AtomicGeometryPrimitive::AnalyticSpheres:
        {
            for (
                auto it = parameters.surfaces.rbegin();
                it != parameters.surfaces.rend();
                ++it
            )
            {
                const auto& surface = *it;

                DrawCommand command;

                command.mesh = &unitSphere;

                command.model =
                    transform *
                    uniformScale(
                        static_cast<float>(
                            surface.radius
                        )
                    );

                command.color = color;

                if (usePhase)
                {
                    if (surface.phase > 0)
                    {
                        command.color =
                            glm::vec4(
                                0.18f,
                                0.42f,
                                0.95f,
                                1.0f
                            );
                    }
                    else if (surface.phase < 0)
                    {
                        command.color =
                            glm::vec4(
                                0.95f,
                                0.22f,
                                0.20f,
                                1.0f
                            );
                    }
                }

                command.opacity = opacity;
                command.lighting = true;

                command.reverseNormal =
                    !surface.outward;

                draw(command);
            }

            break;
        }

        case AtomicGeometryPrimitive::GeometryReference:
        {
            if (!parameters.geometry_id)
                return;

            const glm::mat4 referenceTransform =
                OrbitalGeometry::makeTransform(
                    glm::vec3(0.0f),
                    OrbitalGeometry::toMatrix(
                        parameters.rotation
                    ),
                    static_cast<float>(
                        parameters.scale
                    )
                );

            drawResource(
                *parameters.geometry_id,
                transform * referenceTransform,
                color,
                opacity,
                pointSize,
                usePhase
            );

            break;
        }

        case AtomicGeometryPrimitive::SphereInstances:
            break;
    }
}


void AtomRenderer::renderNucleus(
    const SpeciesGeometry& data,
    const glm::vec3& center
) const
{
    if (
        !settings.showNucleus ||
        !data.species ||
        data.nucleons.empty()
    )
    {
        return;
    }

    const float radius =
        static_cast<float>(
            data.species->nuclear_radius
        ) *
        settings.nuclearScale;

    if (radius <= 0.0f)
        return;

    const float count =
        static_cast<float>(
            data.nucleons.size()
        );

    const float particleRadius =
        count == 1.0f
        ? radius
        : radius / std::cbrt(count);

    for (const auto& nucleon : data.nucleons)
    {
        drawSphere(
            center +
                nucleon.position * radius,
            particleRadius,
            nucleon.color,
            1.0f
        );
    }
}


void AtomRenderer::renderElectronicGeometry(
    const SpeciesGeometry& data,
    const glm::vec3& center
) const
{
    if (
        !data.species ||
        data.species->electrons == 0
    )
    {
        return;
    }

    const auto& species =
        *data.species;

    const glm::mat4 atomTransform =
        translation(center);

    switch (settings.mode)
    {
        case AtomicRenderMode::AtomicSphere:
        {
            drawSphere(
                center,
                selectAtomicRadius(data),
                ATOMIC_COLOR,
                settings.surfaceOpacity
            );

            break;
        }

        case AtomicRenderMode::Shells:
        {
            for (
                auto it = species.shells.rbegin();
                it != species.shells.rend();
                ++it
            )
            {
                drawSphere(
                    center,
                    selectRadius(it->radii),
                    shellColor(it->n),
                    settings.surfaceOpacity
                );
            }

            break;
        }

        case AtomicRenderMode::Subshells:
        {
            for (
                auto it = species.subshells.rbegin();
                it != species.subshells.rend();
                ++it
            )
            {
                drawSphere(
                    center,
                    selectRadius(it->radii),
                    subshellColor(it->l),
                    settings.surfaceOpacity
                );
            }

            break;
        }

        case AtomicRenderMode::Orbitals:
        {
            for (const auto& orbital : data.orbitals)
            {
                const bool occupied =
                    orbital.electrons > 0;

                if (
                    !occupied &&
                    !settings.showVacantOrbitals
                )
                {
                    continue;
                }

                const float opacity =
                    occupied
                    ? settings.surfaceOpacity
                    : settings.surfaceOpacity * 0.35f;

                drawResource(
                    orbital.surfaceId,
                    atomTransform *
                        orbital.transform,
                    glm::vec4(1.0f),
                    opacity,
                    settings.pointSize,
                    true
                );
            }

            break;
        }

        case AtomicRenderMode::ProbabilityCloud:
        {
            for (const auto& orbital : data.orbitals)
            {
                const bool occupied =
                    orbital.electrons > 0;

                if (
                    !occupied &&
                    !settings.showVacantOrbitals
                )
                {
                    continue;
                }

                const float opacity =
                    occupied
                    ? settings.cloudOpacity
                    : settings.cloudOpacity * 0.30f;

                drawResource(
                    orbital.cloudId,
                    atomTransform *
                        orbital.transform,
                    CLOUD_COLOR,
                    opacity,
                    settings.pointSize,
                    false
                );
            }

            break;
        }

        case AtomicRenderMode::TotalDensity:
        {
            if (!species.density_geometry_id)
                return;

            drawResource(
                *species.density_geometry_id,
                atomTransform,
                DENSITY_COLOR,
                settings.surfaceOpacity,
                settings.pointSize,
                false
            );

            break;
        }
    }
}


void AtomRenderer::renderMarkers(
    const SpeciesGeometry& data,
    const glm::vec3& center
) const
{
    if (!markerMode(settings.mode))
        return;

    if (settings.showElectronMarkers)
    {
        DrawCommand command;

        command.mesh =
            &data.electronMarkers;

        command.model =
            translation(center);

        command.color =
            ELECTRON_COLOR;

        command.pointSize =
            ELECTRON_MARKER_SIZE;

        draw(command);
    }

    if (settings.showElectronVacancies)
    {
        DrawCommand command;

        command.mesh =
            &data.vacancyMarkers;

        command.model =
            translation(center);

        command.color =
            VACANCY_COLOR;

        command.pointSize =
            VACANCY_MARKER_SIZE;

        draw(command);
    }
}


void AtomRenderer::renderSelection(
    const AtomicScene& scene
) const
{
    if (!settings.showSelection)
        return;

    const auto* selected =
        scene.getSelectedAtom();

    if (!selected)
        return;

    constexpr float SELECTION_RADIUS = 0.1f;

    GLint previousPolygonMode[2];

    glGetIntegerv(
        GL_POLYGON_MODE,
        previousPolygonMode
    );

    glPolygonMode(
        GL_FRONT_AND_BACK,
        GL_LINE
    );

    drawSphere(
        selected->position,
        SELECTION_RADIUS,
        SELECTION_COLOR,
        0.65f,
        false
    );

    glPolygonMode(
        GL_FRONT_AND_BACK,
        previousPolygonMode[0]
    );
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
        viewportHeight <= 0 ||
        speciesData.empty()
    )
    {
        return;
    }

    GLint previousProgram = 0;
    GLint previousVAO = 0;

    GLint previousBlendSourceRGB = 0;
    GLint previousBlendDestinationRGB = 0;
    GLint previousBlendSourceAlpha = 0;
    GLint previousBlendDestinationAlpha = 0;

    GLboolean previousDepthMask = GL_TRUE;

    const GLboolean previousDepthTest =
        glIsEnabled(GL_DEPTH_TEST);

    const GLboolean previousBlend =
        glIsEnabled(GL_BLEND);

    const GLboolean previousCull =
        glIsEnabled(GL_CULL_FACE);

    const GLboolean previousPointSize =
        glIsEnabled(GL_PROGRAM_POINT_SIZE);

    glGetIntegerv(
        GL_CURRENT_PROGRAM,
        &previousProgram
    );

    glGetIntegerv(
        GL_VERTEX_ARRAY_BINDING,
        &previousVAO
    );

    glGetBooleanv(
        GL_DEPTH_WRITEMASK,
        &previousDepthMask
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
        locations.viewProjection,
        1,
        GL_FALSE,
        glm::value_ptr(viewProjection)
    );

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);

    glDisable(GL_CULL_FACE);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_TRUE);

    const auto& instances =
        scene.getInstances();

    for (const auto& atom : instances)
    {
        const auto it =
            speciesData.find(atom.species_id);

        if (it == speciesData.end())
            continue;

        renderNucleus(
            it->second,
            atom.position
        );

        renderMarkers(
            it->second,
            atom.position
        );
    }

    struct VisibleAtom
    {
        const SpeciesGeometry* data = nullptr;

        glm::vec3 position{0.0f};

        float depth = 0.0f;
    };

    std::vector<VisibleAtom> visible;

    visible.reserve(instances.size());

    for (const auto& atom : instances)
    {
        const auto it =
            speciesData.find(atom.species_id);

        if (it == speciesData.end())
            continue;

        const glm::vec4 projected =
            viewProjection *
            glm::vec4(
                atom.position,
                1.0f
            );

        const float depth =
            std::abs(projected.w) > 1e-8f
            ? projected.z / projected.w
            : projected.z;

        visible.push_back({
            &it->second,
            atom.position,
            depth
        });
    }

    std::sort(
        visible.begin(),
        visible.end(),
        [](const VisibleAtom& a,
           const VisibleAtom& b)
        {
            return a.depth > b.depth;
        }
    );

    glDepthMask(GL_FALSE);

    for (const auto& atom : visible)
    {
        renderElectronicGeometry(
            *atom.data,
            atom.position
        );
    }

    renderSelection(scene);

    glDepthMask(previousDepthMask);

    glBlendFuncSeparate(
        previousBlendSourceRGB,
        previousBlendDestinationRGB,
        previousBlendSourceAlpha,
        previousBlendDestinationAlpha
    );

    if (!previousDepthTest)
        glDisable(GL_DEPTH_TEST);

    if (!previousBlend)
        glDisable(GL_BLEND);

    if (previousCull)
        glEnable(GL_CULL_FACE);

    if (!previousPointSize)
        glDisable(GL_PROGRAM_POINT_SIZE);

    glBindVertexArray(
        static_cast<unsigned int>(
            previousVAO
        )
    );

    glUseProgram(
        static_cast<unsigned int>(
            previousProgram
        )
    );
}


float AtomRenderer::selectRadius(
    const AtomicRadii& radii
) const noexcept
{
    switch (settings.radiusMode)
    {
        case AtomicRadiusMode::Mean:
            return static_cast<float>(
                radii.mean
            );

        case AtomicRadiusMode::Probability90:
            return static_cast<float>(
                radii.r90
            );

        case AtomicRadiusMode::Probability95:
            return static_cast<float>(
                radii.r95
            );

        case AtomicRadiusMode::Probability99:
            return static_cast<float>(
                radii.r99
            );

        case AtomicRadiusMode::Covalent:
        case AtomicRadiusMode::VanDerWaals:
            return static_cast<float>(
                radii.r95
            );
    }

    return static_cast<float>(
        radii.r95
    );
}


float AtomRenderer::selectAtomicRadius(
    const SpeciesGeometry& data
) const noexcept
{
    if (!data.species)
        return 0.0f;

    const auto& species =
        *data.species;

    switch (settings.radiusMode)
    {
        case AtomicRadiusMode::Covalent:
            return optionalRadius(
                species.covalent_radius,
                data.displayRadius
            );

        case AtomicRadiusMode::VanDerWaals:
            return optionalRadius(
                species.vdw_radius,
                data.displayRadius
            );

        case AtomicRadiusMode::Probability95:
            return data.displayRadius;

        case AtomicRadiusMode::Mean:
        case AtomicRadiusMode::Probability90:
        case AtomicRadiusMode::Probability99:
            return data.displayRadius;
    }

    return data.displayRadius;
}


float AtomRenderer::getRadius(
    int speciesId
) const
{
    const auto it =
        speciesData.find(speciesId);

    if (it == speciesData.end())
        return 0.0f;

    const auto& data =
        it->second;

    if (!data.species)
        return 0.0f;

    if (data.species->electrons == 0)
    {
        return static_cast<float>(
            data.species->nuclear_radius
        ) *
        settings.nuclearScale;
    }

    if (
        settings.mode ==
        AtomicRenderMode::AtomicSphere
    )
    {
        return selectAtomicRadius(data);
    }

    if (
        settings.mode ==
        AtomicRenderMode::Shells
    )
    {
        float radius = 0.0f;

        for (const auto& shell : data.species->shells)
        {
            radius = std::max(
                radius,
                selectRadius(shell.radii)
            );
        }

        return radius;
    }

    if (
        settings.mode ==
        AtomicRenderMode::Subshells
    )
    {
        float radius = 0.0f;

        for (
            const auto& subshell :
            data.species->subshells
        )
        {
            radius = std::max(
                radius,
                selectRadius(subshell.radii)
            );
        }

        return radius;
    }

    return data.displayRadius;
}


glm::vec4 AtomRenderer::shellColor(int n)
{
    static const std::array<glm::vec4, 7> colors =
    {{
        {0.25f, 0.55f, 0.95f, 1.0f},
        {0.20f, 0.80f, 0.65f, 1.0f},
        {0.95f, 0.75f, 0.20f, 1.0f},
        {0.90f, 0.40f, 0.30f, 1.0f},
        {0.65f, 0.35f, 0.90f, 1.0f},
        {0.35f, 0.80f, 0.90f, 1.0f},
        {0.85f, 0.50f, 0.75f, 1.0f}
    }};

    const int index =
        std::max(n - 1, 0) %
        static_cast<int>(colors.size());

    return colors[
        static_cast<std::size_t>(index)
    ];
}


glm::vec4 AtomRenderer::subshellColor(int l)
{
    static const std::array<glm::vec4, 4> colors =
    {{
        {0.25f, 0.55f, 0.95f, 1.0f},
        {0.25f, 0.85f, 0.55f, 1.0f},
        {0.95f, 0.60f, 0.20f, 1.0f},
        {0.70f, 0.35f, 0.90f, 1.0f}
    }};

    const int index =
        std::max(l, 0) %
        static_cast<int>(colors.size());

    return colors[
        static_cast<std::size_t>(index)
    ];
}


bool AtomRenderer::supportsRenderMode(
    AtomicRenderMode mode
) const noexcept
{
    switch (mode)
    {
        case AtomicRenderMode::AtomicSphere:
        case AtomicRenderMode::Shells:
        case AtomicRenderMode::Subshells:
        case AtomicRenderMode::Orbitals:
        case AtomicRenderMode::ProbabilityCloud:
        case AtomicRenderMode::TotalDensity:
            return true;
    }

    return false;
}


void AtomRenderer::setRenderMode(
    AtomicRenderMode mode
)
{
    if (supportsRenderMode(mode))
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
    const int value =
        static_cast<int>(mode);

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
    const AtomicRenderMode previousMode =
        settings.mode;

    const AtomicRadiusMode previousRadius =
        settings.radiusMode;

    settings = value;

    if (!supportsRenderMode(settings.mode))
        settings.mode = previousMode;

    const int radiusMode =
        static_cast<int>(
            settings.radiusMode
        );

    if (radiusMode < 0 || radiusMode > 5)
        settings.radiusMode = previousRadius;

    settings.nuclearScale =
        std::isfinite(settings.nuclearScale)
        ? std::max(settings.nuclearScale, 0.0f)
        : 1.0f;

    settings.surfaceOpacity =
        std::isfinite(settings.surfaceOpacity)
        ? std::clamp(
            settings.surfaceOpacity,
            0.0f,
            1.0f
        )
        : 0.30f;

    settings.cloudOpacity =
        std::isfinite(settings.cloudOpacity)
        ? std::clamp(
            settings.cloudOpacity,
            0.0f,
            1.0f
        )
        : 0.13f;

    settings.pointSize =
        std::isfinite(settings.pointSize)
        ? std::clamp(
            settings.pointSize,
            1.0f,
            32.0f
        )
        : 2.0f;
}


const AtomicRenderSettings&
AtomRenderer::getSettings() const
{
    return settings;
}


void AtomRenderer::destroyMesh(
    Mesh& mesh
) noexcept
{
    if (mesh.ebo)
        glDeleteBuffers(1, &mesh.ebo);

    if (mesh.vbo)
        glDeleteBuffers(1, &mesh.vbo);

    if (mesh.vao)
        glDeleteVertexArrays(1, &mesh.vao);

    mesh = Mesh{};
}


void AtomRenderer::cleanup() noexcept
{
    for (auto& entry : resources)
    {
        destroyMesh(
            entry.second.mesh
        );
    }

    resources.clear();

    for (auto& entry : speciesData)
    {
        destroyMesh(
            entry.second.electronMarkers
        );

        destroyMesh(
            entry.second.vacancyMarkers
        );
    }

    speciesData.clear();

    destroyMesh(unitSphere);

    if (program)
    {
        glDeleteProgram(program);

        program = 0;
    }

    locations = ShaderLocations{};

    geometry.clear();
}