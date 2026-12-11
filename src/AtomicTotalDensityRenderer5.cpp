
#include "AtomicTotalDensityRenderer5.h"

#include <cmath>

namespace
{
    constexpr unsigned int MAX_REFERENCE_DEPTH = 8;

    glm::mat4 scaleTransform(
        const glm::mat4& transform,
        float scale
    ) noexcept
    {
        glm::mat4 result = transform;

        result[0] *= scale;
        result[1] *= scale;
        result[2] *= scale;

        return result;
    }
}

bool AtomicTotalDensityRenderer5::supports(
    const AtomicSpecies& species,
    const OrbitalGeometry& geometry
) noexcept
{
    return
        species.electrons > 0 &&
        geometry.getTotalDensity(species) != nullptr;
}

void AtomicTotalDensityRenderer5::render(
    const AtomicSpecies& species,
    const glm::vec3& center,
    const OrbitalGeometry& geometry,
    const AtomicMesh& unitSphere,
    const std::unordered_map<int, AtomicMesh>& resources,
    const AtomicShader& shader,
    const Parameters& parameters
) const noexcept
{
    if (
        !shader.isValid() ||
        !supports(species, geometry)
    )
    {
        return;
    }

    const auto* resource =
        geometry.getTotalDensity(species);

    if (!resource)
        return;

    const glm::mat4 transform =
        OrbitalGeometry::makeTransform(
            center,
            glm::mat3(1.0f),
            1.0f
        );

    shader.bind();

    renderResource(
        *resource,
        transform,
        geometry,
        unitSphere,
        resources,
        shader,
        parameters,
        0
    );
}

void AtomicTotalDensityRenderer5::renderResource(
    const AtomicGeometryResource& resource,
    const glm::mat4& transform,
    const OrbitalGeometry& geometry,
    const AtomicMesh& unitSphere,
    const std::unordered_map<int, AtomicMesh>& resources,
    const AtomicShader& shader,
    const Parameters& parameters,
    unsigned int depth
) const noexcept
{
    if (depth >= MAX_REFERENCE_DEPTH)
        return;

    AtomicShader::Parameters draw;

    draw.model = transform;
    draw.color = parameters.color;
    draw.opacity = parameters.opacity;
    draw.lighting = parameters.lighting;

    draw.pointMode = false;
    draw.usePhase = false;
    draw.contourMode = false;

    switch (resource.primitive)
    {
        case AtomicGeometryPrimitive::Triangles:
        {
            const auto iterator =
                resources.find(resource.geometry_id);

            if (
                iterator == resources.end() ||
                !iterator->second.isTriangleMesh()
            )
            {
                return;
            }

            shader.apply(draw);
            iterator->second.draw();

            break;
        }

        case AtomicGeometryPrimitive::AnalyticSphere:
        {
            if (!unitSphere.isTriangleMesh())
                return;

            const double radius =
                resource.parameters.radius.value_or(0.0);

            if (
                !std::isfinite(radius) ||
                radius <= 0.0
            )
            {
                return;
            }

            draw.model =
                scaleTransform(
                    transform,
                    static_cast<float>(radius)
                );

            shader.apply(draw);
            unitSphere.draw();

            break;
        }

        case AtomicGeometryPrimitive::AnalyticSpheres:
        {
            if (!unitSphere.isTriangleMesh())
                return;

            const auto& surfaces =
                resource.parameters.surfaces;

            for (auto iterator = surfaces.rbegin();
                 iterator != surfaces.rend();
                 ++iterator)
            {
                const auto& surface = *iterator;

                if (
                    !std::isfinite(surface.radius) ||
                    surface.radius <= 0.0
                )
                {
                    continue;
                }

                draw.model =
                    scaleTransform(
                        transform,
                        static_cast<float>(
                            surface.radius
                        )
                    );

                draw.reverseNormal =
                    !surface.outward;

                shader.apply(draw);
                unitSphere.draw();
            }

            break;
        }

        case AtomicGeometryPrimitive::GeometryReference:
        {
            if (!resource.parameters.geometry_id)
                return;

            const auto* reference =
                geometry.find(
                    *resource.parameters.geometry_id
                );

            if (
                !reference ||
                reference->geometry_id ==
                    resource.geometry_id
            )
            {
                return;
            }

            const double scale =
                resource.parameters.scale;

            if (
                !std::isfinite(scale) ||
                scale <= 0.0
            )
            {
                return;
            }

            const glm::mat3 rotation =
                OrbitalGeometry::toMatrix(
                    resource.parameters.rotation
                );

            const glm::mat4 localTransform =
                OrbitalGeometry::makeTransform(
                    glm::vec3(0.0f),
                    rotation,
                    static_cast<float>(scale)
                );

            renderResource(
                *reference,
                transform * localTransform,
                geometry,
                unitSphere,
                resources,
                shader,
                parameters,
                depth + 1
            );

            break;
        }

        default:
            break;
    }
}
