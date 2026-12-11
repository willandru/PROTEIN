#include "OrbitalGeometry.h"

#include <stdexcept>


glm::mat4 Orbital::modelMatrix(
    const glm::vec3& center
) const noexcept
{
    return OrbitalGeometry::makeTransform(
        center,
        orientation,
        scale
    );
}


glm::vec3 Orbital::markerPosition(
    std::size_t slot
) const
{
    if (!markers || slot >= markers->vertices.size())
    {
        throw std::out_of_range(
            "Invalid orbital marker slot"
        );
    }

    return orientation *
        OrbitalGeometry::toVector(
            markers->vertices[slot]
        ) * scale;
}


bool OrbitalGeometry::initialize(
    const AtomicCatalog& source
) noexcept
{
    clear();

    if (source.isEmpty())
        return false;

    for (const auto& resource :
         source.getGeometryResources())
    {
        if (
            resource.type ==
                AtomicGeometryType::Sphere &&
            resource.primitive ==
                AtomicGeometryPrimitive::AnalyticSphere
        )
        {
            unitSphere = &resource;
            break;
        }
    }

    if (!unitSphere)
        return false;

    catalog = &source;

    for (const auto& species : source.getSpecies())
    {
        if (!supports(species))
        {
            clear();
            return false;
        }
    }

    return true;
}


void OrbitalGeometry::clear() noexcept
{
    catalog = nullptr;
    unitSphere = nullptr;
}


bool OrbitalGeometry::isEmpty() const noexcept
{
    return catalog == nullptr;
}


std::size_t OrbitalGeometry::getResourceCount()
    const noexcept
{
    return catalog
        ? catalog->getGeometryCount()
        : 0;
}


const AtomicGeometryResource* OrbitalGeometry::find(
    int geometryId
) const noexcept
{
    return catalog
        ? catalog->findGeometryById(geometryId)
        : nullptr;
}


const AtomicGeometryResource*
OrbitalGeometry::getUnitSphere() const noexcept
{
    return unitSphere;
}


bool OrbitalGeometry::supports(
    const AtomicSpecies& species
) const noexcept
{
    if (!catalog)
        return false;

    const auto* nucleus =
        find(species.nuclear_geometry_id);

    if (!nucleus ||
        nucleus->type != AtomicGeometryType::NuclearMarkers)
    {
        return false;
    }

    if (species.density_geometry_id)
    {
        const auto* density =
            find(*species.density_geometry_id);

        if (!density ||
            density->type != AtomicGeometryType::TotalDensity)
        {
            return false;
        }
    }

    for (const auto& orbital : species.orbitals)
    {
        const auto* surface = find(orbital.surface_id);
        const auto* cloud = find(orbital.cloud_id);
        const auto* markers = find(orbital.markers_id);

        if (!surface || !cloud || !markers)
            return false;

        if (
            surface->type !=
                AtomicGeometryType::OrbitalSurface ||
            cloud->type !=
                AtomicGeometryType::OrbitalCloud ||
            markers->type !=
                AtomicGeometryType::OrbitalMarkers
        )
        {
            return false;
        }

        if (markers->vertices.size() != 2)
            return false;
    }

    return true;
}


std::vector<Orbital> OrbitalGeometry::generate(
    const AtomicSpecies& species
) const
{
    if (!supports(species))
    {
        throw std::runtime_error(
            "Missing geometry for species: " +
            species.symbol
        );
    }

    std::vector<Orbital> result;

    result.reserve(species.orbitals.size());

    for (const auto& source : species.orbitals)
    {
        Orbital orbital;

        orbital.n = source.n;
        orbital.l = source.l;
        orbital.index = source.index;
        orbital.electrons = source.electrons;

        orbital.scale =
            static_cast<float>(source.scale);

        orbital.orientation =
            toMatrix(source.rotation);

        orbital.data = &source;

        orbital.surface = find(source.surface_id);
        orbital.cloud = find(source.cloud_id);
        orbital.markers = find(source.markers_id);

        result.push_back(orbital);
    }

    return result;
}


glm::mat3 OrbitalGeometry::toMatrix(
    const AtomicRotation& rotation
) noexcept
{
    glm::mat3 result(1.0f);

    for (int row = 0; row < 3; ++row)
    {
        for (int column = 0; column < 3; ++column)
        {
            result[column][row] =
                rotation[row][column];
        }
    }

    return result;
}


glm::vec3 OrbitalGeometry::toVector(
    const AtomicVector& vector
) noexcept
{
    return glm::vec3(
        vector[0],
        vector[1],
        vector[2]
    );
}


glm::mat4 OrbitalGeometry::makeTransform(
    const glm::vec3& center,
    const glm::mat3& rotation,
    float scale
) noexcept
{
    glm::mat4 result(1.0f);

    for (int column = 0; column < 3; ++column)
    {
        result[column] = glm::vec4(
            rotation[column] * scale,
            0.0f
        );
    }

    result[3] = glm::vec4(center, 1.0f);

    return result;
}