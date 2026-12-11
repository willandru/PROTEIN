
#include "AtomicProbabilityCloudRenderer4.h"

#include <algorithm>

std::size_t AtomicProbabilityCloudRenderer4::getPointCount(
    const std::vector<Orbital>& orbitals
) noexcept
{
    std::size_t result = 0;

    for (const auto& orbital : orbitals)
    {
        result += orbital.cloudPointCount();
    }

    return result;
}

void AtomicProbabilityCloudRenderer4::render(
    const std::vector<Orbital>& orbitals,
    const glm::vec3& center,
    const std::unordered_map<int, AtomicMesh>& resources,
    const AtomicShader& shader,
    const Parameters& parameters
) const noexcept
{
    if (!shader.isValid())
        return;

    shader.bind();

    AtomicShader::Parameters draw;

    draw.color = parameters.color;
    draw.opacity = parameters.opacity;
    draw.pointSize = parameters.pointSize;

    draw.pointMode = true;
    draw.lighting = false;
    draw.usePhase = false;
    draw.contourMode = false;

    for (const auto& orbital : orbitals)
    {
        if (!orbital.occupied() || !orbital.cloud)
            continue;

        const auto iterator =
            resources.find(
                orbital.cloud->geometry_id
            );

        if (iterator == resources.end())
            continue;

        const AtomicMesh& mesh = iterator->second;

        if (!mesh.isPointCloud())
            continue;

        const std::size_t pointCount =
            std::min(
                orbital.cloudPointCount(),
                mesh.getDrawCount()
            );

        if (pointCount == 0)
            continue;

        draw.model = orbital.modelMatrix(center);

        shader.apply(draw);

        mesh.drawPoints(pointCount);
    }
}
