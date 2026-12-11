
#include "AtomicMesh.h"

#include <glad/glad.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

namespace
{
    constexpr float PI = 3.14159265358979323846f;

    constexpr int SPHERE_LATITUDES = 24;
    constexpr int SPHERE_LONGITUDES = 48;

    template<typename T>
    GLsizeiptr bufferSize(std::size_t count)
    {
        const auto maximum =
            static_cast<std::size_t>(
                std::numeric_limits<GLsizeiptr>::max()
            );

        if (count > maximum / sizeof(T))
        {
            throw std::overflow_error(
                "Geometry exceeds OpenGL buffer limits"
            );
        }

        return static_cast<GLsizeiptr>(
            count * sizeof(T)
        );
    }

    bool finiteVector(const glm::vec3& vector)
    {
        return
            std::isfinite(vector.x) &&
            std::isfinite(vector.y) &&
            std::isfinite(vector.z);
    }

    void validateGeometry(
        const std::vector<AtomicMesh::Vertex>& vertices,
        const std::vector<std::uint32_t>& indices,
        unsigned int primitive
    )
    {
        const std::size_t drawCount =
            indices.empty()
                ? vertices.size()
                : indices.size();

        if (
            drawCount >
            static_cast<std::size_t>(
                std::numeric_limits<GLsizei>::max()
            )
        )
        {
            throw std::overflow_error(
                "Geometry exceeds OpenGL draw limits"
            );
        }

        if (
            primitive == GL_TRIANGLES &&
            drawCount % 3 != 0
        )
        {
            throw std::invalid_argument(
                "Invalid triangle geometry"
            );
        }

        for (const auto& vertex : vertices)
        {
            if (
                !finiteVector(vertex.position) ||
                !finiteVector(vertex.normal) ||
                !std::isfinite(vertex.phase)
            )
            {
                throw std::invalid_argument(
                    "Geometry contains non-finite values"
                );
            }
        }

        for (const auto index : indices)
        {
            if (index >= vertices.size())
            {
                throw std::out_of_range(
                    "Geometry index exceeds vertex count"
                );
            }
        }
    }
}

AtomicMesh::~AtomicMesh()
{
    clear();
}

AtomicMesh::AtomicMesh(
    AtomicMesh&& other
) noexcept
{
    *this = std::move(other);
}

AtomicMesh& AtomicMesh::operator=(
    AtomicMesh&& other
) noexcept
{
    if (this == &other)
        return *this;

    clear();

    vao = std::exchange(other.vao, 0);
    vbo = std::exchange(other.vbo, 0);
    ebo = std::exchange(other.ebo, 0);

    primitive = std::exchange(
        other.primitive,
        0
    );

    vertexCount = std::exchange(
        other.vertexCount,
        0
    );

    indexCount = std::exchange(
        other.indexCount,
        0
    );

    count = std::exchange(other.count, 0);
    indexed = std::exchange(other.indexed, false);

    return *this;
}

AtomicMesh AtomicMesh::create(
    const std::vector<Vertex>& vertices,
    const std::vector<std::uint32_t>& indices,
    unsigned int primitive
)
{
    AtomicMesh mesh;

    if (vertices.empty())
    {
        if (!indices.empty())
        {
            throw std::invalid_argument(
                "Indexed geometry has no vertices"
            );
        }

        return mesh;
    }

    validateGeometry(
        vertices,
        indices,
        primitive
    );

    const GLsizeiptr vertexBytes =
        bufferSize<Vertex>(vertices.size());

    const GLsizeiptr indexBytes =
        bufferSize<std::uint32_t>(indices.size());

    mesh.primitive = primitive;

    mesh.vertexCount = vertices.size();
    mesh.indexCount = indices.size();

    mesh.indexed = !indices.empty();

    mesh.count = static_cast<int>(
        mesh.indexed
            ? mesh.indexCount
            : mesh.vertexCount
    );

    GLint previousVAO = 0;
    GLint previousVBO = 0;

    glGetIntegerv(
        GL_VERTEX_ARRAY_BINDING,
        &previousVAO
    );

    glGetIntegerv(
        GL_ARRAY_BUFFER_BINDING,
        &previousVBO
    );

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);

    if (mesh.indexed)
        glGenBuffers(1, &mesh.ebo);

    if (
        !mesh.vao ||
        !mesh.vbo ||
        (mesh.indexed && !mesh.ebo)
    )
    {
        throw std::runtime_error(
            "Unable to allocate OpenGL geometry"
        );
    }

    glBindVertexArray(mesh.vao);

    glBindBuffer(
        GL_ARRAY_BUFFER,
        mesh.vbo
    );

    glBufferData(
        GL_ARRAY_BUFFER,
        vertexBytes,
        vertices.data(),
        GL_STATIC_DRAW
    );

    if (mesh.indexed)
    {
        glBindBuffer(
            GL_ELEMENT_ARRAY_BUFFER,
            mesh.ebo
        );

        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            indexBytes,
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

    glBindVertexArray(
        static_cast<unsigned int>(previousVAO)
    );

    glBindBuffer(
        GL_ARRAY_BUFFER,
        static_cast<unsigned int>(previousVBO)
    );

    return mesh;
}

AtomicMesh AtomicMesh::createUnitSphere()
{
    constexpr int latitudeCount = SPHERE_LATITUDES;
    constexpr int longitudeCount = SPHERE_LONGITUDES;

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;

    vertices.reserve(
        2 + (latitudeCount - 1) * longitudeCount
    );

    indices.reserve(
        6 * longitudeCount * (latitudeCount - 1)
    );

    vertices.push_back({
        glm::vec3(0.0f, 1.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        0.0f
    });

    for (int latitude = 1;
         latitude < latitudeCount;
         ++latitude)
    {
        const float theta =
            PI * static_cast<float>(latitude) /
            latitudeCount;

        const float y = std::cos(theta);
        const float radial = std::sin(theta);

        for (int longitude = 0;
             longitude < longitudeCount;
             ++longitude)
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

    for (int longitude = 0;
         longitude < longitudeCount;
         ++longitude)
    {
        const auto current =
            static_cast<std::uint32_t>(
                1 + longitude
            );

        const auto next =
            static_cast<std::uint32_t>(
                1 + (longitude + 1) %
                longitudeCount
            );

        indices.insert(
            indices.end(),
            {0, next, current}
        );
    }

    for (int latitude = 0;
         latitude < latitudeCount - 2;
         ++latitude)
    {
        const int upper =
            1 + latitude * longitudeCount;

        const int lower =
            upper + longitudeCount;

        for (int longitude = 0;
             longitude < longitudeCount;
             ++longitude)
        {
            const int next =
                (longitude + 1) % longitudeCount;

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
        1 + (latitudeCount - 2) * longitudeCount;

    for (int longitude = 0;
         longitude < longitudeCount;
         ++longitude)
    {
        const auto current =
            static_cast<std::uint32_t>(
                finalRing + longitude
            );

        const auto next =
            static_cast<std::uint32_t>(
                finalRing +
                (longitude + 1) % longitudeCount
            );

        indices.insert(
            indices.end(),
            {current, next, bottomIndex}
        );
    }

    return create(
        vertices,
        indices,
        GL_TRIANGLES
    );
}

AtomicMesh AtomicMesh::createResource(
    const AtomicGeometryResource& resource
)
{
    const bool triangles =
        resource.primitive ==
        AtomicGeometryPrimitive::Triangles;

    const bool points =
        resource.primitive ==
        AtomicGeometryPrimitive::Points;

    if (!triangles && !points)
    {
        throw std::invalid_argument(
            "Resource is not a mesh or point cloud"
        );
    }

    const std::size_t size =
        resource.vertices.size();

    if (
        !resource.normals.empty() &&
        resource.normals.size() != size
    )
    {
        throw std::invalid_argument(
            "Invalid geometry normal count"
        );
    }

    if (
        !resource.phase.empty() &&
        resource.phase.size() != size
    )
    {
        throw std::invalid_argument(
            "Invalid geometry phase count"
        );
    }

    if (points && !resource.indices.empty())
    {
        throw std::invalid_argument(
            "Point cloud contains triangle indices"
        );
    }

    std::vector<Vertex> vertices;
    vertices.reserve(size);

    const bool hasNormals =
        !resource.normals.empty();

    const bool hasPhase =
        !resource.phase.empty();

    for (std::size_t i = 0; i < size; ++i)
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

    if (triangles)
    {
        if (
            resource.indices.size() >
            static_cast<std::size_t>(
                std::numeric_limits<GLsizei>::max()
            ) / 3
        )
        {
            throw std::overflow_error(
                "Triangle count exceeds OpenGL limits"
            );
        }

        indices.reserve(
            resource.indices.size() * 3
        );

        for (const auto& triangle : resource.indices)
        {
            indices.push_back(triangle[0]);
            indices.push_back(triangle[1]);
            indices.push_back(triangle[2]);
        }
    }

    return create(
        vertices,
        indices,
        points ? GL_POINTS : GL_TRIANGLES
    );
}

AtomicMesh AtomicMesh::createPoints(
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

    return create(
        vertices,
        {},
        GL_POINTS
    );
}

void AtomicMesh::draw() const noexcept
{
    if (!isValid())
        return;

    glBindVertexArray(vao);

    if (indexed)
    {
        glDrawElements(
            primitive,
            count,
            GL_UNSIGNED_INT,
            nullptr
        );
    }
    else
    {
        glDrawArrays(
            primitive,
            0,
            count
        );
    }
}

void AtomicMesh::drawPoints(
    std::size_t pointCount
) const noexcept
{
    if (
        !isValid() ||
        !isPointCloud() ||
        pointCount == 0
    )
    {
        return;
    }

    const GLsizei drawCount =
        static_cast<GLsizei>(
            std::min(
                pointCount,
                getDrawCount()
            )
        );

    glBindVertexArray(vao);

    if (indexed)
    {
        glDrawElements(
            GL_POINTS,
            drawCount,
            GL_UNSIGNED_INT,
            nullptr
        );
    }
    else
    {
        glDrawArrays(
            GL_POINTS,
            0,
            drawCount
        );
    }
}

void AtomicMesh::clear() noexcept
{
    if (ebo)
        glDeleteBuffers(1, &ebo);

    if (vbo)
        glDeleteBuffers(1, &vbo);

    if (vao)
        glDeleteVertexArrays(1, &vao);

    vao = 0;
    vbo = 0;
    ebo = 0;

    primitive = 0;

    vertexCount = 0;
    indexCount = 0;

    count = 0;
    indexed = false;
}

bool AtomicMesh::isValid() const noexcept
{
    return
        vao != 0 &&
        vbo != 0 &&
        count > 0 &&
        (!indexed || ebo != 0);
}

bool AtomicMesh::isPointCloud() const noexcept
{
    return isValid() && primitive == GL_POINTS;
}

bool AtomicMesh::isTriangleMesh() const noexcept
{
    return isValid() && primitive == GL_TRIANGLES;
}

bool AtomicMesh::isIndexed() const noexcept
{
    return indexed;
}

std::size_t AtomicMesh::getVertexCount() const noexcept
{
    return vertexCount;
}

std::size_t AtomicMesh::getIndexCount() const noexcept
{
    return indexCount;
}

std::size_t AtomicMesh::getDrawCount() const noexcept
{
    return static_cast<std::size_t>(count);
}
