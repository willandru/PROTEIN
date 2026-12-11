#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

using AtomicVector = std::array<float, 3>;
using AtomicRotation = std::array<AtomicVector, 3>;
using AtomicTriangle = std::array<unsigned int, 3>;

inline constexpr AtomicRotation AtomicIdentityRotation =
{{
    {{1.0f, 0.0f, 0.0f}},
    {{0.0f, 1.0f, 0.0f}},
    {{0.0f, 0.0f, 1.0f}}
}};

enum class AtomicGeometryType
{
    Sphere,
    NuclearMarkers,
    OrbitalSurface,
    OrbitalCloud,
    OrbitalMarkers,
    TotalDensity
};

enum class AtomicGeometryPrimitive
{
    AnalyticSphere,
    AnalyticSpheres,
    SphereInstances,
    GeometryReference,
    Points,
    Triangles
};

enum class AtomicParticleType
{
    Proton,
    Neutron
};

struct AtomicAnalyticSurface
{
    double radius = 0.0;
    bool outward = true;
    int phase = 0;
};

struct AtomicGeometryParameters
{
    std::optional<int> sphere_id;
    std::optional<int> geometry_id;

    std::optional<double> radius;
    std::optional<double> containment;
    std::optional<double> integration_error;
    std::optional<double> geometric_error;
    std::optional<double> reduction;

    std::optional<std::size_t> original_triangles;
    std::optional<std::size_t> stored_triangles;
    std::optional<int> capacity;

    double scale = 1.0;
    AtomicRotation rotation = AtomicIdentityRotation;

    bool use_phase = false;
    std::string coordinate_system;

    std::vector<AtomicAnalyticSurface> surfaces;
    std::vector<AtomicParticleType> particle_types;
};

struct AtomicGeometryResource
{
    int geometry_id = 0;
    std::string name;

    AtomicGeometryType type = AtomicGeometryType::Sphere;

    AtomicGeometryPrimitive primitive =
        AtomicGeometryPrimitive::AnalyticSphere;

    AtomicGeometryParameters parameters;

    std::vector<AtomicVector> vertices;
    std::vector<AtomicVector> normals;
    std::vector<AtomicTriangle> indices;
    std::vector<int> phase;

    std::size_t vertexCount() const noexcept
    {
        return vertices.size();
    }

    std::size_t triangleCount() const noexcept
    {
        return indices.size();
    }

    bool hasPhase() const noexcept
    {
        return !phase.empty();
    }

    bool isMesh() const noexcept
    {
        return primitive == AtomicGeometryPrimitive::Triangles;
    }

    bool isPointCloud() const noexcept
    {
        return primitive == AtomicGeometryPrimitive::Points;
    }

    bool isAnalytic() const noexcept
    {
        return primitive == AtomicGeometryPrimitive::AnalyticSphere ||
               primitive == AtomicGeometryPrimitive::AnalyticSpheres;
    }
};