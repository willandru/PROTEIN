
#include "AtomicOrbitalsRenderer3.h"

#include <cmath>

glm::vec4 AtomicOrbitalsRenderer3::getPhaseColor(
    int phase,
    const glm::vec4& fallback
) noexcept
{
    if (phase > 0)
    {
        return glm::vec4(
            0.18f, 0.42f, 0.95f, fallback.a
        );
    }

    if (phase < 0)
    {
        return glm::vec4(
            0.95f, 0.22f, 0.20f, fallback.a
        );
    }

    return fallback;
}

void AtomicOrbitalsRenderer3::render(
    const std::vector<Orbital>& orbitals,
    const glm::vec3& center,
    const AtomicMesh& unitSphere,
    const std::unordered_map<int, AtomicMesh>& resources,
    const AtomicShader& shader,
    const Parameters& parameters
) const noexcept
{
    if (!shader.isValid())
        return;

    shader.bind();

    for (const auto& orbital : orbitals)
    {
        if (!orbital.surface)
            continue;

        const bool occupied = orbital.occupied();

        if (
            !occupied &&
            !parameters.showVacantOrbitals
        )
        {
            continue;
        }

        const glm::vec4 baseColor =
            occupied
                ? parameters.color
                : parameters.vacantColor;

        const bool showPhase =
            occupied && parameters.usePhase;

        AtomicShader::Parameters draw;

        draw.model = orbital.modelMatrix(center);

        draw.color = baseColor;

        draw.opacity =
            occupied
                ? parameters.opacity
                : parameters.vacantOpacity;

        draw.lighting = parameters.lighting;
        draw.usePhase = showPhase;

        draw.pointMode = false;
        draw.contourMode = false;

        const auto& surface = *orbital.surface;

        switch (surface.primitive)
        {
            case AtomicGeometryPrimitive::Triangles:
            {
                const auto iterator =
                    resources.find(surface.geometry_id);

                if (
                    iterator == resources.end() ||
                    !iterator->second.isTriangleMesh()
                )
                {
                    break;
                }

                shader.apply(draw);
                iterator->second.draw();

                break;
            }

            case AtomicGeometryPrimitive::AnalyticSphere:
            {
                const double radius =
                    surface.parameters.radius.value_or(0.0);

                if (
                    !unitSphere.isTriangleMesh() ||
                    !std::isfinite(radius) ||
                    radius <= 0.0
                )
                {
                    break;
                }

                draw.model =
                    OrbitalGeometry::makeTransform(
                        center,
                        orbital.orientation,
                        orbital.scale *
                            static_cast<float>(radius)
                    );

                draw.usePhase = false;

                shader.apply(draw);
                unitSphere.draw();

                break;
            }

            case AtomicGeometryPrimitive::AnalyticSpheres:
            {
                if (!unitSphere.isTriangleMesh())
                    break;

                const auto& surfaces =
                    surface.parameters.surfaces;

                for (auto iterator = surfaces.rbegin();
                     iterator != surfaces.rend();
                     ++iterator)
                {
                    const auto& sphere = *iterator;

                    if (
                        !std::isfinite(sphere.radius) ||
                        sphere.radius <= 0.0
                    )
                    {
                        continue;
                    }

                    draw.model =
                        OrbitalGeometry::makeTransform(
                            center,
                            orbital.orientation,
                            orbital.scale *
                                static_cast<float>(
                                    sphere.radius
                                )
                        );

                    draw.color =
                        showPhase
                            ? getPhaseColor(
                                sphere.phase,
                                baseColor
                            )
                            : baseColor;

                    draw.usePhase = false;

                    draw.reverseNormal =
                        !sphere.outward;

                    shader.apply(draw);
                    unitSphere.draw();
                }

                break;
            }

            default:
                break;
        }
    }
}
