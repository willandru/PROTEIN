#include "AtomRenderer.h"

#include <algorithm>
#include <cmath>
#include <utility>

// ============================================================
// ACTIVE PROBABILITY CLOUD OPACITY
// ============================================================

float AtomRenderer::getCloudOpacity() const noexcept
{
    const auto& cloud =
        settings.probabilityCloud;

    switch (cloud.skin)
    {
        case AtomicProbabilityCloudSkin::Quantum:
        {
            return sanitize(
                cloud.quantum.opacity,
                0.25f,
                0.0f,
                1.0f
            );
        }

        case AtomicProbabilityCloudSkin::Nebula:
        {
            return sanitize(
                cloud.nebula.opacity,
                0.10f,
                0.0f,
                1.0f
            );
        }

        case AtomicProbabilityCloudSkin::Energy:
        {
            return sanitize(
                cloud.energy.opacity,
                0.35f,
                0.0f,
                1.0f
            );
        }
    }

    return 0.0f;
}

// ============================================================
// ACTIVE TOTAL DENSITY OPACITY
// ============================================================

float AtomRenderer::getDensityOpacity() const noexcept
{
    const auto& density =
        settings.totalDensity;

    switch (density.skin)
    {
        case AtomicTotalDensitySkin::Isosurface:
        {
            return sanitize(
                density.isosurface.opacity,
                0.65f,
                0.0f,
                1.0f
            );
        }

        case AtomicTotalDensitySkin::Multilayer:
        {
            return sanitize(
                density.multilayer.opacity,
                0.35f,
                0.0f,
                1.0f
            );
        }

        case AtomicTotalDensitySkin::Volumetric:
        {
            return sanitize(
                density.volumetric.opacity,
                0.65f,
                0.0f,
                1.0f
            );
        }

        case AtomicTotalDensitySkin::CrossSection:
        {
            return sanitize(
                density.crossSection.opacity,
                0.85f,
                0.0f,
                1.0f
            );
        }
    }

    return 0.0f;
}

// ============================================================
// GLOBAL RENDER MODE SUPPORT
// ============================================================

bool AtomRenderer::supportsRenderMode(
    AtomicRenderMode mode
) const noexcept
{
    return AtomicRenderSettings::isValidMode(
        mode
    );
}

// ============================================================
// SPECIES-SPECIFIC RENDER MODE SUPPORT
// ============================================================

bool AtomRenderer::supportsRenderMode(
    int speciesId,
    AtomicRenderMode mode
) const noexcept
{
    const auto iterator =
        speciesData.find(
            speciesId
        );

    if (iterator == speciesData.end())
        return false;

    const auto& data =
        iterator->second;

    if (!data.species)
        return false;

    const auto& species =
        *data.species;

    switch (mode)
    {
        // ====================================================
        // 1. ATOMIC SPHERE
        // ====================================================

        case AtomicRenderMode::AtomicSphere:
        {
            return AtomicSphereRenderer1::supports(
                species,
                settings.sphere.radius
            );
        }

        // ====================================================
        // 2. ATOMIC ORBITALS
        // ====================================================

        case AtomicRenderMode::AtomicOrbitals:
        {
            for (const auto& orbital : data.orbitals)
            {
                if (orbital.surface)
                    return true;
            }

            return false;
        }

        // ====================================================
        // 3. PROBABILITY CLOUD
        // ====================================================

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
                    return
                        AtomicTotalDensityRenderer4::
                            supports(
                                species,
                                geometry
                            );
                }

                return true;
            }

            return false;
        }

        // ====================================================
        // 4. TOTAL ELECTRONIC DENSITY
        // ====================================================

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
// SET ACTIVE RENDER MODE
// ============================================================

void AtomRenderer::setRenderMode(
    AtomicRenderMode mode
)
{
    if (!supportsRenderMode(mode))
        return;

    if (settings.mode == mode)
        return;

    AtomicRenderSettings next =
        settings;

    next.setMode(mode);

    setSettings(next);
}

// ============================================================
// GET ACTIVE RENDER MODE
// ============================================================

AtomicRenderMode AtomRenderer::getRenderMode()
    const noexcept
{
    return settings.mode;
}

// ============================================================
// UPDATE ATOMIC RENDER SETTINGS
// ============================================================

void AtomRenderer::setSettings(
    const AtomicRenderSettings& value
)
{
    AtomicRenderSettings next =
        value;

    // ========================================================
    // REPRESENTATION VALIDATION
    // ========================================================

    if (
        !AtomicRenderSettings::isValidMode(
            next.mode
        )
    )
    {
        next.mode =
            settings.mode;
    }

    // ========================================================
    // ATOMIC SPHERE SETTINGS
    // ========================================================

    next.sphere.opacity =
        sanitize(
            next.sphere.opacity,
            1.0f,
            0.0f,
            1.0f
        );

    // ========================================================
    // ATOMIC ORBITAL SETTINGS
    // ========================================================

    next.orbitals.opacity =
        sanitize(
            next.orbitals.opacity,
            0.35f,
            0.0f,
            1.0f
        );

    next.orbitals.vacantOpacity =
        sanitize(
            next.orbitals.vacantOpacity,
            0.10f,
            0.0f,
            1.0f
        );

    next.orbitals.lineWidth =
        sanitize(
            next.orbitals.lineWidth,
            1.5f,
            0.5f,
            8.0f
        );

    // ========================================================
    // PROBABILITY CLOUD SETTINGS
    // ========================================================

    auto& cloud =
        next.probabilityCloud;

    cloud.sampleFraction =
        sanitize(
            cloud.sampleFraction,
            1.0f,
            0.0f,
            1.0f
        );

    // --------------------------------------------------------
    // QUANTUM SKIN
    // --------------------------------------------------------

    cloud.quantum.pointSize =
        sanitize(
            cloud.quantum.pointSize,
            2.0f,
            1.0f,
            8.0f
        );

    cloud.quantum.opacity =
        sanitize(
            cloud.quantum.opacity,
            0.25f,
            0.0f,
            1.0f
        );

    cloud.quantum.brightness =
        sanitize(
            cloud.quantum.brightness,
            1.0f,
            0.0f,
            3.0f
        );

    cloud.quantum.contrast =
        sanitize(
            cloud.quantum.contrast,
            1.0f,
            0.25f,
            4.0f
        );

    // --------------------------------------------------------
    // NEBULA SKIN
    // --------------------------------------------------------

    cloud.nebula.pointSize =
        sanitize(
            cloud.nebula.pointSize,
            3.0f,
            1.0f,
            8.0f
        );

    cloud.nebula.opacity =
        sanitize(
            cloud.nebula.opacity,
            0.10f,
            0.0f,
            1.0f
        );

    cloud.nebula.brightness =
        sanitize(
            cloud.nebula.brightness,
            1.20f,
            0.0f,
            3.0f
        );

    cloud.nebula.contrast =
        sanitize(
            cloud.nebula.contrast,
            1.0f,
            0.25f,
            4.0f
        );

    cloud.nebula.glow =
        sanitize(
            cloud.nebula.glow,
            0.65f,
            0.0f,
            1.0f
        );

    cloud.nebula.haloSize =
        sanitize(
            cloud.nebula.haloSize,
            3.0f,
            1.0f,
            6.0f
        );

    // --------------------------------------------------------
    // ENERGY SKIN
    // --------------------------------------------------------

    cloud.energy.pointSize =
        sanitize(
            cloud.energy.pointSize,
            2.5f,
            1.0f,
            8.0f
        );

    cloud.energy.opacity =
        sanitize(
            cloud.energy.opacity,
            0.35f,
            0.0f,
            1.0f
        );

    cloud.energy.brightness =
        sanitize(
            cloud.energy.brightness,
            1.0f,
            0.0f,
            3.0f
        );

    cloud.energy.contrast =
        sanitize(
            cloud.energy.contrast,
            1.0f,
            0.25f,
            4.0f
        );

    // ========================================================
    // TOTAL ELECTRONIC DENSITY SETTINGS
    // ========================================================

    auto& density =
        next.totalDensity;

    // --------------------------------------------------------
    // QUALITY VALIDATION
    // --------------------------------------------------------

    switch (density.quality)
    {
        case AtomicTotalDensityQuality::Low:

        case AtomicTotalDensityQuality::Medium:

        case AtomicTotalDensityQuality::High:

        case AtomicTotalDensityQuality::Ultra:
            break;

        default:
        {
            density.quality =
                AtomicTotalDensityQuality::High;

            break;
        }
    }

    // --------------------------------------------------------
    // ISOSURFACE SKIN
    // --------------------------------------------------------

    density.isosurface.threshold =
        sanitize(
            density.isosurface.threshold,
            0.20f,
            0.000001f,
            0.999f
        );

    density.isosurface.opacity =
        sanitize(
            density.isosurface.opacity,
            0.65f,
            0.0f,
            1.0f
        );

    // --------------------------------------------------------
    // MULTILAYER SKIN
    // --------------------------------------------------------

    density.multilayer.minimumThreshold =
        sanitize(
            density.multilayer.minimumThreshold,
            0.05f,
            0.000001f,
            0.998f
        );

    density.multilayer.maximumThreshold =
        sanitize(
            density.multilayer.maximumThreshold,
            0.80f,
            0.000002f,
            0.999f
        );

    if (
        density.multilayer.maximumThreshold <=
        density.multilayer.minimumThreshold
    )
    {
        density.multilayer.maximumThreshold =
            std::min(
                density.multilayer.minimumThreshold +
                    0.001f,
                0.999f
            );
    }

    density.multilayer.opacity =
        sanitize(
            density.multilayer.opacity,
            0.35f,
            0.0f,
            1.0f
        );

    density.multilayer.layers =
        std::clamp(
            density.multilayer.layers,
            2,
            8
        );

    // --------------------------------------------------------
    // VOLUMETRIC SKIN
    // --------------------------------------------------------

    density.volumetric.opacity =
        sanitize(
            density.volumetric.opacity,
            0.65f,
            0.0f,
            1.0f
        );

    density.volumetric.contrast =
        sanitize(
            density.volumetric.contrast,
            1.0f,
            0.25f,
            4.0f
        );

    density.volumetric.brightness =
        sanitize(
            density.volumetric.brightness,
            1.0f,
            0.0f,
            3.0f
        );

    if (
        !std::isfinite(
            density.volumetric.absorption
        )
    )
    {
        density.volumetric.absorption =
            4.0f;
    }

    density.volumetric.absorption =
        std::max(
            density.volumetric.absorption,
            0.0f
        );

    // --------------------------------------------------------
    // CROSS SECTION SKIN
    // --------------------------------------------------------

    density.crossSection.position =
        sanitize(
            density.crossSection.position,
            0.0f,
            -1.0f,
            1.0f
        );

    density.crossSection.opacity =
        sanitize(
            density.crossSection.opacity,
            0.85f,
            0.0f,
            1.0f
        );

    density.crossSection.contrast =
        sanitize(
            density.crossSection.contrast,
            1.0f,
            0.25f,
            4.0f
        );

    density.crossSection.contourCount =
        std::clamp(
            density.crossSection.contourCount,
            2,
            32
        );

    // ========================================================
    // NUCLEAR REPRESENTATION SETTINGS
    // ========================================================

    auto& nucleus =
        next.nucleus;

    nucleus.scale =
        std::isfinite(nucleus.scale)
            ? std::max(
                nucleus.scale,
                0.0f
            )
            : 1.0f;

    nucleus.opacity =
        sanitize(
            nucleus.opacity,
            1.0f,
            0.0f,
            1.0f
        );

    // ========================================================
    // SELECTION INDICATOR SETTINGS
    // ========================================================

    auto& selection =
        next.selection;

    selection.opacity =
        sanitize(
            selection.opacity,
            0.85f,
            0.0f,
            1.0f
        );

    selection.lineWidth =
        sanitize(
            selection.lineWidth,
            2.0f,
            0.5f,
            8.0f
        );

    selection.radius =
        std::isfinite(selection.radius)
            ? std::max(
                selection.radius,
                0.0f
            )
            : 0.10f;

    selection.color =
        sanitizeColor(
            selection.color
        );

    // ========================================================
    // PROBABILITY CLOUD PREPARATION STATE
    //
    // Allow another preparation attempt when the
    // active representation or cloud skin changes.
    // ========================================================

    if (
        next.mode != settings.mode ||
        next.probabilityCloud.skin !=
            settings.probabilityCloud.skin
    )
    {
        failedCloudSpecies.clear();
    }

    // ========================================================
    // TOTAL DENSITY PREPARATION STATE
    //
    // Allow another preparation attempt when the
    // representation or density quality changes.
    // ========================================================

    if (
        next.mode != settings.mode ||
        next.totalDensity.quality !=
            settings.totalDensity.quality
    )
    {
        failedDensitySpecies.clear();
    }

    // ========================================================
    // COMMIT VALIDATED GRAPHICAL SETTINGS
    // ========================================================

    settings =
        std::move(next);
}

// ============================================================
// GET CURRENT ATOMIC RENDER SETTINGS
// ============================================================

const AtomicRenderSettings&
AtomRenderer::getSettings() const noexcept
{
    return settings;
}