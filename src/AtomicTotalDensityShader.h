#pragma once

#include "AtomicShader.h"
#include "AtomicSpecies.h"
#include "AtomicTotalDensitySettings.h"

#include <glm/glm.hpp>

class AtomicTotalDensityShader
{
public:

    bool initialize();

    void clear() noexcept;

    bool isValid() const noexcept;

    void bind() const noexcept;

    void configureGeometry(
        const glm::mat4& viewProjection,
        const glm::vec3& center,
        float extent,
        int resolution
    ) const noexcept;

    void configureAppearance(
        const AtomicSpecies& species,
        const AtomicTotalDensitySettings& settings
    ) const noexcept;

    void configureSurface(
        float threshold,
        float colorPosition
    ) const noexcept;

private:

    struct UniformLocations
    {
        int viewProjection = -1;
        int center = -1;

        int extent = -1;
        int resolution = -1;
        int densityTexture = -1;

        int representation = -1;

        int palette = -1;
        int color = -1;

        int threshold = -1;
        int colorPosition = -1;

        int opacity = -1;
        int contrast = -1;

        int lighting = -1;
        int logarithmic = -1;

        int sectionPlane = -1;
        int sectionPosition = -1;

        int showContours = -1;
        int contourCount = -1;
    };

    AtomicShader shader;

    UniformLocations uniforms;

    bool locateUniforms();
};