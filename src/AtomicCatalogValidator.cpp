#include "AtomicCatalog.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <stdexcept>
#include <tuple>
#include <unordered_set>

namespace
{
    constexpr double ROTATION_TOLERANCE = 1e-5;
    constexpr double NORMAL_TOLERANCE = 1e-4;
    constexpr double MAX_INTEGRATION_ERROR = 0.020001;
    constexpr double MAX_GEOMETRIC_ERROR = 0.035001;

    void require(bool condition, const std::string& message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    bool positive(double value) noexcept
    {
        return std::isfinite(value) && value > 0.0;
    }

    bool positiveOptional(const std::optional<double>& value) noexcept
    {
        return !value || positive(*value);
    }

    bool inRange(double value, double minimum, double maximum) noexcept
    {
        return std::isfinite(value) &&
               value >= minimum &&
               value <= maximum;
    }

    // ========================================================
    // Mathematical validation
    // ========================================================

    void validateRadii(const AtomicRadii& radii)
    {
        require(
            positive(radii.mean) &&
            positive(radii.rms) &&
            positive(radii.r90) &&
            positive(radii.r95) &&
            positive(radii.r99),
            "Invalid electronic radii"
        );

        require(
            radii.r90 <= radii.r95 &&
            radii.r95 <= radii.r99,
            "Invalid probability radius ordering"
        );
    }

    void validateRotation(const AtomicRotation& rotation)
    {
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                double product = 0.0;

                for (int k = 0; k < 3; ++k)
                {
                    product +=
                        static_cast<double>(rotation[k][i]) *
                        rotation[k][j];
                }

                const double expected = i == j ? 1.0 : 0.0;

                require(
                    std::abs(product - expected) < ROTATION_TOLERANCE,
                    "Nonorthogonal rotation"
                );
            }
        }

        const double a = rotation[0][0];
        const double b = rotation[0][1];
        const double c = rotation[0][2];

        const double d = rotation[1][0];
        const double e = rotation[1][1];
        const double f = rotation[1][2];

        const double g = rotation[2][0];
        const double h = rotation[2][1];
        const double i = rotation[2][2];

        const double determinant =
            a * (e * i - f * h) -
            b * (d * i - f * g) +
            c * (d * h - e * g);

        require(
            std::abs(determinant - 1.0) < ROTATION_TOLERANCE,
            "Invalid rotation determinant"
        );
    }

    void validateMembership(
        const std::vector<int>& membership,
        const char* message
    )
    {
        for (int count : membership)
            require(count == 1, message);
    }

    // ========================================================
    // Geometry parameters
    // ========================================================

    void validateGeometryParameters(const AtomicGeometryResource& resource)
    {
        const auto& p = resource.parameters;

        require(positive(p.scale), "Invalid geometry scale");
        require(positiveOptional(p.radius), "Invalid geometry radius");

        if (p.containment)
        {
            require(
                *p.containment > 0.0 && *p.containment < 1.0,
                "Invalid containment probability"
            );
        }

        if (p.integration_error)
        {
            require(
                inRange(*p.integration_error, 0.0, MAX_INTEGRATION_ERROR),
                "Invalid density integration error"
            );
        }

        if (p.geometric_error)
        {
            require(
                inRange(*p.geometric_error, 0.0, MAX_GEOMETRIC_ERROR),
                "Invalid geometric approximation error"
            );
        }

        if (p.reduction)
        {
            require(
                inRange(*p.reduction, 0.0, 1.0),
                "Invalid mesh reduction"
            );
        }

        if (p.stored_triangles)
        {
            require(
                *p.stored_triangles == resource.indices.size(),
                "Stored triangle count mismatch"
            );
        }

        if (p.original_triangles)
        {
            require(
                *p.original_triangles >= resource.indices.size(),
                "Invalid original triangle count"
            );
        }
    }

    void validateGeometryArrays(const AtomicGeometryResource& resource)
    {
        const auto& vertices = resource.vertices;
        const auto& normals = resource.normals;
        const auto& indices = resource.indices;
        const auto& phase = resource.phase;

        if (!normals.empty())
        {
            require(
                normals.size() == vertices.size(),
                "Invalid normal count"
            );

            for (const auto& normal : normals)
            {
                const double x = normal[0];
                const double y = normal[1];
                const double z = normal[2];

                const double length = std::sqrt(x * x + y * y + z * z);

                require(
                    std::abs(length - 1.0) < NORMAL_TOLERANCE,
                    "Nonnormalized geometry normal"
                );
            }
        }

        for (const auto& triangle : indices)
        {
            require(
                triangle[0] < vertices.size() &&
                triangle[1] < vertices.size() &&
                triangle[2] < vertices.size(),
                "Triangle index out of range"
            );

            require(
                triangle[0] != triangle[1] &&
                triangle[1] != triangle[2] &&
                triangle[2] != triangle[0],
                "Degenerate triangle indices"
            );
        }

        require(
            phase.empty() || phase.size() == vertices.size(),
            "Invalid phase count"
        );
    }

    bool hasNoGeometryArrays(const AtomicGeometryResource& resource) noexcept
    {
        return resource.vertices.empty() &&
               resource.normals.empty() &&
               resource.indices.empty() &&
               resource.phase.empty();
    }

    bool hasOnlyVertices(const AtomicGeometryResource& resource) noexcept
    {
        return !resource.vertices.empty() &&
               resource.normals.empty() &&
               resource.indices.empty() &&
               resource.phase.empty();
    }

    // ========================================================
    // Geometry primitive validation
    // ========================================================

    void validateAnalyticSphere(const AtomicGeometryResource& resource)
    {
        require(
            resource.type == AtomicGeometryType::Sphere,
            "Invalid analytic sphere type"
        );

        require(
            resource.parameters.radius.has_value(),
            "Missing analytic sphere radius"
        );

        require(
            hasNoGeometryArrays(resource),
            "Redundant analytic sphere data"
        );
    }

    void validateAnalyticSurfaces(const AtomicGeometryResource& resource)
    {
        const auto& p = resource.parameters;

        require(
            resource.type == AtomicGeometryType::OrbitalSurface ||
            resource.type == AtomicGeometryType::TotalDensity,
            "Invalid analytic surface type"
        );

        require(
            p.sphere_id.has_value(),
            "Missing analytic sphere reference"
        );

        require(!p.surfaces.empty(), "Missing analytic surfaces");

        require(
            hasNoGeometryArrays(resource),
            "Redundant analytic surface data"
        );

        double previousRadius = 0.0;

        for (const auto& surface : p.surfaces)
        {
            require(
                positive(surface.radius),
                "Invalid analytic surface radius"
            );

            require(
                surface.radius > previousRadius,
                "Invalid analytic surface ordering"
            );

            require(
                surface.phase >= -1 && surface.phase <= 1,
                "Invalid analytic surface phase"
            );

            previousRadius = surface.radius;
        }
    }

    void validateSphereInstances(const AtomicGeometryResource& resource)
    {
        const auto& p = resource.parameters;

        require(
            resource.type == AtomicGeometryType::NuclearMarkers ||
            resource.type == AtomicGeometryType::OrbitalMarkers,
            "Invalid sphere instance type"
        );

        require(
            p.sphere_id.has_value(),
            "Missing sphere instance reference"
        );

        require(
            hasOnlyVertices(resource),
            "Invalid sphere instance data"
        );

        if (resource.type == AtomicGeometryType::NuclearMarkers)
        {
            require(
                p.particle_types.size() == resource.vertices.size(),
                "Invalid nuclear particle count"
            );
        }

        if (resource.type == AtomicGeometryType::OrbitalMarkers)
        {
            require(
                p.capacity.has_value() &&
                *p.capacity == 2 &&
                resource.vertices.size() == 2,
                "Invalid orbital marker capacity"
            );
        }
    }

    void validatePointCloud(const AtomicGeometryResource& resource)
    {
        require(
            resource.type == AtomicGeometryType::OrbitalCloud,
            "Invalid point cloud type"
        );

        require(
            hasOnlyVertices(resource),
            "Invalid point cloud data"
        );
    }

    void validateTriangleMesh(const AtomicGeometryResource& resource)
    {
        require(
            resource.type == AtomicGeometryType::OrbitalSurface ||
            resource.type == AtomicGeometryType::TotalDensity,
            "Invalid triangle mesh type"
        );

        require(
            !resource.vertices.empty() &&
            !resource.normals.empty() &&
            !resource.indices.empty(),
            "Incomplete triangle mesh"
        );

        if (resource.type == AtomicGeometryType::OrbitalSurface)
        {
            require(
                resource.phase.size() == resource.vertices.size(),
                "Missing orbital surface phase"
            );
        }
    }

    // ========================================================
    // Atomic identity and composition
    // ========================================================

    void validateAtomicIdentity(const AtomicSpecies& atom)
    {
        require(atom.species_id > 0, "Invalid species ID");

        require(
            !atom.name.empty() && !atom.symbol.empty(),
            "Missing species identity"
        );

        require(
            atom.protons > 0 &&
            atom.neutrons >= 0 &&
            atom.electrons >= 0,
            "Invalid atomic composition"
        );

        require(
            atom.neutrons <=
                std::numeric_limits<int>::max() - atom.protons,
            "Mass number overflow"
        );

        require(
            positive(atom.nuclear_radius),
            "Invalid nuclear radius"
        );

        require(
            positiveOptional(atom.atomic_radius) &&
            positiveOptional(atom.covalent_radius) &&
            positiveOptional(atom.vdw_radius),
            "Invalid atomic radius"
        );

        if (!atom.isNeutral())
        {
            require(
                !atom.covalent_radius && !atom.vdw_radius,
                "Neutral radius assigned to ion"
            );
        }
    }

    // ========================================================
    // Electronic hierarchy validation
    // ========================================================

    void validateSubshells(const AtomicSpecies& atom)
    {
        std::vector<int> membership(atom.orbitals.size(), 0);
        std::set<std::pair<int, int>> identities;

        for (const auto& subshell : atom.subshells)
        {
            require(
                subshell.validQuantumNumbers(),
                "Invalid subshell quantum numbers"
            );

            require(
                subshell.type ==
                    AtomicNotation::subshellLabel(subshell.n, subshell.l),
                "Invalid subshell label"
            );

            require(
                identities.emplace(subshell.n, subshell.l).second,
                "Duplicate subshell identity"
            );

            require(
                subshell.orbital_indices.size() ==
                    static_cast<std::size_t>(2 * subshell.l + 1),
                "Invalid subshell degeneracy"
            );

            // Empty subshells are valid.
            require(
                subshell.electrons >= 0 &&
                subshell.electrons <= subshell.capacity(),
                "Invalid subshell occupation"
            );

            validateRadii(subshell.radii);

            long long occupation = 0;

            for (std::size_t index : subshell.orbital_indices)
            {
                require(
                    index < atom.orbitals.size(),
                    "Invalid orbital membership index"
                );

                const auto& orbital = atom.orbitals[index];

                require(
                    orbital.n == subshell.n &&
                    orbital.l == subshell.l,
                    "Incorrect subshell membership"
                );

                require(
                    membership[index] == 0,
                    "Duplicate orbital membership"
                );

                ++membership[index];
                occupation += orbital.electrons;
            }

            require(
                occupation == subshell.electrons,
                "Subshell electron count mismatch"
            );
        }

        validateMembership(membership, "Invalid orbital membership");
    }

    void validateShells(const AtomicSpecies& atom)
    {
        std::vector<int> membership(atom.subshells.size(), 0);
        std::set<int> identities;

        for (const auto& shell : atom.shells)
        {
            require(shell.n > 0, "Invalid shell quantum number");

            require(
                identities.insert(shell.n).second,
                "Duplicate shell identity"
            );

            require(
                !shell.subshell_indices.empty(),
                "Electronic shell without subshells"
            );

            // Empty electronic shells are valid.
            require(
                shell.electrons >= 0,
                "Invalid shell occupation"
            );

            validateRadii(shell.radii);

            long long occupation = 0;

            for (std::size_t index : shell.subshell_indices)
            {
                require(
                    index < atom.subshells.size(),
                    "Invalid subshell membership index"
                );

                const auto& subshell = atom.subshells[index];

                require(
                    subshell.n == shell.n,
                    "Incorrect shell membership"
                );

                require(
                    membership[index] == 0,
                    "Duplicate subshell membership"
                );

                ++membership[index];
                occupation += subshell.electrons;
            }

            require(
                occupation == shell.electrons,
                "Shell electron count mismatch"
            );
        }

        validateMembership(membership, "Invalid subshell membership");
    }
}

// ============================================================
// Geometry reference validation
// ============================================================

const AtomicGeometryResource& AtomicCatalog::requireGeometry(
    int geometryId,
    AtomicGeometryType expectedType
) const
{
    const auto* resource = findGeometryById(geometryId);

    require(
        resource != nullptr,
        "Missing geometry ID: " + std::to_string(geometryId)
    );

    require(
        resource->type == expectedType,
        "Unexpected geometry type for ID: " +
            std::to_string(geometryId)
    );

    return *resource;
}

// ============================================================
// Geometry resource validation
// ============================================================

void AtomicCatalog::validateGeometry(
    const AtomicGeometryResource& resource
) const
{
    require(resource.geometry_id > 0, "Invalid geometry ID");
    require(!resource.name.empty(), "Missing geometry name");

    validateGeometryParameters(resource);
    validateGeometryArrays(resource);

    const auto& p = resource.parameters;

    if (p.sphere_id)
    {
        require(
            *p.sphere_id < resource.geometry_id,
            "Forward or cyclic sphere reference"
        );

        const auto& sphere = requireGeometry(
            *p.sphere_id, AtomicGeometryType::Sphere
        );

        require(
            sphere.primitive == AtomicGeometryPrimitive::AnalyticSphere,
            "Invalid sphere resource"
        );
    }

    if (p.geometry_id)
    {
        require(
            *p.geometry_id < resource.geometry_id,
            "Forward or cyclic geometry reference"
        );

        require(
            findGeometryById(*p.geometry_id) != nullptr,
            "Missing referenced geometry"
        );
    }

    switch (resource.primitive)
    {
        case AtomicGeometryPrimitive::AnalyticSphere:
        {
            validateAnalyticSphere(resource);
            break;
        }

        case AtomicGeometryPrimitive::AnalyticSpheres:
        {
            validateAnalyticSurfaces(resource);
            break;
        }

        case AtomicGeometryPrimitive::SphereInstances:
        {
            validateSphereInstances(resource);
            break;
        }

        case AtomicGeometryPrimitive::GeometryReference:
        {
            require(
                resource.type == AtomicGeometryType::TotalDensity,
                "Invalid geometry reference type"
            );

            require(
                p.geometry_id.has_value(),
                "Missing geometry reference"
            );

            requireGeometry(
                *p.geometry_id, AtomicGeometryType::OrbitalSurface
            );

            require(
                hasNoGeometryArrays(resource),
                "Redundant referenced geometry data"
            );

            validateRotation(p.rotation);

            break;
        }

        case AtomicGeometryPrimitive::Points:
        {
            validatePointCloud(resource);
            break;
        }

        case AtomicGeometryPrimitive::Triangles:
        {
            validateTriangleMesh(resource);
            break;
        }

        default:
        {
            throw std::runtime_error("Unsupported geometry primitive");
        }
    }
}

// ============================================================
// Atomic species validation
// ============================================================

void AtomicCatalog::validateSpecies(const AtomicSpecies& atom) const
{
    validateAtomicIdentity(atom);

    std::set<std::tuple<int, int, int>> orbitalIdentities;
    long long totalElectrons = 0;

    // Orbital identities, occupations and geometry references.

    for (const auto& orbital : atom.orbitals)
    {
        require(
            orbital.validQuantumNumbers(),
            "Invalid orbital quantum numbers"
        );

        require(!orbital.type.empty(), "Missing orbital type");

        require(
            orbital.electrons >= 0 && orbital.electrons <= 2,
            "Invalid orbital occupation"
        );

        require(
            orbitalIdentities.emplace(
                orbital.n, orbital.l, orbital.index
            ).second,
            "Duplicate orbital identity"
        );

        require(
            positive(orbital.scale),
            "Invalid orbital scale"
        );

        validateRadii(orbital.radii);
        validateRotation(orbital.rotation);

        requireGeometry(
            orbital.surface_id, AtomicGeometryType::OrbitalSurface
        );

        requireGeometry(
            orbital.cloud_id, AtomicGeometryType::OrbitalCloud
        );

        const auto& markers = requireGeometry(
            orbital.markers_id, AtomicGeometryType::OrbitalMarkers
        );

        require(
            markers.vertices.size() == 2,
            "Invalid orbital markers"
        );

        totalElectrons += orbital.electrons;
    }

    require(
        totalElectrons == atom.electrons,
        "Atomic electron count mismatch"
    );

    // Electronic hierarchy.

    validateSubshells(atom);
    validateShells(atom);

    // Nuclear composition.

    const auto& nucleus = requireGeometry(
        atom.nuclear_geometry_id,
        AtomicGeometryType::NuclearMarkers
    );

    const auto& particles = nucleus.parameters.particle_types;

    const auto protonCount = std::count(
        particles.begin(),
        particles.end(),
        AtomicParticleType::Proton
    );

    const auto neutronCount = std::count(
        particles.begin(),
        particles.end(),
        AtomicParticleType::Neutron
    );

    require(
        protonCount == atom.protons,
        "Nuclear proton count mismatch"
    );

    require(
        neutronCount == atom.neutrons,
        "Nuclear neutron count mismatch"
    );

    // Electronic density.
    //
    // Fully ionized species may retain empty orbitals, subshells
    // and shells, but cannot have occupied electronic density.

    if (atom.electrons > 0)
    {
        require(
            atom.atomic_radius.has_value(),
            "Missing electronic radius"
        );

        require(
            atom.density_geometry_id.has_value(),
            "Missing electronic density geometry"
        );

        requireGeometry(
            *atom.density_geometry_id,
            AtomicGeometryType::TotalDensity
        );
    }
    else
    {
        require(
            !atom.atomic_radius && !atom.density_geometry_id,
            "Electronic density assigned to bare nucleus"
        );
    }
}

// ============================================================
// Complete catalog validation
// ============================================================

void AtomicCatalog::validateCatalog() const
{
    require(!species.empty(), "Empty species catalog");

    require(
        !geometryResources.empty(),
        "Empty geometry catalog"
    );

    require(
        speciesIndex.size() == species.size(),
        "Invalid species index"
    );

    require(
        geometryIndex.size() == geometryResources.size(),
        "Invalid geometry index"
    );

    // Validate geometry resources first.

    for (std::size_t i = 0; i < geometryResources.size(); ++i)
    {
        const auto& resource = geometryResources[i];

        try
        {
            const auto it = geometryIndex.find(resource.geometry_id);

            require(
                it != geometryIndex.end() && it->second == i,
                "Incorrect geometry index"
            );

            validateGeometry(resource);
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error(
                "Geometry " +
                std::to_string(resource.geometry_id) +
                " (" + resource.name + "): " +
                error.what()
            );
        }
    }

    // Validate atomic species and unique identities.

    std::set<std::tuple<int, int, int>> speciesIdentities;
    std::unordered_set<std::string> symbols;

    for (std::size_t i = 0; i < species.size(); ++i)
    {
        const auto& atom = species[i];

        try
        {
            const auto it = speciesIndex.find(atom.species_id);

            require(
                it != speciesIndex.end() && it->second == i,
                "Incorrect species index"
            );

            validateSpecies(atom);

            require(
                speciesIdentities.emplace(
                    atom.protons, atom.neutrons, atom.electrons
                ).second,
                "Duplicate atomic composition"
            );

            require(
                symbols.insert(atom.symbol).second,
                "Duplicate atomic symbol"
            );
        }
        catch (const std::exception& error)
        {
            throw std::runtime_error(
                "Species " +
                std::to_string(atom.species_id) +
                " (" + atom.name + "): " +
                error.what()
            );
        }
    }
}