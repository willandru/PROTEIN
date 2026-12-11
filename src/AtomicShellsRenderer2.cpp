
#include "AtomicShellsRenderer2.h"

#include <array>
#include <cmath>

namespace
{
    const std::array<glm::vec4, 7> SHELL_COLORS = {{
        {0.25f, 0.65f, 1.00f, 1.0f},
        {0.25f, 0.90f, 0.45f, 1.0f},
        {1.00f, 0.75f, 0.20f, 1.0f},
        {0.95f, 0.35f, 0.25f, 1.0f},
        {0.75f, 0.40f, 0.95f, 1.0f},
        {0.20f, 0.85f, 0.90f, 1.0f},
        {0.95f, 0.45f, 0.75f, 1.0f}
    }};
}

glm::vec4 AtomicShellsRenderer2::getShellColor(
    int n
) noexcept
{
    if (n <= 0)
        return glm::vec4(0.65f, 0.65f, 0.65f, 1.0f);

    const auto index =
        static_cast<std::size_t>(n - 1) %
        SHELL_COLORS.size();

    return SHELL_COLORS[index];
}

void AtomicShellsRenderer2::render(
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

        if (
            !orbital.occupied() &&
            !parameters.showVacantOrbitals
        )
        {
            continue;
        }

        AtomicShader::Parameters draw;

        draw.model = orbital.modelMatrix(center);

        draw.color = getShellColor(orbital.n);

        draw.opacity =
            parameters.opacity *
            (orbital.occupied() ? 1.0f : 0.30f);

        draw.contourMode = true;
        draw.contourWidth = parameters.contourWidth;

        draw.lighting = false;
        draw.usePhase = false;
        draw.pointMode = false;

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

                shader.apply(draw);
                unitSphere.draw();

                break;
            }

            case AtomicGeometryPrimitive::AnalyticSpheres:
            {
                if (!unitSphere.isTriangleMesh())
                    break;

                for (const auto& sphere :
                     surface.parameters.surfaces)
                {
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

                    draw.reverseNormal = !sphere.outward;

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
