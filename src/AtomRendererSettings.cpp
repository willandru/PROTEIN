#include "AtomRenderer.h"

#include <algorithm>
#include <cmath>
#include <utility>

float AtomRenderer::getCloudOpacity() const noexcept
{
    const auto& cloud = settings.probabilityCloud;

    switch (cloud.skin)
    {
        case AtomicProbabilityCloudSkin::Quantum:
            return sanitize(
                cloud.quantum.opacity, 0.25f, 0.0f, 1.0f
            );

        case AtomicProbabilityCloudSkin::Nebula:
            return sanitize(
                cloud.nebula.opacity, 0.10f, 0.0f, 1.0f
            );

        case AtomicProbabilityCloudSkin::Energy:
            return sanitize(
                cloud.energy.opacity, 0.35f, 0.0f, 1.0f
            );
    }

    return 0.0f;
}

float AtomRenderer::getDensityOpacity() const noexcept
{
    const auto& density = settings.totalDensity;

    switch (density.skin)
    {
        case AtomicTotalDensitySkin::Isosurface:
            return sanitize(
                density.isosurface.opacity, 0.65f, 0.0f, 1.0f
            );

        case AtomicTotalDensitySkin::Multilayer:
            return sanitize(
                density.multilayer.opacity, 0.25f, 0.0f, 1.0f
            );

        case AtomicTotalDensitySkin::CrossSection:
            return sanitize(
                density.crossSection.opacity, 0.85f, 0.0f, 1.0f
            );
    }

    return 0.0f;
}

// ============================================================
// REPRESENTATION SUPPORT
// ============================================================

bool AtomRenderer::supportsRenderMode(
    AtomicRenderMode mode
) const noexcept
{
    return AtomicRenderSettings::isValidMode(mode);
}

bool AtomRenderer::supportsRenderMode(
    int speciesId,
    AtomicRenderMode mode
) const noexcept
{
    const auto iterator = speciesData.find(speciesId);

    if (iterator == speciesData.end())
        return false;

    const auto& data = iterator->second;

    if (!data.species)
        return false;

    const auto& species = *data.species;

    switch (mode)
    {
        case AtomicRenderMode::AtomicSphere:
        {
            return AtomicSphereRenderer1::supports(
                species,
                settings.sphere.radius
            );
        }

        case AtomicRenderMode::AtomicOrbitals:
        {
            for (const auto& orbital : data.orbitals)
            {
                if (orbital.surface)
                    return true;
            }

            return false;
        }

        case AtomicRenderMode::ProbabilityCloud:
        {
            for (const auto& orbital : data.orbitals)
            {
                if (
                    !orbital.occupied() ||
                    !orbital.cloud ||
                    orbital.cloudPointCount() == 0
                )
                {
                    continue;
                }

                if (
                    settings.probabilityCloud.skin ==
                    AtomicProbabilityCloudSkin::Energy
                )
                {
                    return AtomicTotalDensityRenderer4::supports(
                        species,
                        geometry
                    );
                }

                return true;
            }

            return false;
        }

        case AtomicRenderMode::TotalDensity:
        {
            return AtomicTotalDensityRenderer4::supports(
                species,
                geometry
            );
        }
    }

    return false;
}

// ============================================================
// ACTIVE REPRESENTATION
// ============================================================

void AtomRenderer::setRenderMode(
    AtomicRenderMode mode
)
{
    if (
        !supportsRenderMode(mode) ||
        settings.mode == mode
    )
    {
        return;
    }

    AtomicRenderSettings next = settings;

    next.setMode(mode);

    setSettings(next);
}

AtomicRenderMode AtomRenderer::getRenderMode() const noexcept
{
    return settings.mode;
}

// ============================================================
// GRAPHICAL SETTINGS VALIDATION
// ============================================================

void AtomRenderer::setSettings(
    const AtomicRenderSettings& value
)
{
    AtomicRenderSettings next = value;

    if (!AtomicRenderSettings::isValidMode(next.mode))
        next.mode = settings.mode;

    // ========================================================
    // ATOMIC SPHERE
    // ========================================================

    next.sphere.opacity = sanitize(
        next.sphere.opacity,
        1.0f,
        0.0f,
        1.0f
    );

    // ========================================================
    // ATOMIC ORBITALS
    // ========================================================

    next.orbitals.opacity = sanitize(
        next.orbitals.opacity,
        0.35f,
        0.0f,
        1.0f
    );

    next.orbitals.vacantOpacity = sanitize(
        next.orbitals.vacantOpacity,
        0.10f,
        0.0f,
        1.0f
    );

    next.orbitals.lineWidth = sanitize(
        next.orbitals.lineWidth,
        1.5f,
        0.5f,
        8.0f
    );

    // ========================================================
    // PROBABILITY CLOUD
    // ========================================================

    auto& cloud = next.probabilityCloud;

    cloud.sampleFraction = sanitize(
        cloud.sampleFraction,
        1.0f,
        0.0f,
        1.0f
    );

    cloud.quantum.pointSize = sanitize(
        cloud.quantum.pointSize,
        2.0f,
        1.0f,
        8.0f
    );

    cloud.quantum.opacity = sanitize(
        cloud.quantum.opacity,
        0.25f,
        0.0f,
        1.0f
    );

    cloud.quantum.brightness = sanitize(
        cloud.quantum.brightness,
        1.0f,
        0.0f,
        3.0f
    );

    cloud.quantum.contrast = sanitize(
        cloud.quantum.contrast,
        1.0f,
        0.25f,
        4.0f
    );

    cloud.nebula.pointSize = sanitize(
        cloud.nebula.pointSize,
        3.0f,
        1.0f,
        8.0f
    );

    cloud.nebula.opacity = sanitize(
        cloud.nebula.opacity,
        0.10f,
        0.0f,
        1.0f
    );

    cloud.nebula.brightness = sanitize(
        cloud.nebula.brightness,
        1.20f,
        0.0f,
        3.0f
    );

    cloud.nebula.contrast = sanitize(
        cloud.nebula.contrast,
        1.0f,
        0.25f,
        4.0f
    );

    cloud.nebula.glow = sanitize(
        cloud.nebula.glow,
        0.65f,
        0.0f,
        1.0f
    );

    cloud.nebula.haloSize = sanitize(
        cloud.nebula.haloSize,
        3.0f,
        1.0f,
        6.0f
    );

    cloud.energy.pointSize = sanitize(
        cloud.energy.pointSize,
        2.5f,
        1.0f,
        8.0f
    );

    cloud.energy.opacity = sanitize(
        cloud.energy.opacity,
        0.35f,
        0.0f,
        1.0f
    );

    cloud.energy.brightness = sanitize(
        cloud.energy.brightness,
        1.0f,
        0.0f,
        3.0f
    );

    cloud.energy.contrast = sanitize(
        cloud.energy.contrast,
        1.0f,
        0.25f,
        4.0f
    );

    // ========================================================
    // TOTAL ELECTRONIC DENSITY
    // ========================================================

    auto& density = next.totalDensity;

    switch (density.skin)
    {
        case AtomicTotalDensitySkin::Isosurface:
        case AtomicTotalDensitySkin::Multilayer:
        case AtomicTotalDensitySkin::CrossSection:
            break;

        default:
            density.skin =
                AtomicTotalDensitySkin::Isosurface;
            break;
    }

    switch (density.palette)
    {
        case AtomicTotalDensityPalette::Thermal:
        case AtomicTotalDensityPalette::Viridis:
        case AtomicTotalDensityPalette::Ocean:
        case AtomicTotalDensityPalette::Plasma:
        case AtomicTotalDensityPalette::Monochrome:
        case AtomicTotalDensityPalette::CPK:
        case AtomicTotalDensityPalette::Custom:
            break;

        default:
            density.palette =
                AtomicTotalDensityPalette::Ocean;
            break;
    }

    density.quality =
        AtomicTotalDensityQuality::High;

    density.color = sanitizeColor(density.color);

    // Fixed internal density parameters.

    density.isosurface.threshold =
        AtomicTotalDensitySettings::REFERENCE_THRESHOLD;

    density.multilayer.minimumThreshold =
        AtomicTotalDensitySettings::REFERENCE_THRESHOLD;

    density.multilayer.maximumThreshold = 0.20f;

    // Isosurface appearance.

    density.isosurface.opacity = sanitize(
        density.isosurface.opacity,
        0.65f,
        0.0f,
        1.0f
    );

    // Multilayer appearance.

    density.multilayer.opacity = sanitize(
        density.multilayer.opacity,
        0.25f,
        0.0f,
        1.0f
    );

    density.multilayer.layers = std::clamp(
        density.multilayer.layers,
        2,
        6
    );

    // Cross-section appearance.

    switch (density.crossSection.plane)
    {
        case AtomicDensitySectionPlane::XY:
        case AtomicDensitySectionPlane::XZ:
        case AtomicDensitySectionPlane::YZ:
            break;

        default:
            density.crossSection.plane =
                AtomicDensitySectionPlane::XY;
            break;
    }

    density.crossSection.position = sanitize(
        density.crossSection.position,
        0.0f,
        -1.0f,
        1.0f
    );

    density.crossSection.opacity = sanitize(
        density.crossSection.opacity,
        0.85f,
        0.0f,
        1.0f
    );

    density.crossSection.contrast = sanitize(
        density.crossSection.contrast,
        1.0f,
        0.25f,
        4.0f
    );

    density.crossSection.contourCount = std::clamp(
        density.crossSection.contourCount,
        2,
        32
    );

    // ========================================================
    // NUCLEAR REPRESENTATION
    // ========================================================

    auto& nucleus = next.nucleus;

    nucleus.scale =
        std::isfinite(nucleus.scale)
            ? std::max(nucleus.scale, 0.0f)
            : 1.0f;

    nucleus.opacity = sanitize(
        nucleus.opacity,
        1.0f,
        0.0f,
        1.0f
    );

    // ========================================================
    // SELECTION INDICATOR
    // ========================================================

    auto& selection = next.selection;

    selection.opacity = sanitize(
        selection.opacity,
        0.85f,
        0.0f,
        1.0f
    );

    selection.lineWidth = sanitize(
        selection.lineWidth,
        2.0f,
        0.5f,
        8.0f
    );

    selection.radius =
        std::isfinite(selection.radius)
            ? std::max(selection.radius, 0.0f)
            : 0.10f;

    selection.color =
        sanitizeColor(selection.color);

    // ========================================================
    // RESOURCE PREPARATION STATE
    // ========================================================

    if (
        next.mode != settings.mode ||
        next.probabilityCloud.skin !=
            settings.probabilityCloud.skin
    )
    {
        failedCloudSpecies.clear();
    }

    if (
        next.mode != settings.mode ||
        next.totalDensity.quality !=
            settings.totalDensity.quality
    )
    {
        failedDensitySpecies.clear();
    }

    settings = std::move(next);
}

const AtomicRenderSettings&
AtomRenderer::getSettings() const noexcept
{
    return settings;
}