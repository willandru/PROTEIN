
#pragma once

#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"

#include <glm/glm.hpp>

#include <unordered_map>
#include <vector>

class AtomicOrbitalsRenderer3
{
public:
    struct Parameters
    {
        float opacity = 0.30f;
        float vacantOpacity = 0.10f;

        bool lighting = true;
        bool usePhase = true;
        bool showVacantOrbitals = false;

        glm::vec4 color{
            0.35f, 0.65f, 0.95f, 1.0f
        };

        glm::vec4 vacantColor{
            0.65f, 0.65f, 0.65f, 1.0f
        };
    };

    static glm::vec4 getPhaseColor(
        int phase,
        const glm::vec4& fallback
    ) noexcept;

    void render(
        const std::vector<Orbital>& orbitals,
        const glm::vec3& center,
        const AtomicMesh& unitSphere,
        const std::unordered_map<int, AtomicMesh>& resources,
        const AtomicShader& shader,
        const Parameters& parameters
    ) const noexcept;
};
