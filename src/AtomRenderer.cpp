#include "AtomRenderer.h"

#include <iostream>
#include <stdexcept>
#include <utility>

// ============================================================
// DESTRUCTION
// ============================================================

AtomRenderer::~AtomRenderer()
{
    clear();
}

// ============================================================
// INITIALIZATION
// ============================================================

bool AtomRenderer::initialize(
    const AtomicCatalog& catalog,
    const std::string& fontPath
)
{
    clear();

    try
    {
        // ====================================================
        // ATOMIC GEOMETRY
        // ====================================================

        if (!geometry.initialize(catalog))
        {
            throw std::runtime_error(
                "Invalid atomic geometry catalog"
            );
        }

        // ====================================================
        // SHARED UNIT SPHERE
        // ====================================================

        unitSphere =
            AtomicMesh::createUnitSphere();

        if (
            !unitSphere.isValid() ||
            !unitSphere.isTriangleMesh()
        )
        {
            throw std::runtime_error(
                "Cannot create shared unit sphere"
            );
        }

        // ====================================================
        // ELECTRONIC RENDERERS
        // ====================================================

        if (!sphereRenderer.initialize(fontPath))
        {
            throw std::runtime_error(
                "Cannot initialize Atomic Sphere"
            );
        }

        if (!orbitalsRenderer.initialize())
        {
            throw std::runtime_error(
                "Cannot initialize Atomic Orbitals"
            );
        }

        if (!cloudRenderer.initialize())
        {
            throw std::runtime_error(
                "Cannot initialize Probability Cloud"
            );
        }

        if (!densityRenderer.initialize())
        {
            throw std::runtime_error(
                "Cannot initialize Total Density"
            );
        }

        // ====================================================
        // NUCLEAR RENDERER
        // ====================================================

        if (!nucleusRenderer.initialize())
        {
            throw std::runtime_error(
                "Cannot initialize Atomic Nucleus"
            );
        }

        // ====================================================
        // SELECTION INDICATOR
        // ====================================================

        if (!initializeSelection())
        {
            throw std::runtime_error(
                "Cannot initialize selection shader"
            );
        }

        // ====================================================
        // SHARED RESOURCES
        // ====================================================

        uploadResources(catalog);

        prepareSpecies(catalog);

        initialized = true;

        // ====================================================
        // INITIALIZATION REPORT
        // ====================================================

        std::cout
            << "Atomic renderer initialized\n"
            << "Electronic renderers: 4\n"
            << "Nuclear renderers: 1\n"
            << "Species: "
            << speciesData.size() << '\n'
            << "Uploaded geometry meshes: "
            << resources.size() << '\n'
            << "Scalar fields: lazy preparation\n";

        return true;
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "Atomic renderer initialization failed: "
            << error.what()
            << '\n';

        clear();

        return false;
    }
    catch (...)
    {
        std::cerr
            << "Unknown atomic renderer initialization error\n";

        clear();

        return false;
    }
}

// ============================================================
// VALIDITY
// ============================================================

bool AtomRenderer::isValid() const noexcept
{
    return
        initialized &&
        unitSphere.isValid() &&
        sphereRenderer.isValid() &&
        orbitalsRenderer.isValid() &&
        cloudRenderer.isValid() &&
        densityRenderer.isValid() &&
        nucleusRenderer.isValid() &&
        selectionShader.isValid();
}

// ============================================================
// SHARED GPU RESOURCES
// ============================================================

void AtomRenderer::uploadResources(
    const AtomicCatalog& catalog
)
{
    resources.reserve(
        catalog.getGeometryCount()
    );

    std::unordered_set<int> requiredResources;

    // ========================================================
    // IDENTIFY REQUIRED GEOMETRIES
    // ========================================================

    for (const auto& species : catalog.getSpecies())
    {
        const auto orbitals =
            geometry.generate(species);

        for (const auto& orbital : orbitals)
        {
            // Orbital surfaces.

            if (
                orbital.surface &&
                orbital.surface->primitive ==
                    AtomicGeometryPrimitive::Triangles
            )
            {
                requiredResources.insert(
                    orbital.surface->geometry_id
                );
            }

            // Probability cloud samples.

            if (
                orbital.occupied() &&
                orbital.cloud &&
                orbital.cloud->primitive ==
                    AtomicGeometryPrimitive::Points
            )
            {
                requiredResources.insert(
                    orbital.cloud->geometry_id
                );
            }
        }
    }

    // ========================================================
    // UPLOAD REQUIRED RESOURCES
    // ========================================================

    for (
        const auto& resource :
        catalog.getGeometryResources()
    )
    {
        if (
            requiredResources.find(
                resource.geometry_id
            ) == requiredResources.end()
        )
        {
            continue;
        }

        auto mesh =
            AtomicMesh::createResource(
                resource
            );

        if (!mesh.isValid())
        {
            throw std::runtime_error(
                "Invalid geometry mesh: " +
                std::to_string(
                    resource.geometry_id
                )
            );
        }

        const auto inserted =
            resources.emplace(
                resource.geometry_id,
                std::move(mesh)
            );

        if (!inserted.second)
        {
            throw std::runtime_error(
                "Duplicated geometry resource: " +
                std::to_string(
                    resource.geometry_id
                )
            );
        }
    }

    // ========================================================
    // VERIFY RESOURCE COMPLETENESS
    // ========================================================

    for (const int geometryId : requiredResources)
    {
        if (
            resources.find(geometryId) ==
            resources.end()
        )
        {
            throw std::runtime_error(
                "Missing geometry resource: " +
                std::to_string(geometryId)
            );
        }
    }
}

// ============================================================
// ATOMIC SPECIES PREPARATION
// ============================================================

void AtomRenderer::prepareSpecies(
    const AtomicCatalog& catalog
)
{
    speciesData.reserve(
        catalog.getSpeciesCount()
    );

    for (const auto& species : catalog.getSpecies())
    {
        // ====================================================
        // REGISTER SPECIES
        // ====================================================

        const auto inserted =
            speciesData.try_emplace(
                species.species_id
            );

        if (!inserted.second)
        {
            throw std::runtime_error(
                "Duplicated atomic species: " +
                std::to_string(
                    species.species_id
                )
            );
        }

        auto& data =
            inserted.first->second;

        data.species = &species;

        // ====================================================
        // GENERATE ORBITAL DESCRIPTORS
        // ====================================================

        data.orbitals =
            geometry.generate(species);

        // ====================================================
        // VALIDATE ELECTRONIC OCCUPATION
        // ====================================================

        int electronCount = 0;

        for (const auto& orbital : data.orbitals)
        {
            if (
                orbital.electrons < 0 ||
                orbital.electrons > 2
            )
            {
                throw std::runtime_error(
                    "Invalid orbital occupation: " +
                    species.symbol
                );
            }

            electronCount +=
                orbital.electrons;
        }

        if (electronCount != species.electrons)
        {
            throw std::runtime_error(
                "Invalid electronic configuration: " +
                species.symbol
            );
        }

        // ====================================================
        // PREPARE GEOMETRIC EXTENTS
        // ====================================================

        prepareExtents(data);
    }
}

// ============================================================
// RESOURCE CLEANUP
// ============================================================

void AtomRenderer::clear() noexcept
{
    initialized = false;

    // ========================================================
    // FIELD PREPARATION CACHE
    // ========================================================

    failedCloudSpecies.clear();

    failedDensitySpecies.clear();

    // ========================================================
    // ELECTRONIC RENDERERS
    // ========================================================

    sphereRenderer.clear();

    orbitalsRenderer.clear();

    cloudRenderer.clear();

    densityRenderer.clear();

    // ========================================================
    // NUCLEAR RENDERER
    // ========================================================

    nucleusRenderer.clear();

    // ========================================================
    // SELECTION RESOURCES
    // ========================================================

    selectionShader.clear();

    selectionUniforms =
        SelectionUniforms{};

    // ========================================================
    // PREPARED SPECIES
    // ========================================================

    speciesData.clear();

    // ========================================================
    // SHARED GPU GEOMETRY
    // ========================================================

    resources.clear();

    unitSphere.clear();

    // ========================================================
    // GEOMETRY CATALOG
    // ========================================================

    geometry.clear();
}