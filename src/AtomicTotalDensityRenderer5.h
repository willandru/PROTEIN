
#pragma once

#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"

#include <glm/glm.hpp>

#include <unordered_map>

class AtomicTotalDensityRenderer5
{
public:
    struct Parameters
    {
        float opacity = 0.30f;

        bool lighting = true;

        glm::vec4 color{
            0.35f, 0.70f, 0.90f, 1.0f
        };
    };

    static bool supports(
        const AtomicSpecies& species,
        const OrbitalGeometry& geometry
    ) noexcept;

    void render(
        const AtomicSpecies& species,
        const glm::vec3& center,
        const OrbitalGeometry& geometry,
        const AtomicMesh& unitSphere,
        const std::unordered_map<int, AtomicMesh>& resources,
        const AtomicShader& shader,
        const Parameters& parameters
    ) const noexcept;

private:
    void renderResource(
        const AtomicGeometryResource& resource,
        const glm::mat4& transform,
        const OrbitalGeometry& geometry,
        const AtomicMesh& unitSphere,
        const std::unordered_map<int, AtomicMesh>& resources,
        const AtomicShader& shader,
        const Parameters& parameters,
        unsigned int depth
    ) const noexcept;
};
