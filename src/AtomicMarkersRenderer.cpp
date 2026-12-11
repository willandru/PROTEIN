
#include "AtomicMarkersRenderer.h"

#include <stdexcept>

AtomicMarkersRenderer::Geometry
AtomicMarkersRenderer::prepare(
    const std::vector<Orbital>& orbitals
)
{
    Geometry result;

    std::vector<glm::vec3> electronPositions;

    std::vector<glm::vec3>
        occupiedVacancyPositions;

    std::vector<glm::vec3>
        emptyVacancyPositions;

    electronPositions.reserve(
        orbitals.size() * 2
    );

    occupiedVacancyPositions.reserve(
        orbitals.size()
    );

    emptyVacancyPositions.reserve(
        orbitals.size() * 2
    );

    for (const auto& orbital : orbitals)
    {
        if (
            orbital.electrons < 0 ||
            orbital.electrons > 2
        )
        {
            throw std::runtime_error(
                "Invalid orbital marker occupation"
            );
        }

        if (
            !orbital.markers ||
            orbital.markers->vertices.size() != 2
        )
        {
            throw std::runtime_error(
                "Invalid orbital marker geometry"
            );
        }

        for (std::size_t slot = 0;
             slot < 2;
             ++slot)
        {
            const glm::vec3 position =
                orbital.markerPosition(slot);

            const bool occupied =
                slot <
                static_cast<std::size_t>(
                    orbital.electrons
                );

            if (occupied)
            {
                electronPositions.push_back(
                    position
                );
            }
            else if (orbital.occupied())
            {
                occupiedVacancyPositions.push_back(
                    position
                );
            }
            else
            {
                emptyVacancyPositions.push_back(
                    position
                );
            }
        }
    }

    result.electronCount =
        electronPositions.size();

    result.occupiedVacancyCount =
        occupiedVacancyPositions.size();

    result.emptyVacancyCount =
        emptyVacancyPositions.size();

    result.electrons =
        AtomicMesh::createPoints(
            electronPositions
        );

    result.occupiedOrbitalVacancies =
        AtomicMesh::createPoints(
            occupiedVacancyPositions
        );

    result.emptyOrbitalVacancies =
        AtomicMesh::createPoints(
            emptyVacancyPositions
        );

    return result;
}

void AtomicMarkersRenderer::drawMarkers(
    const AtomicMesh& mesh,
    const glm::mat4& transform,
    const glm::vec4& color,
    float pointSize,
    const AtomicShader& shader
) noexcept
{
    if (!mesh.isPointCloud())
        return;

    AtomicShader::Parameters draw;

    draw.model = transform;
    draw.color = color;

    draw.opacity = 1.0f;
    draw.pointSize = pointSize;

    draw.pointMode = true;
    draw.lighting = false;
    draw.usePhase = false;
    draw.contourMode = false;

    shader.apply(draw);

    mesh.draw();
}

void AtomicMarkersRenderer::render(
    const Geometry& geometry,
    const glm::vec3& center,
    const AtomicShader& shader,
    const Parameters& parameters
) const noexcept
{
    if (!shader.isValid())
        return;

    shader.bind();

    const glm::mat4 transform =
        OrbitalGeometry::makeTransform(
            center,
            glm::mat3(1.0f),
            1.0f
        );

    if (parameters.showElectrons)
    {
        drawMarkers(
            geometry.electrons,
            transform,
            parameters.electronColor,
            parameters.electronSize,
            shader
        );
    }

    if (parameters.showVacancies)
    {
        drawMarkers(
            geometry.occupiedOrbitalVacancies,
            transform,
            parameters.vacancyColor,
            parameters.vacancySize,
            shader
        );

        if (parameters.showVacantOrbitals)
        {
            drawMarkers(
                geometry.emptyOrbitalVacancies,
                transform,
                parameters.vacancyColor,
                parameters.vacancySize,
                shader
            );
        }
    }
}
