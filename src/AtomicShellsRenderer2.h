
#pragma once

#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"

#include <glm/glm.hpp>

#include <unordered_map>
#include <vector>

class AtomicShellsRenderer2
{
public:
    struct Parameters
    {
        float opacity = 0.90f;
        float contourWidth = 1.5f;

        bool showVacantOrbitals = false;
    };

    static glm::vec4 getShellColor(
        int n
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
