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

    constexpr double COULOMB_CONSTANT = 14.3996454784255;

    constexpr int MAX_MULTIPOLE_ORDER = 6;

    void require(bool condition, const std::string& message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    bool positive(double value) noexcept
    {
        return std::isfinite(value) && value > 0.0;
    }

    bool positiveOptional(
        const std::optional<double>& value
    ) noexcept
    {
        return !value || positive(*value);
    }

    bool inRange(
        double value,
        double minimum,
        double maximum
    ) noexcept
    {
        return std::isfinite(value) &&
               value >= minimum &&
               value <= maximum;
    }

    bool approximatelyEqual(
        double a,
        double b,
        double tolerance = 1e-9
    ) noexcept
    {
        return std::isfinite(a) &&
               std::isfinite(b) &&
               std::abs(a - b) <= tolerance *
                   std::max({1.0, std::abs(a), std::abs(b)});
    }

    // ========================================================
    // Mathematical validation
    // ========================================================

    void validateRadii(
        const AtomicRadii& radii,
        bool allowEmpty = false
    )
    {
        if (allowEmpty && radii.empty())
            return;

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

        require(
            radii.rms >= radii.mean ||
            approximatelyEqual(radii.rms, radii.mean),
            "RMS radius smaller than mean radius"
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
                    std::abs(product - expected) <
                        ROTATION_TOLERANCE,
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
            std::abs(determinant - 1.0) <
                ROTATION_TOLERANCE,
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
    // Geometry parameters and arrays
    // ========================================================

    bool hasNoGeometryArrays(
        const AtomicGeometryResource& resource
    ) noexcept
    {
        return resource.vertices.empty() &&
               resource.normals.empty() &&
               resource.indices.empty() &&
               resource.phase.empty();
    }

    bool hasOnlyVertices(
        const AtomicGeometryResource& resource
    ) noexcept
    {
        return !resource.vertices.empty() &&
               resource.normals.empty() &&
               resource.indices.empty() &&
               resource.phase.empty();
    }

    void validateGeometryParameters(
        const AtomicGeometryResource& resource
    )
    {
        const auto& p = resource.parameters;

        require(positive(p.scale), "Invalid geometry scale");

        require(
            positiveOptional(p.radius),
            "Invalid geometry radius"
        );

        if (p.containment)
        {
            require(
                *p.containment > 0.0 &&
                *p.containment < 1.0,
                "Invalid containment probability"
            );
        }

        if (p.target_containment)
        {
            require(
                *p.target_containment > 0.0 &&
                *p.target_containment < 1.0,
                "Invalid target containment"
            );
        }

        if (p.integration_error)
        {
            require(
                inRange(
                    *p.integration_error,
                    0.0,
                    MAX_INTEGRATION_ERROR
                ),
                "Invalid density integration error"
            );
        }

        if (p.geometric_error)
        {
            require(
                inRange(
                    *p.geometric_error,
                    0.0,
                    MAX_GEOMETRIC_ERROR
                ),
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

        require(
            p.fields.has_value() == resource.isScalarField(),
            "Invalid scalar field parameter assignment"
        );
    }

    void validateGeometryArrays(
        const AtomicGeometryResource& resource
    )
    {
        for (const auto& vertex : resource.vertices)
        {
            for (float value : vertex)
            {
                require(
                    std::isfinite(value),
                    "Nonfinite geometry vertex"
                );
            }
        }

        if (!resource.normals.empty())
        {
            require(
                resource.normals.size() == resource.vertices.size(),
                "Invalid normal count"
            );

            for (const auto& normal : resource.normals)
            {
                const double x = normal[0];
                const double y = normal[1];
                const double z = normal[2];

                const double length =
                    std::sqrt(x * x + y * y + z * z);

                require(
                    std::abs(length - 1.0) < NORMAL_TOLERANCE,
                    "Nonnormalized geometry normal"
                );
            }
        }

        for (const auto& triangle : resource.indices)
        {
            require(
                triangle[0] < resource.vertices.size() &&
                triangle[1] < resource.vertices.size() &&
                triangle[2] < resource.vertices.size(),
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
            resource.phase.empty() ||
            resource.phase.size() == resource.vertices.size(),
            "Invalid phase count"
        );

        for (int phase : resource.phase)
        {
            require(
                phase >= -1 && phase <= 1,
                "Invalid phase value"
            );
        }
    }

    // ========================================================
    // Analytic and explicit geometry
    // ========================================================

    void validateAnalyticSphere(
        const AtomicGeometryResource& resource
    )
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

    void validateAnalyticSurfaces(
        const AtomicGeometryResource& resource
    )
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

        require(
            !p.surfaces.empty(),
            "Missing analytic surfaces"
        );

        require(
            hasNoGeometryArrays(resource),
            "Redundant analytic surface data"
        );

        double previousRadius = 0.0;

        for (const auto& surface : p.surfaces)
        {
            require(
                positive(surface.radius) &&
                surface.radius > previousRadius,
                "Invalid analytic surface radius"
            );

            if (resource.type == AtomicGeometryType::OrbitalSurface)
            {
                require(
                    surface.phase == -1 || surface.phase == 1,
                    "Invalid orbital surface phase"
                );
            }
            else
            {
                require(
                    surface.phase == 0,
                    "Unexpected total density phase"
                );
            }

            previousRadius = surface.radius;
        }
    }

    void validateSphereInstances(
        const AtomicGeometryResource& resource
    )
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

        require(
            p.schematic,
            "Missing schematic marker designation"
        );

        if (resource.type == AtomicGeometryType::NuclearMarkers)
        {
            require(
                p.coordinate_system == "normalized_rms",
                "Invalid nuclear coordinate system"
            );

            require(
                p.particle_types.size() == resource.vertices.size(),
                "Invalid nuclear particle count"
            );
        }
        else
        {
            require(
                p.coordinate_system == "normalized",
                "Invalid orbital marker coordinate system"
            );

            require(
                p.capacity &&
                *p.capacity == 2 &&
                resource.vertices.size() == 2,
                "Invalid orbital marker capacity"
            );

            require(
                p.particle_types.empty(),
                "Unexpected nuclear particle types"
            );
        }
    }

    void validatePointCloud(
        const AtomicGeometryResource& resource
    )
    {
        const auto& p = resource.parameters;

        require(
            resource.type == AtomicGeometryType::OrbitalCloud,
            "Invalid point cloud type"
        );

        require(
            hasOnlyVertices(resource),
            "Invalid point cloud data"
        );

        require(
            p.coordinate_system == "normalized",
            "Invalid point cloud coordinate system"
        );

        require(
            p.points_per_electron &&
            *p.points_per_electron > 0 &&
            p.maximum_points,
            "Missing point cloud capacity"
        );

        require(
            *p.points_per_electron <=
                std::numeric_limits<std::size_t>::max() / 2,
            "Point cloud capacity overflow"
        );

        require(
            *p.maximum_points == 2 * (*p.points_per_electron),
            "Invalid maximum point count"
        );

        require(
            resource.vertices.size() == *p.maximum_points,
            "Point cloud vertex count mismatch"
        );
    }

    void validateTriangleMesh(
        const AtomicGeometryResource& resource
    )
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
        else
        {
            require(
                resource.phase.empty(),
                "Unexpected total density phase"
            );
        }
    }

    // ========================================================
    // Compact radial profiles
    // ========================================================

    using HarmonicIdentity = std::pair<int, int>;
    using HarmonicSet = std::set<HarmonicIdentity>;

    void validateRadialProfile(
        const AtomicRadialProfile& profile,
        double extent
    )
    {
        require(
            profile.l >= 0 &&
            profile.l <= MAX_MULTIPOLE_ORDER &&
            profile.l % 2 == 0,
            "Invalid harmonic order"
        );

        require(
            profile.m >= -profile.l &&
            profile.m <= profile.l,
            "Invalid harmonic index"
        );

        require(
            profile.radius.size() >= 2 &&
            profile.radius.size() == profile.values.size(),
            "Invalid radial profile dimensions"
        );

        require(
            profile.stored_samples == profile.radius.size(),
            "Stored radial sample count mismatch"
        );

        require(
            profile.reference_samples >= profile.stored_samples,
            "Invalid reference sample count"
        );

        require(
            inRange(
                profile.maximum_normalized_error,
                0.0,
                1.000000001
            ),
            "Radial profile tolerance exceeded"
        );

        require(
            std::isfinite(profile.maximum_absolute_error) &&
            profile.maximum_absolute_error >= 0.0,
            "Invalid radial profile absolute error"
        );

        require(
            profile.radius.front() == 0.0,
            "Radial profile must start at origin"
        );

        require(
            approximatelyEqual(profile.radius.back(), extent),
            "Radial profile extent mismatch"
        );

        for (std::size_t i = 0; i < profile.radius.size(); ++i)
        {
            require(
                std::isfinite(profile.radius[i]) &&
                std::isfinite(profile.values[i]),
                "Nonfinite radial profile sample"
            );

            require(
                profile.radius[i] >= 0.0,
                "Negative radial coordinate"
            );

            if (i > 0)
            {
                require(
                    profile.radius[i] > profile.radius[i - 1],
                    "Nonmonotonic radial coordinates"
                );
            }
        }

        if (profile.l > 0)
        {
            require(
                approximatelyEqual(profile.values.front(), 0.0),
                "Nonzero anisotropic term at origin"
            );
        }
        else
        {
            for (double value : profile.values)
            {
                require(
                    value >= 0.0,
                    "Negative monopole coefficient"
                );
            }
        }
    }

    HarmonicSet validateRadialTerms(
        const std::vector<AtomicRadialProfile>& terms,
        const AtomicFieldParameters& fields
    )
    {
        HarmonicSet identities;

        for (const auto& term : terms)
        {
            validateRadialProfile(term, fields.extent);

            require(
                identities.emplace(term.l, term.m).second,
                "Duplicate radial harmonic"
            );

            if (fields.spherical)
            {
                require(
                    term.isMonopole(),
                    "Anisotropic term in spherical field"
                );
            }
        }

        if (fields.electrons > 0)
        {
            require(
                identities.count({0, 0}) == 1,
                "Missing radial monopole"
            );
        }
        else
        {
            require(
                identities.empty(),
                "Electronic field assigned to bare nucleus"
            );
        }

        return identities;
    }

    void validateScalarFields(
        const AtomicGeometryResource& resource
    )
    {
        require(
            resource.type == AtomicGeometryType::AtomicFields,
            "Invalid scalar field resource type"
        );

        require(
            hasNoGeometryArrays(resource),
            "Unexpected geometry arrays in scalar field"
        );

        const auto* fields = resource.getFields();

        require(
            fields != nullptr,
            "Missing scalar field parameters"
        );

        const auto& f = *fields;

        require(
            f.coordinate_system == "angstrom" &&
            f.density_unit == "electrons/angstrom^3" &&
            f.potential_unit == "volt",
            "Invalid scalar field units"
        );

        require(
            f.harmonic_basis == "real_condon_shortley",
            "Unsupported harmonic basis"
        );

        require(
            f.interpolation == "linear",
            "Unsupported radial interpolation"
        );

        require(
            f.nuclear_model == "point_charge",
            "Unsupported nuclear field model"
        );

        require(
            positive(f.extent),
            "Invalid scalar field extent"
        );

        require(
            f.protons > 0 &&
            f.electrons >= 0,
            "Invalid scalar field composition"
        );

        require(
            f.net_charge == f.protons - f.electrons,
            "Scalar field charge mismatch"
        );

        require(
            approximatelyEqual(
                f.coulomb_constant,
                COULOMB_CONSTANT
            ),
            "Invalid Coulomb conversion constant"
        );

        require(
            positive(f.relative_tolerance) &&
            f.relative_tolerance <= 0.002000001 &&
            positive(f.absolute_peak_tolerance) &&
            f.absolute_peak_tolerance <= 1.000001e-8,
            "Invalid radial compression tolerances"
        );

        if (f.electrons == 0)
        {
            require(
                f.spherical,
                "Anisotropic bare nucleus field"
            );
        }

        const auto densityIdentities = validateRadialTerms(
            f.density_terms,
            f
        );

        const auto potentialIdentities = validateRadialTerms(
            f.electronic_potential_terms,
            f
        );

        require(
            densityIdentities == potentialIdentities,
            "Density and potential harmonic mismatch"
        );
    }

    // ========================================================
    // Atomic identity
    // ========================================================

    void validateAtomicIdentity(const AtomicSpecies& atom)
    {
        require(atom.species_id > 0, "Invalid species ID");

        require(
            !atom.name.empty() &&
            !atom.symbol.empty() &&
            !atom.element_symbol.empty(),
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

        if (atom.electrons > 0)
        {
            validateRadii(atom.atomic_radii);

            require(
                atom.atomic_radius &&
                approximatelyEqual(
                    *atom.atomic_radius,
                    atom.atomic_radii.r95
                ),
                "Invalid compatibility radius"
            );
        }
        else
        {
            require(
                atom.atomic_radii.empty() &&
                !atom.atomic_radius,
                "Electronic radius assigned to bare nucleus"
            );
        }

        if (!atom.isNeutral())
        {
            require(
                !atom.covalent_radius && !atom.vdw_radius,
                "Neutral radius assigned to ion"
            );
        }
    }

    // ========================================================
    // Electronic hierarchy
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
                    AtomicNotation::subshellLabel(
                        subshell.n,
                        subshell.l
                    ),
                "Invalid subshell label"
            );

            require(
                identities.emplace(
                    subshell.n,
                    subshell.l
                ).second,
                "Duplicate subshell identity"
            );

            const int degeneracy = 2 * subshell.l + 1;

            require(
                subshell.orbital_indices.size() ==
                    static_cast<std::size_t>(degeneracy),
                "Invalid subshell degeneracy"
            );

            require(
                subshell.capacity() == 2 * degeneracy,
                "Invalid subshell capacity"
            );

            require(
                subshell.electrons >= 0 &&
                subshell.electrons <= subshell.capacity(),
                "Invalid subshell occupation"
            );

            validateRadii(
                subshell.radii,
                subshell.isEmpty()
            );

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

        validateMembership(
            membership,
            "Invalid orbital membership"
        );
    }

    void validateShells(const AtomicSpecies& atom)
    {
        std::vector<int> subshellMembership(
            atom.subshells.size(), 0
        );

        std::vector<int> orbitalMembership(
            atom.orbitals.size(), 0
        );

        std::set<int> identities;

        int outermost = 0;

        for (const auto& orbital : atom.orbitals)
        {
            if (orbital.isOccupied())
                outermost = std::max(outermost, orbital.n);
        }

        for (const auto& shell : atom.shells)
        {
            require(
                shell.n > 0 && shell.n <= 32767,
                "Invalid shell quantum number"
            );

            require(
                identities.insert(shell.n).second,
                "Duplicate shell identity"
            );

            require(
                !shell.subshell_indices.empty(),
                "Electronic shell without subshells"
            );

            require(
                shell.capacity() == 2 * shell.n * shell.n,
                "Invalid shell capacity"
            );

            require(
                shell.electrons >= 0 &&
                shell.electrons <= shell.capacity(),
                "Invalid shell occupation"
            );

            require(
                shell.outermost_occupied ==
                    (shell.electrons > 0 && shell.n == outermost),
                "Incorrect outermost occupied shell"
            );

            validateRadii(
                shell.radii,
                shell.isEmpty()
            );

            long long occupation = 0;

            std::vector<std::size_t> expectedOrbitals;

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
                    subshellMembership[index] == 0,
                    "Duplicate subshell membership"
                );

                ++subshellMembership[index];

                occupation += subshell.electrons;

                expectedOrbitals.insert(
                    expectedOrbitals.end(),
                    subshell.orbital_indices.begin(),
                    subshell.orbital_indices.end()
                );
            }

            require(
                occupation == shell.electrons,
                "Shell electron count mismatch"
            );

            auto actualOrbitals = shell.orbital_indices;

            std::sort(
                expectedOrbitals.begin(),
                expectedOrbitals.end()
            );

            std::sort(
                actualOrbitals.begin(),
                actualOrbitals.end()
            );

            require(
                actualOrbitals == expectedOrbitals,
                "Incorrect shell orbital references"
            );

            for (std::size_t index : shell.orbital_indices)
            {
                require(
                    index < atom.orbitals.size(),
                    "Invalid shell orbital index"
                );

                require(
                    atom.orbitals[index].n == shell.n,
                    "Incorrect shell orbital membership"
                );

                ++orbitalMembership[index];
            }
        }

        validateMembership(
            subshellMembership,
            "Invalid subshell membership"
        );

        validateMembership(
            orbitalMembership,
            "Invalid shell orbital membership"
        );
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
    require(
        resource.geometry_id > 0,
        "Invalid geometry ID"
    );

    require(
        !resource.name.empty(),
        "Missing geometry name"
    );

    validateGeometryParameters(resource);
    validateGeometryArrays(resource);

    const auto& p = resource.parameters;

    if (resource.type == AtomicGeometryType::OrbitalSurface)
    {
        require(
            p.coordinate_system == "normalized",
            "Invalid orbital surface coordinate system"
        );
    }

    if (resource.type == AtomicGeometryType::TotalDensity)
    {
        require(
            p.coordinate_system == "angstrom",
            "Invalid total density coordinate system"
        );
    }

    if (p.sphere_id)
    {
        require(
            *p.sphere_id < resource.geometry_id,
            "Forward or cyclic sphere reference"
        );

        const auto& sphere = requireGeometry(
            *p.sphere_id,
            AtomicGeometryType::Sphere
        );

        require(
            sphere.primitive ==
                AtomicGeometryPrimitive::AnalyticSphere,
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
                *p.geometry_id,
                AtomicGeometryType::OrbitalSurface
            );

            require(
                hasNoGeometryArrays(resource),
                "Redundant referenced geometry data"
            );

            require(
                !p.use_phase,
                "Unexpected phase in total density reference"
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

        case AtomicGeometryPrimitive::RadialHarmonics:
        {
            validateScalarFields(resource);
            break;
        }

        default:
        {
            throw std::runtime_error(
                "Unsupported geometry primitive"
            );
        }
    }
}

// ============================================================
// Atomic species validation
// ============================================================

void AtomicCatalog::validateSpecies(
    const AtomicSpecies& atom
) const
{
    validateAtomicIdentity(atom);

    std::set<std::tuple<int, int, int>> orbitalIdentities;

    long long totalElectrons = 0;

    for (const auto& orbital : atom.orbitals)
    {
        require(
            orbital.validQuantumNumbers(),
            "Invalid orbital quantum numbers"
        );

        require(
            !orbital.type.empty(),
            "Missing orbital type"
        );

        require(
            orbital.validOccupation(),
            "Invalid orbital occupation"
        );

        require(
            orbitalIdentities.emplace(
                orbital.n,
                orbital.l,
                orbital.index
            ).second,
            "Duplicate orbital identity"
        );

        require(
            positive(orbital.scale),
            "Invalid orbital scale"
        );

        require(
            orbital.radial_nodes ==
                orbital.n - orbital.l - 1 &&
            orbital.angular_nodes == orbital.l,
            "Invalid orbital node count"
        );

        validateRadii(orbital.radii);
        validateRotation(orbital.rotation);

        requireGeometry(
            orbital.surface_id,
            AtomicGeometryType::OrbitalSurface
        );

        const auto& cloud = requireGeometry(
            orbital.cloud_id,
            AtomicGeometryType::OrbitalCloud
        );

        require(
            cloud.parameters.points_per_electron.has_value(),
            "Missing cloud sampling capacity"
        );

        const auto expectedPoints =
            static_cast<std::size_t>(orbital.electrons) *
            (*cloud.parameters.points_per_electron);

        require(
            orbital.cloud_points == expectedPoints &&
            orbital.cloud_points <= cloud.vertices.size(),
            "Orbital cloud occupation mismatch"
        );

        const auto& markers = requireGeometry(
            orbital.markers_id,
            AtomicGeometryType::OrbitalMarkers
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

    validateSubshells(atom);
    validateShells(atom);

    // Nuclear composition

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

    // Total electronic density

    if (atom.electrons > 0)
    {
        require(
            atom.density_geometry_id.has_value(),
            "Missing electronic density geometry"
        );

        const auto& density = requireGeometry(
            *atom.density_geometry_id,
            AtomicGeometryType::TotalDensity
        );

        if (density.isReference())
        {
            require(
                atom.occupiedOrbitalCount() == 1,
                "Invalid single orbital density reference"
            );

            const AtomicOrbital* occupied = nullptr;

            for (const auto& orbital : atom.orbitals)
            {
                if (orbital.isOccupied())
                {
                    occupied = &orbital;
                    break;
                }
            }

            require(
                occupied != nullptr,
                "Missing occupied density orbital"
            );

            const auto& p = density.parameters;

            require(
                p.geometry_id &&
                *p.geometry_id == occupied->surface_id,
                "Density surface reference mismatch"
            );

            require(
                approximatelyEqual(
                    p.scale,
                    occupied->scale
                ),
                "Density reference scale mismatch"
            );

            for (int i = 0; i < 3; ++i)
            {
                for (int j = 0; j < 3; ++j)
                {
                    require(
                        approximatelyEqual(
                            p.rotation[i][j],
                            occupied->rotation[i][j],
                            ROTATION_TOLERANCE
                        ),
                        "Density reference rotation mismatch"
                    );
                }
            }
        }
    }
    else
    {
        require(
            !atom.density_geometry_id,
            "Electronic density assigned to bare nucleus"
        );
    }

    // Compact scalar fields

    const auto& fieldResource = requireGeometry(
        atom.fields_geometry_id,
        AtomicGeometryType::AtomicFields
    );

    const auto* fields = fieldResource.getFields();

    require(
        fields != nullptr,
        "Missing atomic scalar fields"
    );

    require(
        fields->protons == atom.protons &&
        fields->electrons == atom.electrons &&
        fields->net_charge == atom.charge(),
        "Atomic scalar field composition mismatch"
    );
}

// ============================================================
// Complete catalog validation
// ============================================================

void AtomicCatalog::validateCatalog() const
{
    require(
        !species.empty(),
        "Empty species catalog"
    );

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

    // Geometry resources

    for (std::size_t i = 0; i < geometryResources.size(); ++i)
    {
        const auto& resource = geometryResources[i];

        try
        {
            const auto it = geometryIndex.find(
                resource.geometry_id
            );

            require(
                it != geometryIndex.end() &&
                it->second == i,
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

    // Atomic species

    std::set<std::tuple<int, int, int>> speciesIdentities;

    std::unordered_set<std::string> symbols;

    std::unordered_map<int, std::string> elementSymbols;

    for (std::size_t i = 0; i < species.size(); ++i)
    {
        const auto& atom = species[i];

        try
        {
            const auto it = speciesIndex.find(atom.species_id);

            require(
                it != speciesIndex.end() &&
                it->second == i,
                "Incorrect species index"
            );

            validateSpecies(atom);

            require(
                speciesIdentities.emplace(
                    atom.protons,
                    atom.neutrons,
                    atom.electrons
                ).second,
                "Duplicate atomic composition"
            );

            require(
                symbols.insert(atom.symbol).second,
                "Duplicate atomic symbol"
            );

            const auto element = elementSymbols.emplace(
                atom.protons,
                atom.element_symbol
            );

            require(
                element.first->second == atom.element_symbol,
                "Inconsistent element symbol"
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