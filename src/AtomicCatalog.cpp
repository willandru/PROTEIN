#include "AtomicCatalog.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <unordered_set>

namespace
{
    const char* geometryTypeName(
        AtomicGeometryType type
    ) noexcept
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

            case AtomicGeometryType::AtomicFields:
                return "atomic_fields";
        }

        return "unknown";
    }

    const char* primitiveName(
        AtomicGeometryPrimitive primitive
    ) noexcept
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

            case AtomicGeometryPrimitive::RadialHarmonics:
                return "radial_harmonics";
        }

        return "unknown";
    }

    template<typename Counter>
    std::size_t countFieldData(
        const std::vector<AtomicGeometryResource>& resources,
        Counter counter
    ) noexcept
    {
        std::size_t count = 0;

        for (const auto& resource : resources)
        {
            const auto* fields = resource.getFields();

            if (fields)
                count += counter(*fields);
        }

        return count;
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

const AtomicFieldParameters* AtomicCatalog::findFieldsBySpeciesId(
    int speciesId
) const noexcept
{
    const auto* atom = findById(speciesId);

    if (!atom)
        return nullptr;

    const auto* resource =
        findGeometryById(atom->fields_geometry_id);

    if (!resource ||
        resource->type != AtomicGeometryType::AtomicFields)
    {
        return nullptr;
    }

    return resource->getFields();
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

std::size_t AtomicCatalog::getFieldCount() const noexcept
{
    return countFieldData(
        geometryResources,
        [](const AtomicFieldParameters&)
        {
            return std::size_t{1};
        }
    );
}

std::size_t AtomicCatalog::getDensityTermCount() const noexcept
{
    return countFieldData(
        geometryResources,
        [](const AtomicFieldParameters& fields)
        {
            return fields.densityTermCount();
        }
    );
}

std::size_t AtomicCatalog::getPotentialTermCount() const noexcept
{
    return countFieldData(
        geometryResources,
        [](const AtomicFieldParameters& fields)
        {
            return fields.potentialTermCount();
        }
    );
}

std::size_t AtomicCatalog::getReferenceSampleCount() const noexcept
{
    return countFieldData(
        geometryResources,
        [](const AtomicFieldParameters& fields)
        {
            return fields.referenceSampleCount();
        }
    );
}

std::size_t AtomicCatalog::getStoredSampleCount() const noexcept
{
    return countFieldData(
        geometryResources,
        [](const AtomicFieldParameters& fields)
        {
            return fields.storedSampleCount();
        }
    );
}

std::size_t AtomicCatalog::getStoredScalarCount() const noexcept
{
    return countFieldData(
        geometryResources,
        [](const AtomicFieldParameters& fields)
        {
            return fields.storedScalarCount();
        }
    );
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
    std::size_t occupiedShells = 0;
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
        occupiedShells += atom.occupiedShellCount();
        subshells += atom.subshellCount();
        orbitals += atom.orbitalCount();

        occupiedOrbitals += atom.occupiedOrbitalCount();
        emptyOrbitals += atom.emptyOrbitalCount();

        unpairedElectrons += atom.unpairedElectronCount();
        vacancies += atom.vacancyCount();
    }

    std::map<std::string, std::size_t> geometryTypes;
    std::map<std::string, std::size_t> geometryPrimitives;

    std::size_t sphericalFields = 0;
    std::size_t anisotropicFields = 0;

    double maximumNormalizedError = 0.0;

    for (const auto& resource : geometryResources)
    {
        ++geometryTypes[geometryTypeName(resource.type)];
        ++geometryPrimitives[primitiveName(resource.primitive)];

        const auto* fields = resource.getFields();

        if (!fields)
            continue;

        if (fields->spherical)
            ++sphericalFields;
        else
            ++anisotropicFields;

        for (const auto& term : fields->density_terms)
        {
            maximumNormalizedError = std::max(
                maximumNormalizedError,
                term.maximum_normalized_error
            );
        }

        for (const auto& term : fields->electronic_potential_terms)
        {
            maximumNormalizedError = std::max(
                maximumNormalizedError,
                term.maximum_normalized_error
            );
        }
    }

    const auto referenceSamples = getReferenceSampleCount();
    const auto storedSamples = getStoredSampleCount();

    const double profileReduction =
        referenceSamples > 0
        ? 100.0 * (
            1.0 -
            static_cast<double>(storedSamples) /
            static_cast<double>(referenceSamples)
        )
        : 0.0;

    std::ostringstream output;

    output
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
        << "Occupied shells:      " << occupiedShells << '\n'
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
        output << entry.first << ": " << entry.second << '\n';

    output << "\nGRAPHICS PRIMITIVES\n";

    for (const auto& entry : geometryPrimitives)
        output << entry.first << ": " << entry.second << '\n';

    output
        << "\nCOMPACT SCALAR FIELDS\n"
        << "Field resources:      " << getFieldCount() << '\n'
        << "Spherical fields:     " << sphericalFields << '\n'
        << "Anisotropic fields:   " << anisotropicFields << '\n'
        << "Density profiles:     " << getDensityTermCount() << '\n'
        << "Potential profiles:   " << getPotentialTermCount() << '\n'
        << "Reference samples:    " << referenceSamples << '\n'
        << "Stored samples:       " << storedSamples << '\n'
        << "Stored scalars:       " << getStoredScalarCount() << '\n'
        << std::fixed << std::setprecision(2)
        << "Profile reduction:    " << profileReduction << "%\n"
        << "Tolerance utilization: "
        << 100.0 * maximumNormalizedError << "%\n"
        << "\nValidation: "
        << (isEmpty() ? "NOT LOADED" : "PASSED") << '\n'
        << "================================================\n\n";

    std::cout << output.str();
}