#include "AtomRenderer.h"

#include <algorithm>
#include <cmath>
#include <utility>

// ============================================================
// POINT EXTENT
//
// Calculates the maximum radial distance of a set
// of geometry vertices from its local origin.
// ============================================================

float AtomRenderer::getPointExtent(
    const AtomicGeometryResource& resource,
    std::size_t pointCount
) noexcept
{
    const std::size_t count =
        std::min(
            pointCount,
            resource.vertices.size()
        );

    float extent = 0.0f;

    for (
        std::size_t i = 0;
        i < count;
        ++i
    )
    {
        const glm::vec3 position =
            OrbitalGeometry::toVector(
                resource.vertices[i]
            );

        if (!finiteVector(position))
            continue;

        const float distance =
            positiveValue(
                glm::length(
                    glm::dvec3(position)
                )
            );

        extent = std::max(
            extent,
            distance
        );
    }

    return extent;
}

// ============================================================
// RESOURCE EXTENT
//
// Determines the local geometric extent according
// to the primitive associated with each resource.
// ============================================================

float AtomRenderer::getResourceExtent(
    const AtomicGeometryResource& resource,
    unsigned int depth
) const noexcept
{
    if (depth >= MAX_REFERENCE_DEPTH)
        return 0.0f;

    switch (resource.primitive)
    {
        // ====================================================
        // EXPLICIT GEOMETRY
        // ====================================================

        case AtomicGeometryPrimitive::Triangles:

        case AtomicGeometryPrimitive::Points:

        case AtomicGeometryPrimitive::SphereInstances:
        {
            return getPointExtent(
                resource,
                resource.vertices.size()
            );
        }

        // ====================================================
        // ANALYTIC SPHERE
        // ====================================================

        case AtomicGeometryPrimitive::AnalyticSphere:
        {
            return positiveValue(
                resource.parameters.radius.value_or(
                    0.0
                )
            );
        }

        // ====================================================
        // ANALYTIC SPHERES
        // ====================================================

        case AtomicGeometryPrimitive::AnalyticSpheres:
        {
            float extent = 0.0f;

            for (
                const auto& surface :
                resource.parameters.surfaces
            )
            {
                extent = std::max(
                    extent,
                    positiveValue(
                        surface.radius
                    )
                );
            }

            return extent;
        }

        // ====================================================
        // GEOMETRY REFERENCE
        // ====================================================

        case AtomicGeometryPrimitive::GeometryReference:
        {
            if (!resource.parameters.geometry_id)
                return 0.0f;

            const auto* reference =
                geometry.find(
                    *resource.parameters.geometry_id
                );

            if (
                !reference ||
                reference->geometry_id ==
                    resource.geometry_id
            )
            {
                return 0.0f;
            }

            const double scale =
                resource.parameters.scale;

            if (
                !std::isfinite(scale) ||
                scale <= 0.0
            )
            {
                return 0.0f;
            }

            const float referenceExtent =
                getResourceExtent(
                    *reference,
                    depth + 1
                );

            return positiveValue(
                static_cast<double>(
                    referenceExtent
                ) * scale
            );
        }

        // ====================================================
        // RADIAL HARMONIC FIELD
        // ====================================================

        case AtomicGeometryPrimitive::RadialHarmonics:
        {
            const auto* fields =
                resource.getFields();

            if (!fields)
                return 0.0f;

            return positiveValue(
                fields->extent
            );
        }
    }

    return 0.0f;
}

// ============================================================
// PREPARE SPECIES GEOMETRIC EXTENTS
//
// Precomputes the extents of orbital surfaces,
// probability clouds and electronic density fields.
//
// These values are shared by every scene instance
// belonging to the same atomic species.
// ============================================================

void AtomRenderer::prepareExtents(
    SpeciesGeometry& data
) const
{
    data.orbitalExtents.clear();

    data.densityExtent = 0.0f;

    if (!data.species)
        return;

    data.orbitalExtents.reserve(
        data.orbitals.size()
    );

    // ========================================================
    // ELECTRONIC DENSITY FIELD EXTENT
    // ========================================================

    const auto* fieldResource =
        geometry.getFieldResource(
            *data.species
        );

    if (fieldResource)
    {
        data.densityExtent =
            getResourceExtent(
                *fieldResource
            );
    }

    // ========================================================
    // ORBITAL GEOMETRIC EXTENTS
    // ========================================================

    for (const auto& orbital : data.orbitals)
    {
        OrbitalExtent extent;

        const double scale =
            static_cast<double>(
                orbital.scale
            );

        // Preserve the correspondence between
        // orbital descriptors and their extents.

        if (
            !std::isfinite(scale) ||
            scale <= 0.0
        )
        {
            data.orbitalExtents.push_back(
                std::move(extent)
            );

            continue;
        }

        // ====================================================
        // ORBITAL SURFACE EXTENT
        // ====================================================

        if (orbital.surface)
        {
            const float localExtent =
                getResourceExtent(
                    *orbital.surface
                );

            extent.surface =
                positiveValue(
                    static_cast<double>(
                        localExtent
                    ) * scale
                );
        }

        // ====================================================
        // PROBABILITY CLOUD EXTENT
        //
        // The prefix stores the running maximum
        // radius of the original cloud samples.
        //
        // This allows the visible extent to be
        // retrieved without scanning every point
        // when sampleFraction changes.
        // ====================================================

        if (
            orbital.cloud &&
            orbital.occupied()
        )
        {
            const std::size_t count =
                std::min(
                    orbital.cloudPointCount(),
                    orbital.cloud->vertices.size()
                );

            extent.cloudPrefix.reserve(
                count
            );

            float maximumRadius = 0.0f;

            for (
                std::size_t i = 0;
                i < count;
                ++i
            )
            {
                const glm::vec3 position =
                    OrbitalGeometry::toVector(
                        orbital.cloud->vertices[i]
                    );

                if (finiteVector(position))
                {
                    const double distance =
                        glm::length(
                            glm::dvec3(position)
                        ) * scale;

                    maximumRadius =
                        std::max(
                            maximumRadius,
                            positiveValue(distance)
                        );
                }

                extent.cloudPrefix.push_back(
                    maximumRadius
                );
            }
        }

        // ====================================================
        // REGISTER ORBITAL EXTENT
        // ====================================================

        data.orbitalExtents.push_back(
            std::move(extent)
        );
    }
}

// ============================================================
// ACTIVE ELECTRONIC EXTENT
//
// Returns the geometric extent associated with
// the currently active electronic representation.
//
// Visibility, opacity and sampling settings are
// considered when determining the extent.
// ============================================================

float AtomRenderer::getElectronicExtent(
    const SpeciesGeometry& data
) const
{
    if (!data.species)
        return 0.0f;

    const auto& species =
        *data.species;

    float extent = 0.0f;

    switch (settings.mode)
    {
        // ====================================================
        // 1. ATOMIC SPHERE
        // ====================================================

        case AtomicRenderMode::AtomicSphere:
        {
            const float opacity =
                sanitize(
                    settings.sphere.opacity,
                    1.0f,
                    0.0f,
                    1.0f
                );

            if (opacity <= MINIMUM_OPACITY)
                return 0.0f;

            return positiveValue(
                AtomicSphereRenderer1::getRadius(
                    species,
                    settings.sphere.radius
                )
            );
        }

        // ====================================================
        // 2. ATOMIC ORBITALS
        // ====================================================

        case AtomicRenderMode::AtomicOrbitals:
        {
            const std::size_t count =
                std::min(
                    data.orbitals.size(),
                    data.orbitalExtents.size()
                );

            for (
                std::size_t i = 0;
                i < count;
                ++i
            )
            {
                const auto& orbital =
                    data.orbitals[i];

                const auto& orbitalExtent =
                    data.orbitalExtents[i];

                // Ignore hidden orbitals.

                if (
                    !AtomicOrbitalsRenderer2::isVisible(
                        orbital,
                        settings.orbitals
                    )
                )
                {
                    continue;
                }

                // Ignore fully transparent orbitals.

                const float opacity =
                    AtomicOrbitalsRenderer2::getOpacity(
                        orbital,
                        settings.orbitals
                    );

                if (opacity <= MINIMUM_OPACITY)
                    continue;

                // Include the visible orbital surface.

                extent = std::max(
                    extent,
                    orbitalExtent.surface
                );
            }

            break;
        }

        // ====================================================
        // 3. PROBABILITY CLOUD
        // ====================================================

        case AtomicRenderMode::ProbabilityCloud:
        {
            if (
                getCloudOpacity() <=
                MINIMUM_OPACITY
            )
            {
                return 0.0f;
            }

            // Energy skin requires prepared
            // electronic density samples.

            if (
                settings.probabilityCloud.skin ==
                    AtomicProbabilityCloudSkin::Energy &&
                failedCloudSpecies.find(
                    species.species_id
                ) != failedCloudSpecies.end()
            )
            {
                return 0.0f;
            }

            const std::size_t orbitalCount =
                std::min(
                    data.orbitals.size(),
                    data.orbitalExtents.size()
                );

            for (
                std::size_t i = 0;
                i < orbitalCount;
                ++i
            )
            {
                const auto& orbital =
                    data.orbitals[i];

                const auto& prefix =
                    data.orbitalExtents[i].cloudPrefix;

                if (prefix.empty())
                    continue;

                // The specialized renderer determines
                // the actual visible sample count.

                const std::size_t visibleCount =
                    AtomicProbabilityCloudRenderer3::
                        getPointCount(
                            orbital,
                            settings.probabilityCloud
                        );

                const std::size_t count =
                    std::min(
                        visibleCount,
                        prefix.size()
                    );

                if (count == 0)
                    continue;

                // Retrieve the maximum radius
                // of the visible sample prefix.

                extent = std::max(
                    extent,
                    prefix[count - 1]
                );
            }

            break;
        }

        // ====================================================
        // 4. TOTAL ELECTRONIC DENSITY
        // ====================================================

        case AtomicRenderMode::TotalDensity:
        {
            if (
                getDensityOpacity() <=
                MINIMUM_OPACITY
            )
            {
                return 0.0f;
            }

            // Verify that the atomic species contains
            // a compatible electronic density field.

            if (
                !AtomicTotalDensityRenderer4::supports(
                    species,
                    geometry
                )
            )
            {
                return 0.0f;
            }

            // Ignore fields whose preparation failed
            // for the current visualization quality.

            const auto failed =
                failedDensitySpecies.find(
                    species.species_id
                );

            if (
                failed != failedDensitySpecies.end() &&
                failed->second ==
                    settings.totalDensity.quality
            )
            {
                return 0.0f;
            }

            // Use the catalog extent before GPU
            // preparation and the renderer extent
            // once the field has been prepared.

            float fieldExtent =
                data.densityExtent;

            if (
                densityRenderer.isPrepared(
                    species.species_id,
                    settings.totalDensity.quality
                )
            )
            {
                fieldExtent =
                    densityRenderer.getExtent(
                        species.species_id
                    );
            }

            // Conservative spherical bound of the
            // cubic scalar field domain.

            return positiveValue(
                std::sqrt(3.0) *
                static_cast<double>(
                    fieldExtent
                )
            );
        }
    }

    return extent;
}

// ============================================================
// COMPLETE ATOMIC GEOMETRIC EXTENT
//
// Combines the nuclear and electronic representations.
//
// The returned radius is a graphical bounding radius,
// not an intrinsic physical atomic radius.
//
// Spatial unit: angstrom.
// ============================================================

float AtomRenderer::getRadius(
    int speciesId
) const
{
    const auto iterator =
        speciesData.find(
            speciesId
        );

    if (iterator == speciesData.end())
        return 0.0f;

    const auto& data =
        iterator->second;

    if (!data.species)
        return 0.0f;

    // ========================================================
    // NUCLEAR EXTENT
    // ========================================================

    float nuclearExtent = 0.0f;

    if (
        settings.nucleus.visible &&
        sanitize(
            settings.nucleus.opacity,
            1.0f,
            0.0f,
            1.0f
        ) > MINIMUM_OPACITY
    )
    {
        nuclearExtent =
            positiveValue(
                AtomicNucleusRenderer::getExtent(
                    *data.species,
                    geometry,
                    settings.nucleus
                )
            );
    }

    // ========================================================
    // ELECTRONIC EXTENT
    // ========================================================

    const float electronicExtent =
        positiveValue(
            getElectronicExtent(data)
        );

    // ========================================================
    // COMBINED GRAPHICAL BOUND
    // ========================================================

    return std::max(
        nuclearExtent,
        electronicExtent
    );
}