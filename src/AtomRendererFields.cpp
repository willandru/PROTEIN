#include "AtomRenderer.h"

#include <iostream>
#include <stdexcept>
#include <utility>

// ============================================================
// PROBABILITY CLOUD DENSITY PREPARATION
//
// Evaluates total electronic density at the original
// orbital sample positions.
//
// This operation is exclusively for visualization.
// No electronic dynamics or energy calculations.
// ============================================================

bool AtomRenderer::prepareCloudDensity(
    const SpeciesGeometry& data
) const
{
    if (!data.species)
        return false;

    const auto& species =
        *data.species;

    const int speciesId =
        species.species_id;

    // ========================================================
    // CHECK EXISTING GPU RESOURCES
    // ========================================================

    if (cloudRenderer.supportsEnergy(speciesId))
        return true;

    if (
        failedCloudSpecies.find(speciesId) !=
        failedCloudSpecies.end()
    )
    {
        return false;
    }

    try
    {
        // ====================================================
        // ELECTRONIC FIELD RESOURCE
        // ====================================================

        const auto* resource =
            geometry.getFieldResource(
                species
            );

        if (!resource)
        {
            throw std::runtime_error(
                "Missing electronic field resource"
            );
        }

        const auto* fields =
            resource->getFields();

        if (!fields)
        {
            throw std::runtime_error(
                "Missing electronic density field"
            );
        }

        // ====================================================
        // SPECIES DENSITY SAMPLES
        // ====================================================

        AtomicProbabilityCloudRenderer3::SpeciesDensity
            density;

        density.orbitals.reserve(
            data.orbitals.size()
        );

        float maximumDensity = 0.0f;

        // ====================================================
        // OCCUPIED ORBITALS
        // ====================================================

        for (const auto& orbital : data.orbitals)
        {
            if (!orbital.occupied())
                continue;

            if (!orbital.cloud)
            {
                throw std::runtime_error(
                    "Missing orbital cloud"
                );
            }

            // ================================================
            // ORBITAL IDENTITY
            // ================================================

            AtomicProbabilityCloudRenderer3::DensitySamples
                samples;

            samples.identity.n =
                orbital.n;

            samples.identity.l =
                orbital.l;

            samples.identity.index =
                orbital.index;

            // ================================================
            // SAMPLE COUNT
            // ================================================

            const std::size_t count =
                orbital.cloudPointCount();

            if (count > orbital.cloud->vertices.size())
            {
                throw std::runtime_error(
                    "Invalid orbital cloud sample count"
                );
            }

            samples.values.reserve(
                count
            );

            // ================================================
            // ORBITAL TRANSFORMATION
            // ================================================

            const glm::dmat3 orientation(
                orbital.orientation
            );

            const double scale =
                static_cast<double>(
                    orbital.scale
                );

            if (
                !std::isfinite(scale) ||
                scale <= 0.0
            )
            {
                throw std::runtime_error(
                    "Invalid orbital scale"
                );
            }

            // ================================================
            // ELECTRONIC DENSITY SAMPLING
            // ================================================

            for (
                std::size_t i = 0;
                i < count;
                ++i
            )
            {
                const auto& vertex =
                    orbital.cloud->vertices[i];

                const glm::dvec3 localPosition(
                    OrbitalGeometry::toVector(
                        vertex
                    )
                );

                // Transform the normalized orbital
                // sample into atomic coordinates.
                //
                // Spatial unit: angstrom.

                const glm::dvec3 atomicPosition =
                    orientation *
                    (localPosition * scale);

                if (
                    !std::isfinite(atomicPosition.x) ||
                    !std::isfinite(atomicPosition.y) ||
                    !std::isfinite(atomicPosition.z)
                )
                {
                    throw std::runtime_error(
                        "Invalid orbital sample position"
                    );
                }

                // Evaluate total electronic density
                // at the transformed sample position.

                const double value =
                    AtomicTotalDensityRenderer4::
                        evaluateDensity(
                            *fields,
                            atomicPosition
                        );

                if (
                    !std::isfinite(value) ||
                    value >
                        std::numeric_limits<float>::max()
                )
                {
                    throw std::runtime_error(
                        "Invalid electronic density sample"
                    );
                }

                // Clamp negative numerical artifacts
                // for graphical representation.

                const float sample =
                    static_cast<float>(
                        std::max(
                            value,
                            0.0
                        )
                    );

                samples.values.push_back(
                    sample
                );

                maximumDensity =
                    std::max(
                        maximumDensity,
                        sample
                    );
            }

            // ================================================
            // REGISTER ORBITAL DENSITY SAMPLES
            // ================================================

            density.orbitals.push_back(
                std::move(samples)
            );
        }

        // ====================================================
        // VALIDATE PREPARED DENSITY
        // ====================================================

        if (
            density.orbitals.empty() ||
            maximumDensity <= 0.0f
        )
        {
            throw std::runtime_error(
                "Empty electronic density samples"
            );
        }

        density.maximumDensity =
            maximumDensity;

        // ====================================================
        // UPLOAD DENSITY SAMPLES TO GPU
        // ====================================================

        if (
            !cloudRenderer.prepareDensity(
                species,
                data.orbitals,
                density
            )
        )
        {
            throw std::runtime_error(
                "Cannot upload cloud density samples"
            );
        }

        // ====================================================
        // SUCCESS
        // ====================================================

        failedCloudSpecies.erase(
            speciesId
        );

        std::cout
            << "Cloud density prepared: "
            << species.symbol
            << '\n';

        return true;
    }
    catch (const std::exception& error)
    {
        failedCloudSpecies.insert(
            speciesId
        );

        std::cerr
            << "Cloud density preparation failed for "
            << species.symbol
            << ": "
            << error.what()
            << '\n';

        return false;
    }
}

// ============================================================
// TOTAL ELECTRONIC DENSITY PREPARATION
//
// Prepares the volumetric representation of the stored
// electronic density field.
//
// Resources are prepared only when required by the
// active visualization mode.
// ============================================================

bool AtomRenderer::prepareTotalDensity(
    const SpeciesGeometry& data
) const
{
    if (!data.species)
        return false;

    const auto& species =
        *data.species;

    const int speciesId =
        species.species_id;

    const auto quality =
        settings.totalDensity.quality;

    // ========================================================
    // SPECIES COMPATIBILITY
    // ========================================================

    if (
        !AtomicTotalDensityRenderer4::supports(
            species,
            geometry
        )
    )
    {
        return false;
    }

    // ========================================================
    // CHECK EXISTING GPU RESOURCES
    // ========================================================

    if (
        densityRenderer.isPrepared(
            speciesId,
            quality
        )
    )
    {
        return true;
    }

    // ========================================================
    // CHECK PREVIOUS PREPARATION FAILURE
    // ========================================================

    const auto failed =
        failedDensitySpecies.find(
            speciesId
        );

    if (
        failed != failedDensitySpecies.end() &&
        failed->second == quality
    )
    {
        return false;
    }

    try
    {
        // ====================================================
        // PREPARE VOLUMETRIC FIELD
        // ====================================================

        if (
            !densityRenderer.prepare(
                species,
                geometry,
                quality
            )
        )
        {
            throw std::runtime_error(
                "Cannot prepare volumetric density field"
            );
        }

        // ====================================================
        // CLEAR PREVIOUS FAILURE STATE
        // ====================================================

        failedDensitySpecies.erase(
            speciesId
        );

        // ====================================================
        // PREPARATION REPORT
        // ====================================================

        std::cout
            << "Total density prepared: "
            << species.symbol
            << " | Resolution: "
            << AtomicTotalDensitySettings::
                getResolution(quality)
            << '\n';

        return true;
    }
    catch (const std::exception& error)
    {
        failedDensitySpecies.insert_or_assign(
            speciesId,
            quality
        );

        std::cerr
            << "Total density preparation failed for "
            << species.symbol
            << ": "
            << error.what()
            << '\n';

        return false;
    }
}

// ============================================================
// ACTIVE FIELD RESOURCE PREPARATION
//
// Identifies which scalar field resources are required
// by the current visualization configuration.
//
// Each atomic species is processed at most once per
// rendering frame, regardless of its instance count.
// ============================================================

void AtomRenderer::prepareActiveResources(
    const std::vector<VisibleAtom>& visible
) const
{
    if (visible.empty())
        return;

    // ========================================================
    // PROBABILITY CLOUD REQUIREMENTS
    // ========================================================

    const bool requiresCloudDensity =
        settings.mode ==
            AtomicRenderMode::ProbabilityCloud &&
        settings.probabilityCloud.skin ==
            AtomicProbabilityCloudSkin::Energy &&
        getCloudOpacity() > MINIMUM_OPACITY;

    // ========================================================
    // TOTAL DENSITY REQUIREMENTS
    // ========================================================

    const bool requiresTotalDensity =
        settings.mode ==
            AtomicRenderMode::TotalDensity &&
        getDensityOpacity() > MINIMUM_OPACITY;

    // ========================================================
    // NO SCALAR FIELD REQUIRED
    // ========================================================

    if (
        !requiresCloudDensity &&
        !requiresTotalDensity
    )
    {
        return;
    }

    // ========================================================
    // SPECIES DEDUPLICATION
    // ========================================================

    std::unordered_set<int> processedSpecies;

    processedSpecies.reserve(
        std::min(
            visible.size(),
            speciesData.size()
        )
    );

    // ========================================================
    // PROCESS ACTIVE ATOMIC SPECIES
    // ========================================================

    for (const auto& atom : visible)
    {
        if (
            !atom.data ||
            !atom.data->species
        )
        {
            continue;
        }

        const auto& data =
            *atom.data;

        const auto& species =
            *data.species;

        const int speciesId =
            species.species_id;

        // Each species shares its prepared field
        // resources across all scene instances.

        if (
            !processedSpecies.insert(
                speciesId
            ).second
        )
        {
            continue;
        }

        // Fully ionized species have no electronic
        // density to prepare.

        if (species.electrons <= 0)
            continue;

        // ====================================================
        // PROBABILITY CLOUD
        // ====================================================

        if (requiresCloudDensity)
        {
            const std::size_t pointCount =
                AtomicProbabilityCloudRenderer3::
                    getPointCount(
                        data.orbitals,
                        settings.probabilityCloud
                    );

            if (pointCount > 0)
            {
                prepareCloudDensity(
                    data
                );
            }
        }

        // ====================================================
        // TOTAL ELECTRONIC DENSITY
        // ====================================================

        if (requiresTotalDensity)
        {
            prepareTotalDensity(
                data
            );
        }
    }
}