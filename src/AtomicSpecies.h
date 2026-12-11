#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>


namespace AtomicNotation
{
    inline constexpr std::string_view orbitalTypes =
        "spdfghiklmnoqrtuvwxyz";

    inline int angularQuantumNumber(char type) noexcept
    {
        const auto position = orbitalTypes.find(type);

        return position == std::string_view::npos
            ? -1
            : static_cast<int>(position);
    }

    inline bool validAngularQuantumNumber(int l) noexcept
    {
        return l >= 0 &&
            static_cast<std::size_t>(l) < orbitalTypes.size();
    }

    inline std::string subshellLabel(int n, int l)
    {
        if (n <= 0 || l >= n ||
            !validAngularQuantumNumber(l))
        {
            return {};
        }

        return std::to_string(n) +
            orbitalTypes[static_cast<std::size_t>(l)];
    }
}


using AtomicVector = std::array<float, 3>;

using AtomicRotation = std::array<
    std::array<float, 3>,
    3
>;

using AtomicTriangle = std::array<
    unsigned int,
    3
>;


inline constexpr AtomicRotation AtomicIdentityRotation =
{{
    {{1.0f, 0.0f, 0.0f}},
    {{0.0f, 1.0f, 0.0f}},
    {{0.0f, 0.0f, 1.0f}}
}};


struct AtomicRadii
{
    double mean = 0.0;
    double rms = 0.0;

    double r90 = 0.0;
    double r95 = 0.0;
    double r99 = 0.0;
};


struct AtomicOrbital
{
    int n = 0;
    int l = 0;
    int index = 0;

    std::string type;

    int electrons = 0;

    double scale = 1.0;

    AtomicRotation rotation =
        AtomicIdentityRotation;

    AtomicRadii radii;

    int surface_id = 0;
    int cloud_id = 0;
    int markers_id = 0;

    bool validQuantumNumbers() const noexcept
    {
        return n > 0 &&
            l < n &&
            AtomicNotation::validAngularQuantumNumber(l) &&
            index >= 0 &&
            index < 2 * l + 1;
    }

    bool isOccupied() const noexcept
    {
        return electrons > 0;
    }

    bool isEmpty() const noexcept
    {
        return electrons == 0;
    }

    bool isPaired() const noexcept
    {
        return electrons == 2;
    }

    bool isUnpaired() const noexcept
    {
        return electrons == 1;
    }

    int vacancyCount() const noexcept
    {
        return 2 - electrons;
    }
};


struct AtomicSubshell
{
    int n = 0;
    int l = 0;

    std::string type;

    int electrons = 0;

    AtomicRadii radii;

    std::vector<std::size_t> orbital_indices;

    bool validQuantumNumbers() const noexcept
    {
        return n > 0 &&
            l < n &&
            AtomicNotation::validAngularQuantumNumber(l);
    }

    int orbitalCount() const noexcept
    {
        return static_cast<int>(
            orbital_indices.size()
        );
    }

    int capacity() const noexcept
    {
        return 2 * orbitalCount();
    }

    int vacancyCount() const noexcept
    {
        return capacity() - electrons;
    }

    std::string label() const
    {
        return type;
    }
};


struct AtomicShell
{
    int n = 0;

    int electrons = 0;

    AtomicRadii radii;

    std::vector<std::size_t> subshell_indices;

    int subshellCount() const noexcept
    {
        return static_cast<int>(
            subshell_indices.size()
        );
    }
};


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

    AtomicRotation rotation =
        AtomicIdentityRotation;

    bool use_phase = false;

    std::string coordinate_system;

    std::vector<AtomicAnalyticSurface> surfaces;

    std::vector<AtomicParticleType> particle_types;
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
};


struct AtomicSpecies
{
    int species_id = 0;

    std::string name;
    std::string symbol;

    int protons = 0;
    int neutrons = 0;
    int electrons = 0;

    double nuclear_radius = 0.0;

    std::optional<double> atomic_radius;

    std::optional<double> covalent_radius;

    std::optional<double> vdw_radius;

    std::vector<AtomicShell> shells;

    std::vector<AtomicSubshell> subshells;

    std::vector<AtomicOrbital> orbitals;

    int nuclear_geometry_id = 0;

    std::optional<int> density_geometry_id;

    int atomicNumber() const noexcept
    {
        return protons;
    }

    int massNumber() const noexcept
    {
        return protons + neutrons;
    }

    int charge() const noexcept
    {
        return protons - electrons;
    }

    bool isNeutral() const noexcept
    {
        return charge() == 0;
    }

    bool isCation() const noexcept
    {
        return charge() > 0;
    }

    bool isAnion() const noexcept
    {
        return charge() < 0;
    }

    bool isFullyIonized() const noexcept
    {
        return electrons == 0;
    }

    int shellCount() const noexcept
    {
        return static_cast<int>(
            shells.size()
        );
    }

    int subshellCount() const noexcept
    {
        return static_cast<int>(
            subshells.size()
        );
    }

    int orbitalCount() const noexcept
    {
        return static_cast<int>(
            orbitals.size()
        );
    }

    int occupiedOrbitalCount() const noexcept
    {
        int count = 0;

        for (const auto& orbital : orbitals)
        {
            if (orbital.isOccupied())
                ++count;
        }

        return count;
    }

    int emptyOrbitalCount() const noexcept
    {
        return orbitalCount() -
            occupiedOrbitalCount();
    }

    int unpairedElectronCount() const noexcept
    {
        int count = 0;

        for (const auto& orbital : orbitals)
        {
            if (orbital.isUnpaired())
                ++count;
        }

        return count;
    }

    int vacancyCount() const noexcept
    {
        return 2 * orbitalCount() - electrons;
    }

    int shellOccupation(int n) const noexcept
    {
        const AtomicShell* shell = findShell(n);

        return shell ? shell->electrons : 0;
    }

    const AtomicShell* findShell(
        int n
    ) const noexcept
    {
        for (const auto& shell : shells)
        {
            if (shell.n == n)
                return &shell;
        }

        return nullptr;
    }

    const AtomicSubshell* findSubshell(
        int n,
        int l
    ) const noexcept
    {
        for (const auto& subshell : subshells)
        {
            if (subshell.n == n &&
                subshell.l == l)
            {
                return &subshell;
            }
        }

        return nullptr;
    }

    const AtomicOrbital* findOrbital(
        int n,
        int l,
        int index
    ) const noexcept
    {
        for (const auto& orbital : orbitals)
        {
            if (orbital.n == n &&
                orbital.l == l &&
                orbital.index == index)
            {
                return &orbital;
            }
        }

        return nullptr;
    }

    const AtomicOrbital* getOrbital(
        std::size_t index
    ) const noexcept
    {
        return index < orbitals.size()
            ? &orbitals[index]
            : nullptr;
    }

    const AtomicSubshell* getSubshell(
        std::size_t index
    ) const noexcept
    {
        return index < subshells.size()
            ? &subshells[index]
            : nullptr;
    }

    const AtomicShell* getShell(
        std::size_t index
    ) const noexcept
    {
        return index < shells.size()
            ? &shells[index]
            : nullptr;
    }

    std::string electronicConfiguration() const
    {
        std::string result;

        for (const auto& subshell : subshells)
        {
            if (!result.empty())
                result += ' ';

            result += subshell.type;

            result += std::to_string(
                subshell.electrons
            );
        }

        return result;
    }
};