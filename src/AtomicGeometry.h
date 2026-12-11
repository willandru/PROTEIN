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
    TotalDensity,
    AtomicFields
};

enum class AtomicGeometryPrimitive
{
    AnalyticSphere,
    AnalyticSpheres,
    SphereInstances,
    GeometryReference,
    Points,
    Triangles,
    RadialHarmonics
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

struct AtomicRadialProfile
{
    int l = 0;
    int m = 0;

    std::vector<double> radius;
    std::vector<double> values;

    std::size_t reference_samples = 0;
    std::size_t stored_samples = 0;

    double maximum_normalized_error = 0.0;
    double maximum_absolute_error = 0.0;

    std::size_t sampleCount() const noexcept
    {
        return radius.size();
    }

    bool empty() const noexcept
    {
        return radius.empty();
    }

    bool isMonopole() const noexcept
    {
        return l == 0 && m == 0;
    }
};

struct AtomicFieldParameters
{
    std::string coordinate_system;
    std::string density_unit;
    std::string potential_unit;

    std::string harmonic_basis;
    std::string interpolation;
    std::string nuclear_model;

    double extent = 0.0;

    bool spherical = false;

    int protons = 0;
    int electrons = 0;
    int net_charge = 0;

    double coulomb_constant = 0.0;

    double relative_tolerance = 0.0;
    double absolute_peak_tolerance = 0.0;

    std::vector<AtomicRadialProfile> density_terms;

    std::vector<AtomicRadialProfile>
        electronic_potential_terms;

    std::size_t densityTermCount() const noexcept
    {
        return density_terms.size();
    }

    std::size_t potentialTermCount() const noexcept
    {
        return electronic_potential_terms.size();
    }

    std::size_t storedSampleCount() const noexcept
    {
        std::size_t count = 0;

        for (const auto& term : density_terms)
            count += term.sampleCount();

        for (const auto& term : electronic_potential_terms)
            count += term.sampleCount();

        return count;
    }

    std::size_t storedScalarCount() const noexcept
    {
        std::size_t count = 0;

        for (const auto& term : density_terms)
        {
            count += term.radius.size();
            count += term.values.size();
        }

        for (const auto& term : electronic_potential_terms)
        {
            count += term.radius.size();
            count += term.values.size();
        }

        return count;
    }

    std::size_t referenceSampleCount() const noexcept
    {
        std::size_t count = 0;

        for (const auto& term : density_terms)
            count += term.reference_samples;

        for (const auto& term : electronic_potential_terms)
            count += term.reference_samples;

        return count;
    }

    bool hasElectronicDensity() const noexcept
    {
        return !density_terms.empty();
    }

    bool hasElectronicPotential() const noexcept
    {
        return !electronic_potential_terms.empty();
    }
};

struct AtomicGeometryParameters
{
    std::optional<int> sphere_id;
    std::optional<int> geometry_id;

    std::optional<double> radius;

    std::optional<double> containment;
    std::optional<double> target_containment;

    std::optional<double> integration_error;
    std::optional<double> geometric_error;
    std::optional<double> reduction;

    std::optional<std::size_t> original_triangles;
    std::optional<std::size_t> stored_triangles;

    std::optional<int> capacity;

    std::optional<std::size_t> points_per_electron;
    std::optional<std::size_t> maximum_points;

    double scale = 1.0;

    AtomicRotation rotation = AtomicIdentityRotation;

    bool use_phase = false;
    bool schematic = false;

    std::string coordinate_system;

    std::vector<AtomicAnalyticSurface> surfaces;

    std::vector<AtomicParticleType> particle_types;

    std::optional<AtomicFieldParameters> fields;
};

struct AtomicGeometryResource
{
    int geometry_id = 0;

    std::string name;

    AtomicGeometryType type =
        AtomicGeometryType::Sphere;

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
        return primitive ==
            AtomicGeometryPrimitive::Triangles;
    }

    bool isPointCloud() const noexcept
    {
        return primitive ==
            AtomicGeometryPrimitive::Points;
    }

    bool isAnalytic() const noexcept
    {
        return primitive ==
                   AtomicGeometryPrimitive::AnalyticSphere ||
               primitive ==
                   AtomicGeometryPrimitive::AnalyticSpheres;
    }

    bool isReference() const noexcept
    {
        return primitive ==
            AtomicGeometryPrimitive::GeometryReference;
    }

    bool isSphereInstances() const noexcept
    {
        return primitive ==
            AtomicGeometryPrimitive::SphereInstances;
    }

    bool isScalarField() const noexcept
    {
        return primitive ==
            AtomicGeometryPrimitive::RadialHarmonics;
    }

    const AtomicFieldParameters* getFields() const noexcept
    {
        return parameters.fields
            ? &(*parameters.fields)
            : nullptr;
    }
};