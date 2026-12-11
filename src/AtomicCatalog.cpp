#include "AtomicCatalog.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <map>
#include <unordered_set>

namespace
{
    const char* geometryTypeName(AtomicGeometryType type) noexcept
    {
        switch (type)
        {
            case AtomicGeometryType::Sphere:
                return "sphere";

            case AtomicGeometryType::NuclearMarkers:
                return "nuclear_markers";

            case AtomicGeometryType::OrbitalSurface:
                return "orbital_surface";

            case AtomicGeometryType::OrbitalCloud:
                return "orbital_cloud";

            case AtomicGeometryType::OrbitalMarkers:
                return "orbital_markers";

            case AtomicGeometryType::TotalDensity:
                return "total_density";
        }

        return "unknown";
    }

    const char* primitiveName(AtomicGeometryPrimitive primitive) noexcept
    {
        switch (primitive)
        {
            case AtomicGeometryPrimitive::AnalyticSphere:
                return "analytic_sphere";

            case AtomicGeometryPrimitive::AnalyticSpheres:
                return "analytic_spheres";

            case AtomicGeometryPrimitive::SphereInstances:
                return "sphere_instances";

            case AtomicGeometryPrimitive::GeometryReference:
                return "geometry_reference";

            case AtomicGeometryPrimitive::Points:
                return "points";

            case AtomicGeometryPrimitive::Triangles:
                return "triangles";
        }

        return "unknown";
    }
}

// ============================================================
// Catalog loading
// ============================================================

bool AtomicCatalog::load(const std::string& speciesPath)
{
    const std::filesystem::path path(speciesPath);

    const auto geometryPath =
        path.parent_path() / "atomic_geometry.csv";

    return load(speciesPath, geometryPath.string());
}

bool AtomicCatalog::load(
    const std::string& speciesPath,
    const std::string& geometryPath
)
{
    try
    {
        AtomicCatalog loaded;

        loaded.loadGeometryFile(geometryPath);
        loaded.loadSpeciesFile(speciesPath);

        loaded.validateCatalog();

        species.swap(loaded.species);
        geometryResources.swap(loaded.geometryResources);
        speciesIndex.swap(loaded.speciesIndex);
        geometryIndex.swap(loaded.geometryIndex);

        return true;
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "\nAtomic catalog loading failed\n"
            << "Species file: " << speciesPath << '\n'
            << "Geometry file: " << geometryPath << '\n'
            << "Reason: " << error.what() << '\n';

        return false;
    }
}

// ============================================================
// Catalog queries
// ============================================================

const AtomicSpecies* AtomicCatalog::findById(
    int speciesId
) const noexcept
{
    const auto it = speciesIndex.find(speciesId);

    return it == speciesIndex.end()
        ? nullptr
        : &species[it->second];
}

const AtomicGeometryResource* AtomicCatalog::findGeometryById(
    int geometryId
) const noexcept
{
    const auto it = geometryIndex.find(geometryId);

    return it == geometryIndex.end()
        ? nullptr
        : &geometryResources[it->second];
}

const std::vector<AtomicSpecies>&
AtomicCatalog::getSpecies() const noexcept
{
    return species;
}

const std::vector<AtomicGeometryResource>&
AtomicCatalog::getGeometryResources() const noexcept
{
    return geometryResources;
}

std::size_t AtomicCatalog::getSpeciesCount() const noexcept
{
    return species.size();
}

std::size_t AtomicCatalog::getElementCount() const
{
    std::unordered_set<int> elements;

    for (const auto& atom : species)
        elements.insert(atom.protons);

    return elements.size();
}

std::size_t AtomicCatalog::getGeometryCount() const noexcept
{
    return geometryResources.size();
}

std::size_t AtomicCatalog::getVertexCount() const noexcept
{
    std::size_t count = 0;

    for (const auto& resource : geometryResources)
        count += resource.vertexCount();

    return count;
}

std::size_t AtomicCatalog::getTriangleCount() const noexcept
{
    std::size_t count = 0;

    for (const auto& resource : geometryResources)
        count += resource.triangleCount();

    return count;
}

bool AtomicCatalog::isEmpty() const noexcept
{
    return species.empty();
}

void AtomicCatalog::clear() noexcept
{
    species.clear();
    geometryResources.clear();
    speciesIndex.clear();
    geometryIndex.clear();
}

// ============================================================
// Catalog statistics
// ============================================================

void AtomicCatalog::printSummary() const
{
    std::size_t neutrals = 0;
    std::size_t cations = 0;
    std::size_t anions = 0;
    std::size_t fullyIonized = 0;

    std::size_t protons = 0;
    std::size_t neutrons = 0;
    std::size_t electrons = 0;

    std::size_t shells = 0;
    std::size_t subshells = 0;
    std::size_t orbitals = 0;

    std::size_t occupiedOrbitals = 0;
    std::size_t emptyOrbitals = 0;
    std::size_t unpairedElectrons = 0;
    std::size_t vacancies = 0;

    for (const auto& atom : species)
    {
        if (atom.isNeutral())
            ++neutrals;
        else if (atom.isCation())
            ++cations;
        else
            ++anions;

        if (atom.isFullyIonized())
            ++fullyIonized;

        protons += atom.protons;
        neutrons += atom.neutrons;
        electrons += atom.electrons;

        shells += atom.shellCount();
        subshells += atom.subshellCount();
        orbitals += atom.orbitalCount();

        occupiedOrbitals += atom.occupiedOrbitalCount();
        emptyOrbitals += atom.emptyOrbitalCount();
        unpairedElectrons += atom.unpairedElectronCount();
        vacancies += atom.vacancyCount();
    }

    std::map<std::string, std::size_t> geometryTypes;
    std::map<std::string, std::size_t> geometryPrimitives;

    for (const auto& resource : geometryResources)
    {
        ++geometryTypes[geometryTypeName(resource.type)];
        ++geometryPrimitives[primitiveName(resource.primitive)];
    }

    std::cout
        << "\n"
        << "================================================\n"
        << "            ATOMIC GRAPHICS CATALOG\n"
        << "================================================\n"
        << "Species:              " << getSpeciesCount() << '\n'
        << "Elements:             " << getElementCount() << '\n'
        << "Species columns:      " << SPECIES_COLUMN_COUNT << '\n'
        << "Geometry columns:     " << GEOMETRY_COLUMN_COUNT << '\n'
        << "------------------------------------------------\n"
        << "Neutrals:             " << neutrals << '\n'
        << "Cations:              " << cations << '\n'
        << "Anions:               " << anions << '\n'
        << "Fully ionized:        " << fullyIonized << '\n'
        << "------------------------------------------------\n"
        << "Protons:              " << protons << '\n'
        << "Neutrons:             " << neutrons << '\n'
        << "Electrons:            " << electrons << '\n'
        << "------------------------------------------------\n"
        << "Shells:               " << shells << '\n'
        << "Subshells:            " << subshells << '\n'
        << "Orbitals:             " << orbitals << '\n'
        << "Occupied orbitals:    " << occupiedOrbitals << '\n'
        << "Empty orbitals:       " << emptyOrbitals << '\n'
        << "Unpaired electrons:   " << unpairedElectrons << '\n'
        << "Vacancies:            " << vacancies << '\n'
        << "------------------------------------------------\n"
        << "Geometry resources:   " << getGeometryCount() << '\n'
        << "Stored vertices:      " << getVertexCount() << '\n'
        << "Stored triangles:     " << getTriangleCount() << '\n'
        << "\nGEOMETRY TYPES\n";

    for (const auto& entry : geometryTypes)
        std::cout << entry.first << ": " << entry.second << '\n';

    std::cout << "\nGRAPHICS PRIMITIVES\n";

    for (const auto& entry : geometryPrimitives)
        std::cout << entry.first << ": " << entry.second << '\n';

    std::cout
        << "\nValidation: "
        << (isEmpty() ? "NOT LOADED" : "PASSED") << '\n'
        << "================================================\n\n";
}