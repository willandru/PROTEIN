
#pragma once

#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"

#include <glm/glm.hpp>

#include <cstddef>
#include <vector>

class AtomicMarkersRenderer
{
public:
    struct Parameters
    {
        bool showElectrons = true;
        bool showVacancies = true;
        bool showVacantOrbitals = false;

        float electronSize = 6.0f;
        float vacancySize = 6.0f;

        glm::vec4 electronColor{
            0.95f, 0.15f, 0.15f, 1.0f
        };

        glm::vec4 vacancyColor{
            0.00f, 0.00f, 0.00f, 1.0f
        };
    };

    struct Geometry
    {
        AtomicMesh electrons;

        AtomicMesh occupiedOrbitalVacancies;

        AtomicMesh emptyOrbitalVacancies;

        std::size_t electronCount = 0;

        std::size_t occupiedVacancyCount = 0;

        std::size_t emptyVacancyCount = 0;
    };

    static Geometry prepare(
        const std::vector<Orbital>& orbitals
    );

    void render(
        const Geometry& geometry,
        const glm::vec3& center,
        const AtomicShader& shader,
        const Parameters& parameters
    ) const noexcept;

private:
    static void drawMarkers(
        const AtomicMesh& mesh,
        const glm::mat4& transform,
        const glm::vec4& color,
        float pointSize,
        const AtomicShader& shader
    ) noexcept;
};
