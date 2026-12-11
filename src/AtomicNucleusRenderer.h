
#pragma once

#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"

#include <glm/glm.hpp>

class AtomicNucleusRenderer
{
public:
    struct Parameters
    {
        float scale = 1.0f;
        float opacity = 1.0f;

        bool lighting = true;

        glm::vec4 protonColor{
            0.15f, 0.40f, 1.00f, 1.0f
        };

        glm::vec4 neutronColor{
            0.95f, 0.95f, 0.95f, 1.0f
        };
    };

    static float getRadius(
        const AtomicSpecies& species,
        float scale
    ) noexcept;

    void render(
        const AtomicSpecies& species,
        const glm::vec3& center,
        const OrbitalGeometry& geometry,
        const AtomicMesh& unitSphere,
        const AtomicShader& shader,
        const Parameters& parameters
    ) const noexcept;
};
