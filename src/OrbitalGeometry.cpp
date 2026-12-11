
#include "OrbitalGeometry.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace
{
    bool validSurface(
        const AtomicGeometryResource* resource
    ) noexcept
    {
        if (
            !resource ||
            resource->type !=
                AtomicGeometryType::OrbitalSurface
        )
        {
            return false;
        }

        return
            resource->primitive ==
                AtomicGeometryPrimitive::Triangles ||
            resource->primitive ==
                AtomicGeometryPrimitive::AnalyticSpheres ||
            resource->primitive ==
                AtomicGeometryPrimitive::AnalyticSphere;
    }

    bool validCloud(
        const AtomicGeometryResource* resource
    ) noexcept
    {
        return
            resource &&
            resource->type ==
                AtomicGeometryType::OrbitalCloud &&
            resource->primitive ==
                AtomicGeometryPrimitive::Points &&
            !resource->vertices.empty();
    }

    bool validMarkers(
        const AtomicGeometryResource* resource
    ) noexcept
    {
        return
            resource &&
            resource->type ==
                AtomicGeometryType::OrbitalMarkers &&
            resource->primitive ==
                AtomicGeometryPrimitive::SphereInstances &&
            resource->vertices.size() == 2;
    }
}

std::size_t Orbital::cloudPointCount() const noexcept
{
    if (!data || !cloud || !occupied())
        return 0;

    return std::min(
        data->cloud_points,
        cloud->vertices.size()
    );
}

std::size_t Orbital::cloudCapacity() const noexcept
{
    return cloud
        ? cloud->vertices.size()
        : 0;
}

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
    if (
        !markers ||
        slot >= markers->vertices.size()
    )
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

const AtomicGeometryResource*
OrbitalGeometry::getNucleus(
    const AtomicSpecies& species
) const noexcept
{
    const auto* resource =
        find(species.nuclear_geometry_id);

    if (
        !resource ||
        resource->type !=
            AtomicGeometryType::NuclearMarkers ||
        resource->primitive !=
            AtomicGeometryPrimitive::SphereInstances
    )
    {
        return nullptr;
    }

    return resource;
}

const AtomicGeometryResource*
OrbitalGeometry::getTotalDensity(
    const AtomicSpecies& species
) const noexcept
{
    if (!species.density_geometry_id)
        return nullptr;

    const auto* resource =
        find(*species.density_geometry_id);

    if (
        !resource ||
        resource->type !=
            AtomicGeometryType::TotalDensity
    )
    {
        return nullptr;
    }

    return resource;
}

const AtomicGeometryResource*
OrbitalGeometry::getFieldResource(
    const AtomicSpecies& species
) const noexcept
{
    const auto* resource =
        find(species.fields_geometry_id);

    if (
        !resource ||
        resource->type !=
            AtomicGeometryType::AtomicFields ||
        resource->primitive !=
            AtomicGeometryPrimitive::RadialHarmonics
    )
    {
        return nullptr;
    }

    return resource;
}

const AtomicFieldParameters*
OrbitalGeometry::getFields(
    const AtomicSpecies& species
) const noexcept
{
    const auto* resource =
        getFieldResource(species);

    return resource
        ? resource->getFields()
        : nullptr;
}

bool OrbitalGeometry::supports(
    const AtomicSpecies& species
) const noexcept
{
    if (!catalog || !unitSphere)
        return false;

    const auto* nucleus =
        getNucleus(species);

    if (!nucleus)
        return false;

    const std::size_t nucleonCount =
        static_cast<std::size_t>(
            species.protons + species.neutrons
        );

    if (
        nucleus->vertices.size() != nucleonCount ||
        nucleus->parameters.particle_types.size() !=
            nucleonCount
    )
    {
        return false;
    }

    if (
        species.density_geometry_id &&
        !getTotalDensity(species)
    )
    {
        return false;
    }

    if (!getFields(species))
        return false;

    for (const auto& orbital : species.orbitals)
    {
        const auto* surface =
            find(orbital.surface_id);

        const auto* cloud =
            find(orbital.cloud_id);

        const auto* markers =
            find(orbital.markers_id);

        if (
            !validSurface(surface) ||
            !validCloud(cloud) ||
            !validMarkers(markers)
        )
        {
            return false;
        }

        if (
            orbital.electrons < 0 ||
            orbital.electrons > 2
        )
        {
            return false;
        }

        if (
            !std::isfinite(orbital.scale) ||
            orbital.scale <= 0.0
        )
        {
            return false;
        }

        if (
            orbital.cloud_points >
            cloud->vertices.size()
        )
        {
            return false;
        }

        if (
            orbital.electrons == 0 &&
            orbital.cloud_points != 0
        )
        {
            return false;
        }

        if (
            orbital.electrons > 0 &&
            orbital.cloud_points == 0
        )
        {
            return false;
        }

        if (cloud->parameters.points_per_electron)
        {
            const std::size_t pointsPerElectron =
                *cloud->parameters.points_per_electron;

            if (
                pointsPerElectron == 0 ||
                pointsPerElectron >
                    cloud->vertices.size()
            )
            {
                return false;
            }

            const auto electrons =
                static_cast<std::size_t>(
                    orbital.electrons
                );

            if (
                electrons >
                cloud->vertices.size() /
                pointsPerElectron
            )
            {
                return false;
            }

            const std::size_t expectedPoints =
                electrons * pointsPerElectron;

            if (orbital.cloud_points != expectedPoints)
                return false;
        }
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
            "Invalid geometry for species: " +
            species.symbol
        );
    }

    std::vector<Orbital> result;

    result.reserve(
        species.orbitals.size()
    );

    for (const auto& source : species.orbitals)
    {
        Orbital orbital;

        orbital.n = source.n;
        orbital.l = source.l;
        orbital.index = source.index;
        orbital.electrons = source.electrons;

        orbital.scale =
            static_cast<float>(
                source.scale
            );

        orbital.orientation =
            toMatrix(source.rotation);

        orbital.data = &source;

        orbital.surface =
            find(source.surface_id);

        orbital.cloud =
            find(source.cloud_id);

        orbital.markers =
            find(source.markers_id);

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

    result[3] = glm::vec4(
        center,
        1.0f
    );

    return result;
}
