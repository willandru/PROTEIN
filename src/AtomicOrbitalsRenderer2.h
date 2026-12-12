#pragma once

#include "AtomicSpecies.h"
#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"
#include "AtomicOrbitalsSettings.h"

#include <glm/glm.hpp>

#include <unordered_map>
#include <vector>

class AtomicOrbitalsRenderer2
{
public:
    AtomicOrbitalsRenderer2() = default;

    ~AtomicOrbitalsRenderer2() = default;

    AtomicOrbitalsRenderer2(
        const AtomicOrbitalsRenderer2&
    ) = delete;

    AtomicOrbitalsRenderer2& operator=(
        const AtomicOrbitalsRenderer2&
    ) = delete;

    bool initialize();

    void clear() noexcept;

    bool isValid() const noexcept;

    static bool isVisible(
        const Orbital& orbital,
        const AtomicOrbitalsSettings& settings
    ) noexcept;

    static bool isOpaque(
        const Orbital& orbital,
        const AtomicOrbitalsSettings& settings
    ) noexcept;

    static glm::vec3 getPhaseColor(
        int phase,
        const AtomicOrbitalsSettings& settings
    ) noexcept;

    static glm::vec3 getColor(
        const AtomicSpecies& species,
        const Orbital& orbital,
        const AtomicOrbitalsSettings& settings
    ) noexcept;

    static float getOpacity(
        const Orbital& orbital,
        const AtomicOrbitalsSettings& settings
    ) noexcept;

    void render(
        const AtomicSpecies& species,
        const std::vector<Orbital>& orbitals,
        const glm::vec3& center,
        const glm::mat4& viewProjection,
        const AtomicMesh& unitSphere,
        const std::unordered_map<int, AtomicMesh>& resources,
        const AtomicOrbitalsSettings& settings
    ) const;

private:
    struct UniformLocations
    {
        int viewProjection = -1;
        int model = -1;
        int normalMatrix = -1;
        int viewOrigin = -1;

        int color = -1;
        int positiveColor = -1;
        int negativeColor = -1;
        int neutralColor = -1;

        int opacity = -1;
        int skin = -1;
        int lineWidth = -1;

        int lighting = -1;
        int usePhase = -1;
        int reverseNormal = -1;
    };

    AtomicShader shader;

    UniformLocations uniforms;

    bool locateUniforms();

    void renderOrbital(
        const AtomicSpecies& species,
        const Orbital& orbital,
        const glm::vec3& center,
        const AtomicMesh& unitSphere,
        const std::unordered_map<int, AtomicMesh>& resources,
        const AtomicOrbitalsSettings& settings
    ) const;

    void drawSurface(
        const AtomicMesh& mesh,
        const glm::mat4& model,
        const glm::vec3& color,
        bool usePhase,
        bool reverseNormal
    ) const;

    static glm::vec4 calculateViewOrigin(
        const glm::mat4& viewProjection
    ) noexcept;
};