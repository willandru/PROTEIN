#pragma once

#include "AtomicMesh.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"
#include "AtomicNucleusSettings.h"

#include <glm/glm.hpp>

class AtomicNucleusRenderer
{
public:

    AtomicNucleusRenderer() = default;

    ~AtomicNucleusRenderer() = default;

    AtomicNucleusRenderer(
        const AtomicNucleusRenderer&
    ) = delete;

    AtomicNucleusRenderer& operator=(
        const AtomicNucleusRenderer&
    ) = delete;

    bool initialize();

    void clear() noexcept;

    bool isValid() const noexcept;

    static float getRadius(
        const AtomicSpecies& species,
        float scale
    ) noexcept;

    static float getExtent(
        const AtomicSpecies& species,
        const OrbitalGeometry& geometry,
        const AtomicNucleusSettings& settings
    ) noexcept;

    static bool isOpaque(
        const AtomicNucleusSettings& settings
    ) noexcept;

    void render(
        const AtomicSpecies& species,
        const glm::vec3& center,
        const glm::mat4& viewProjection,
        const OrbitalGeometry& geometry,
        const AtomicMesh& unitSphere,
        const AtomicNucleusSettings& settings
    ) const noexcept;

private:

    struct UniformLocations
    {
        int viewProjection = -1;
        int viewOrigin = -1;
        int model = -1;

        int color = -1;
        int opacity = -1;

        int style = -1;
        int lighting = -1;
        int shininess = -1;

        int brightness = -1;
        int glow = -1;
    };

    AtomicShader shader;

    UniformLocations uniforms;

    bool locateUniforms();

    static glm::vec4 calculateViewOrigin(
        const glm::mat4& viewProjection
    ) noexcept;

    void drawSphere(
        const AtomicMesh& unitSphere,
        const glm::vec3& center,
        float radius,
        const glm::vec3& color,
        float opacity,
        int style,
        bool lighting,
        float shininess,
        float brightness,
        float glow
    ) const noexcept;
};