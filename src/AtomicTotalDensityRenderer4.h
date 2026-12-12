#pragma once

#include "AtomicSpecies.h"
#include "AtomicShader.h"
#include "OrbitalGeometry.h"
#include "AtomicTotalDensitySettings.h"

#include <glm/glm.hpp>

#include <unordered_map>

class AtomicTotalDensityRenderer4
{
public:

    AtomicTotalDensityRenderer4() = default;

    ~AtomicTotalDensityRenderer4();

    AtomicTotalDensityRenderer4(
        const AtomicTotalDensityRenderer4&
    ) = delete;

    AtomicTotalDensityRenderer4& operator=(
        const AtomicTotalDensityRenderer4&
    ) = delete;

    bool initialize();

    void clear() noexcept;

    bool isValid() const noexcept;

    static bool supports(
        const AtomicSpecies& species,
        const OrbitalGeometry& geometry
    ) noexcept;

    static double evaluateDensity(
        const AtomicFieldParameters& fields,
        const glm::dvec3& position
    ) noexcept;

    bool prepare(
        const AtomicSpecies& species,
        const OrbitalGeometry& geometry,
        AtomicTotalDensityQuality quality
    );

    bool isPrepared(
        int speciesID,
        AtomicTotalDensityQuality quality
    ) const noexcept;

    float getExtent(
        int speciesID
    ) const noexcept;

    float getMaximumDensity(
        int speciesID
    ) const noexcept;

    void release(
        int speciesID
    ) noexcept;

    void clearFields() noexcept;

    void render(
        const AtomicSpecies& species,
        const glm::vec3& center,
        const glm::mat4& viewProjection,
        const AtomicTotalDensitySettings& settings
    ) const;

private:

    struct DensityField
    {
        unsigned int texture = 0;

        int resolution = 0;

        float extent = 0.0f;

        float maximumDensity = 0.0f;
    };

    struct UniformLocations
    {
        int inverseViewProjection = -1;
        int viewProjection = -1;

        int center = -1;
        int extent = -1;
        int resolution = -1;

        int densityTexture = -1;

        int skin = -1;
        int palette = -1;
        int color = -1;

        int samples = -1;

        int threshold = -1;
        int maximumThreshold = -1;

        int opacity = -1;
        int contrast = -1;
        int brightness = -1;
        int absorption = -1;

        int layers = -1;
        int lighting = -1;
        int logarithmic = -1;

        int sectionPlane = -1;
        int sectionPosition = -1;
        int showContours = -1;
        int contourCount = -1;
    };

    AtomicShader shader;

    UniformLocations uniforms;

    unsigned int screenVAO = 0;

    std::unordered_map<int, DensityField>
        densityFields;

    bool locateUniforms();

    static double interpolate(
        const AtomicRadialProfile& profile,
        double radius
    ) noexcept;

    static double associatedLegendre(
        int l,
        int m,
        double x
    ) noexcept;

    static double realHarmonic(
        int l,
        int m,
        double mu,
        double phi
    ) noexcept;

    void configure(
        const AtomicSpecies& species,
        const AtomicTotalDensitySettings& settings
    ) const;
};