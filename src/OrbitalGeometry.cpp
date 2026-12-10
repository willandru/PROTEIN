#include "OrbitalGeometry.h"

#include <stdexcept>
#include <utility>
#include <limits>
#include <algorithm>

namespace
{
    using Json = nlohmann::json;
}

glm::vec3 OrbitalGeometry::readCoordinate(
    const Json& coordinate
)
{
    if (!coordinate.is_array() || coordinate.size() != 3)
        throw std::runtime_error("Invalid coordinate");

    return glm::vec3(
        coordinate.at(0).get<float>(),
        coordinate.at(1).get<float>(),
        coordinate.at(2).get<float>()
    );
}

std::vector<glm::vec3>
OrbitalGeometry::readCoordinates(
    const Json& coordinates
)
{
    if (!coordinates.is_array())
        throw std::runtime_error("Invalid coordinate array");

    std::vector<glm::vec3> result;

    result.reserve(coordinates.size());

    for (const auto& coordinate : coordinates)
    {
        result.push_back(
            readCoordinate(coordinate)
        );
    }

    return result;
}

GeometryMesh OrbitalGeometry::readMesh(
    const Json& geometry
)
{
    GeometryMesh mesh;

    if (geometry.is_null())
        return mesh;

    mesh.vertices = readCoordinates(
        geometry.at("vertices")
    );

    mesh.normals = readCoordinates(
        geometry.at("normals")
    );

    const auto& triangles = geometry.at("indices");

    mesh.indices.reserve(triangles.size() * 3);

    for (const auto& triangle : triangles)
    {
        if (!triangle.is_array() || triangle.size() != 3)
            throw std::runtime_error("Invalid triangle");

        for (const auto& index : triangle)
        {
            auto value = index.get<long long>();

            if (
                value < 0 ||
                static_cast<unsigned long long>(value) >
                    std::numeric_limits<std::uint32_t>::max() ||
                static_cast<std::size_t>(value) >=
                    mesh.vertices.size()
            )
            {
                throw std::runtime_error("Invalid mesh index");
            }

            mesh.indices.push_back(
                static_cast<std::uint32_t>(value)
            );
        }
    }

    if (geometry.contains("phase"))
    {
        mesh.phase =
            geometry.at("phase").get<std::vector<int>>();
    }

    return mesh;
}

float OrbitalGeometry::readEffectiveCharge(
    const AtomicSpecies& species,
    int n,
    int l
)
{
    for (const auto& subshell : species.subshell_geometry)
    {
        if (
            subshell.at("n").get<int>() == n &&
            subshell.at("l").get<int>() == l
        )
        {
            return subshell.at(
                "effective_charge"
            ).get<float>();
        }
    }

    throw std::runtime_error(
        "Orbital parent subshell not found"
    );
}

std::vector<Orbital> OrbitalGeometry::generate(
    const AtomicSpecies& species
)
{
    std::vector<Orbital> result;

    result.reserve(
        species.orbital_geometry.size()
    );

    for (const auto& data : species.orbital_geometry)
    {
        Orbital orbital;

        orbital.n = data.at("n").get<int>();
        orbital.l = data.at("l").get<int>();

        orbital.index =
            data.at("orbital_index").get<int>();

        orbital.electrons =
            data.at("electrons").get<int>();

        orbital.spinUp =
            data.at("spin_up").get<int>();

        orbital.spinDown =
            data.at("spin_down").get<int>();

        orbital.occupied =
            data.at("occupied").get<bool>();

        orbital.name =
            data.at("name").get<std::string>();

        orbital.effectiveCharge = readEffectiveCharge(
            species,
            orbital.n,
            orbital.l
        );

        orbital.meanRadius =
            data.at("mean_radius").get<float>();

        orbital.radius90 =
            data.at("radius_90").get<float>();

        orbital.radius95 =
            data.at("radius_95").get<float>();

        orbital.radius99 =
            data.at("radius_99").get<float>();

        orbital.radius = orbital.radius95;

        orbital.cloud = readCoordinates(
            data.at("probability_points")
        );

        const auto& markers = data.at("electron_markers");

        orbital.electronPositions.reserve(
            markers.size()
        );

        for (const auto& marker : markers)
        {
            orbital.electronPositions.push_back(
                readCoordinate(marker.at("position"))
            );
        }

        int vacancies = std::clamp(
            2 - orbital.electrons,
            0,
            2
        );

        orbital.vacancyPositions.reserve(vacancies);

        for (int i = 0; i < vacancies; ++i)
        {
            if (orbital.cloud.empty())
                break;

            std::size_t selectedIndex = 0;

            float bestDistance = -1.0f;

            for (
                std::size_t j = 0;
                j < orbital.cloud.size();
                ++j
            )
            {
                const glm::vec3& candidate =
                    orbital.cloud[j];

                float distance =
                    std::numeric_limits<float>::max();

                for (
                    const auto& position :
                    orbital.electronPositions
                )
                {
                    glm::vec3 delta = candidate - position;

                    distance = std::min(
                        distance,
                        glm::dot(delta, delta)
                    );
                }

                for (
                    const auto& position :
                    orbital.vacancyPositions
                )
                {
                    glm::vec3 delta = candidate - position;

                    distance = std::min(
                        distance,
                        glm::dot(delta, delta)
                    );
                }

                if (
                    orbital.electronPositions.empty() &&
                    orbital.vacancyPositions.empty()
                )
                {
                    float radialError =
                        glm::length(candidate) -
                        orbital.meanRadius;

                    distance =
                        1.0f / (
                            1.0f + radialError * radialError
                        );
                }

                if (distance > bestDistance)
                {
                    bestDistance = distance;
                    selectedIndex = j;
                }
            }

            orbital.vacancyPositions.push_back(
                orbital.cloud[selectedIndex]
            );
        }

        const auto& surface = data.at("surface");

        orbital.surface = readMesh(surface);

        orbital.densityThreshold =
            surface.at("density_threshold").get<double>();

        orbital.targetProbability =
            surface.at("target_probability").get<double>();

        orbital.integrationError =
            surface.at("relative_integral_error").get<double>();

        result.push_back(std::move(orbital));
    }

    return result;
}