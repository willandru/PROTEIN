
#include "AtomicNucleusRenderer.h"

#include <cmath>
#include <limits>

float AtomicNucleusRenderer::getRadius(
    const AtomicSpecies& species,
    float scale
) noexcept
{
    if (
        !std::isfinite(scale) ||
        scale <= 0.0f ||
        !std::isfinite(species.nuclear_radius) ||
        species.nuclear_radius <= 0.0
    )
    {
        return 0.0f;
    }

    const double radius =
        species.nuclear_radius *
        static_cast<double>(scale);

    if (
        !std::isfinite(radius) ||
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

void AtomicNucleusRenderer::render(
    const AtomicSpecies& species,
    const glm::vec3& center,
    const OrbitalGeometry& geometry,
    const AtomicMesh& unitSphere,
    const AtomicShader& shader,
    const Parameters& parameters
) const noexcept
{
    if (
        !shader.isValid() ||
        !unitSphere.isTriangleMesh()
    )
    {
        return;
    }

    const auto* nucleus =
        geometry.getNucleus(species);

    if (!nucleus)
        return;

    const auto& positions =
        nucleus->vertices;

    const auto& particles =
        nucleus->parameters.particle_types;

    if (
        positions.empty() ||
        positions.size() != particles.size()
    )
    {
        return;
    }

    const float nuclearRadius =
        getRadius(
            species,
            parameters.scale
        );

    if (nuclearRadius <= 0.0f)
        return;

    const float nucleonCount =
        static_cast<float>(
            positions.size()
        );

    const float nucleonRadius =
        nuclearRadius /
        std::cbrt(nucleonCount);

    if (nucleonRadius <= 0.0f)
        return;

    shader.bind();

    AtomicShader::Parameters draw;

    draw.opacity = parameters.opacity;
    draw.lighting = parameters.lighting;

    draw.pointMode = false;
    draw.usePhase = false;
    draw.contourMode = false;

    for (std::size_t i = 0;
         i < positions.size();
         ++i)
    {
        const glm::vec3 localPosition =
            OrbitalGeometry::toVector(
                positions[i]
            ) * nuclearRadius;

        const glm::vec3 worldPosition =
            center + localPosition;

        draw.model =
            OrbitalGeometry::makeTransform(
                worldPosition,
                glm::mat3(1.0f),
                nucleonRadius
            );

        switch (particles[i])
        {
            case AtomicParticleType::Proton:
            {
                draw.color =
                    parameters.protonColor;

                break;
            }

            case AtomicParticleType::Neutron:
            {
                draw.color =
                    parameters.neutronColor;

                break;
            }

            default:
                continue;
        }

        shader.apply(draw);

        unitSphere.draw();
    }
}
