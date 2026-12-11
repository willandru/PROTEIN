
#pragma once

#include "OrbitalGeometry.h"

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

class AtomicMesh
{
public:
    struct Vertex
    {
        glm::vec3 position{0.0f};
        glm::vec3 normal{0.0f};

        float phase = 0.0f;
    };

    AtomicMesh() = default;
    ~AtomicMesh();

    AtomicMesh(const AtomicMesh&) = delete;
    AtomicMesh& operator=(const AtomicMesh&) = delete;

    AtomicMesh(AtomicMesh&& other) noexcept;
    AtomicMesh& operator=(AtomicMesh&& other) noexcept;

    static AtomicMesh create(
        const std::vector<Vertex>& vertices,
        const std::vector<std::uint32_t>& indices,
        unsigned int primitive
    );

    static AtomicMesh createUnitSphere();

    static AtomicMesh createResource(
        const AtomicGeometryResource& resource
    );

    static AtomicMesh createPoints(
        const std::vector<glm::vec3>& points
    );

    void draw() const noexcept;

    void drawPoints(
        std::size_t pointCount
    ) const noexcept;

    void clear() noexcept;

    bool isValid() const noexcept;
    bool isPointCloud() const noexcept;
    bool isTriangleMesh() const noexcept;
    bool isIndexed() const noexcept;

    std::size_t getVertexCount() const noexcept;
    std::size_t getIndexCount() const noexcept;
    std::size_t getDrawCount() const noexcept;

private:
    unsigned int vao = 0;
    unsigned int vbo = 0;
    unsigned int ebo = 0;

    unsigned int primitive = 0;

    std::size_t vertexCount = 0;
    std::size_t indexCount = 0;

    int count = 0;

    bool indexed = false;
};
