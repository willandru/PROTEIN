#pragma once

#include <glm/glm.hpp>

enum class AtomicTotalDensitySkin : int
{
    Isosurface   = 0,
    Multilayer   = 1,
    Volumetric   = 2,
    CrossSection = 3
};

enum class AtomicTotalDensityPalette : int
{
    Thermal    = 0,
    Viridis    = 1,
    Ocean      = 2,
    Plasma     = 3,
    Monochrome = 4,
    CPK        = 5,
    Custom     = 6
};

enum class AtomicTotalDensityQuality : int
{
    Low    = 0,
    Medium = 1,
    High   = 2,
    Ultra  = 3
};

enum class AtomicDensitySectionPlane : int
{
    XY = 0,
    XZ = 1,
    YZ = 2
};

// ============================================================
// ISOSURFACE
// ============================================================

struct AtomicDensityIsosurfaceSettings
{
    float threshold = 0.20f;

    float opacity = 0.65f;

    bool lighting = true;
};

// ============================================================
// MULTILAYER
// ============================================================

struct AtomicDensityMultilayerSettings
{
    float minimumThreshold = 0.05f;

    float maximumThreshold = 0.80f;

    float opacity = 0.35f;

    int layers = 5;

    bool lighting = true;
};

// ============================================================
// VOLUMETRIC
// ============================================================

struct AtomicDensityVolumetricSettings
{
    float opacity = 0.65f;

    float contrast = 1.0f;

    float brightness = 1.0f;

    float absorption = 4.0f;

    bool logarithmic = true;
};

// ============================================================
// CROSS SECTION
// ============================================================

struct AtomicDensityCrossSectionSettings
{
    AtomicDensitySectionPlane plane =
        AtomicDensitySectionPlane::XY;

    float position = 0.0f;

    float opacity = 0.85f;

    float contrast = 1.0f;

    bool logarithmic = true;

    bool showContours = true;

    int contourCount = 8;
};

// ============================================================
// MAIN SETTINGS
// ============================================================

struct AtomicTotalDensitySettings
{
    AtomicTotalDensitySkin skin =
        AtomicTotalDensitySkin::Isosurface;

    AtomicTotalDensityPalette palette =
        AtomicTotalDensityPalette::Ocean;

    AtomicTotalDensityQuality quality =
        AtomicTotalDensityQuality::High;

    glm::vec3 color{
        0.35f,
        0.70f,
        0.90f
    };

    AtomicDensityIsosurfaceSettings isosurface;

    AtomicDensityMultilayerSettings multilayer;

    AtomicDensityVolumetricSettings volumetric;

    AtomicDensityCrossSectionSettings crossSection;

    static int getResolution(
        AtomicTotalDensityQuality quality
    ) noexcept
    {
        switch (quality)
        {
            case AtomicTotalDensityQuality::Low:
                return 48;

            case AtomicTotalDensityQuality::Medium:
                return 64;

            case AtomicTotalDensityQuality::High:
                return 96;

            case AtomicTotalDensityQuality::Ultra:
                return 128;
        }

        return 96;
    }

    static int getRaySamples(
        AtomicTotalDensityQuality quality
    ) noexcept
    {
        switch (quality)
        {
            case AtomicTotalDensityQuality::Low:
                return 96;

            case AtomicTotalDensityQuality::Medium:
                return 160;

            case AtomicTotalDensityQuality::High:
                return 256;

            case AtomicTotalDensityQuality::Ultra:
                return 384;
        }

        return 256;
    }

    void resetCurrentSkin() noexcept
    {
        switch (skin)
        {
            case AtomicTotalDensitySkin::Isosurface:
                isosurface =
                    AtomicDensityIsosurfaceSettings{};
                break;

            case AtomicTotalDensitySkin::Multilayer:
                multilayer =
                    AtomicDensityMultilayerSettings{};
                break;

            case AtomicTotalDensitySkin::Volumetric:
                volumetric =
                    AtomicDensityVolumetricSettings{};
                break;

            case AtomicTotalDensitySkin::CrossSection:
                crossSection =
                    AtomicDensityCrossSectionSettings{};
                break;
        }
    }

    void reset() noexcept
    {
        *this = AtomicTotalDensitySettings{};
    }
};