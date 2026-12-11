
#pragma once

#include "AtomicSpecies.h"
#include "AtomicMesh.h"
#include "AtomicShader.h"

#include <glm/glm.hpp>

class AtomicSphereRenderer1
{
public:
    enum class RadiusMode : int
    {
        Mean = 0,
        Probability90 = 1,
        Probability95 = 2,
        Probability99 = 3,
        Covalent = 4,
        VanDerWaals = 5
    };

    struct Parameters
    {
        RadiusMode radiusMode =
            RadiusMode::Probability95;

        glm::vec4 color{
            0.35f,
            0.65f,
            0.95f,
            1.0f
        };

        float opacity = 0.30f;

        bool lighting = true;
    };

    AtomicSphereRenderer1() = default;

    static bool supports(
        const AtomicSpecies& species,
        RadiusMode mode
    ) noexcept;

    static float getRadius(
        const AtomicSpecies& species,
        RadiusMode mode
    ) noexcept;

    void render(
        const AtomicSpecies& species,
        const glm::vec3& center,
        const AtomicMesh& unitSphere,
        const AtomicShader& shader,
        const Parameters& parameters
    ) const noexcept;
};
