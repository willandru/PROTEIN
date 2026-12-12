#pragma once

#include "AtomicTotalDensityField.h"
#include "AtomicTotalDensityShader.h"
#include "AtomicTotalDensitySettings.h"

#include <glm/glm.hpp>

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

    mutable AtomicTotalDensityField fields;

    AtomicTotalDensityShader shader;

    unsigned int sectionVAO = 0;

    static bool isOpaque(
        const AtomicTotalDensitySettings& settings
    ) noexcept;

    static float getOpacity(
        const AtomicTotalDensitySettings& settings
    ) noexcept;

    static bool isVisible(
        const glm::vec3& center,
        float extent,
        const glm::mat4& viewProjection
    ) noexcept;

    void renderIsosurface(
        const AtomicTotalDensityField::Resource& resource
    ) const noexcept;

    void renderMultilayer(
        const AtomicTotalDensityField::Resource& resource
    ) const noexcept;

    void renderCrossSection(
        const AtomicTotalDensityField::Resource& resource
    ) const noexcept;

    void drawSurface(
        const AtomicTotalDensityField::Surface& surface,
        float colorPosition
    ) const noexcept;
};