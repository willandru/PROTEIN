
#include "AtomicSphereRenderer1.h"

#include <cmath>
#include <limits>

namespace
{
    float validRadius(double radius) noexcept
    {
        if (
            !std::isfinite(radius) ||
            radius <= 0.0 ||
            radius >
                static_cast<double>(
                    std::numeric_limits<float>::max()
                )
        )
        {
            return 0.0f;
        }

        return static_cast<float>(radius);
    }
}

bool AtomicSphereRenderer1::supports(
    const AtomicSpecies& species,
    RadiusMode mode
) noexcept
{
    return getRadius(species, mode) > 0.0f;
}

float AtomicSphereRenderer1::getRadius(
    const AtomicSpecies& species,
    RadiusMode mode
) noexcept
{
    switch (mode)
    {
        case RadiusMode::Mean:
        {
            return validRadius(
                species.atomic_radii.mean
            );
        }

        case RadiusMode::Probability90:
        {
            return validRadius(
                species.atomic_radii.r90
            );
        }

        case RadiusMode::Probability95:
        {
            return validRadius(
                species.atomic_radii.r95
            );
        }

        case RadiusMode::Probability99:
        {
            return validRadius(
                species.atomic_radii.r99
            );
        }

        case RadiusMode::Covalent:
        {
            return validRadius(
                species.covalent_radius.value_or(0.0)
            );
        }

        case RadiusMode::VanDerWaals:
        {
            return validRadius(
                species.vdw_radius.value_or(0.0)
            );
        }
    }

    return 0.0f;
}

void AtomicSphereRenderer1::render(
    const AtomicSpecies& species,
    const glm::vec3& center,
    const AtomicMesh& unitSphere,
    const AtomicShader& shader,
    const Parameters& parameters
) const noexcept
{
    if (
        !unitSphere.isValid() ||
        !unitSphere.isTriangleMesh() ||
        !shader.isValid()
    )
    {
        return;
    }

    const float radius =
        getRadius(
            species,
            parameters.radiusMode
        );

    if (radius <= 0.0f)
        return;

    AtomicShader::Parameters drawParameters;

    drawParameters.model =
        OrbitalGeometry::makeTransform(
            center,
            glm::mat3(1.0f),
            radius
        );

    drawParameters.color =
        parameters.color;

    drawParameters.opacity =
        parameters.opacity;

    drawParameters.lighting =
        parameters.lighting;

    drawParameters.pointMode = false;
    drawParameters.usePhase = false;
    drawParameters.reverseNormal = false;
    drawParameters.contourMode = false;

    shader.bind();
    shader.apply(drawParameters);

    unitSphere.draw();
}
