
#pragma once

#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"

#include <glm/glm.hpp>

#include <cstddef>
#include <unordered_map>
#include <vector>

class AtomicProbabilityCloudRenderer4
{
public:
    struct Parameters
    {
        float opacity = 0.13f;
        float pointSize = 2.0f;

        glm::vec4 color{
            0.45f, 0.70f, 1.00f, 1.0f
        };
    };

    static std::size_t getPointCount(
        const std::vector<Orbital>& orbitals
    ) noexcept;

    void render(
        const std::vector<Orbital>& orbitals,
        const glm::vec3& center,
        const std::unordered_map<int, AtomicMesh>& resources,
        const AtomicShader& shader,
        const Parameters& parameters
    ) const noexcept;
};
