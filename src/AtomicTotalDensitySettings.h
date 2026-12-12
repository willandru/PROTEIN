#pragma once

#include <glm/glm.hpp>

enum class AtomicTotalDensitySkin : int
{
    Isosurface = 0,
    Multilayer = 1,
    CrossSection = 2
};

enum class AtomicTotalDensityPalette : int
{
    Thermal = 0,
    Viridis = 1,
    Ocean = 2,
    Plasma = 3,
    Monochrome = 4,
    CPK = 5,
    Custom = 6
};

enum class AtomicTotalDensityQuality : int
{
    Low = 0,
    Medium = 1,
    High = 2,
    Ultra = 3
};

enum class AtomicDensitySectionPlane : int
{
    XY = 0,
    XZ = 1,
    YZ = 2
};

struct AtomicDensityIsosurfaceSettings
{
    float threshold = 0.001f;
    float opacity = 0.65f;

    bool lighting = true;
};

struct AtomicDensityMultilayerSettings
{
    float minimumThreshold = 0.001f;
    float maximumThreshold = 0.20f;
    float opacity = 0.25f;

    int layers = 4;

    bool lighting = true;
};

struct AtomicDensityCrossSectionSettings
{
    AtomicDensitySectionPlane plane =
        AtomicDensitySectionPlane::XY;

    float position = 0.0f;
    float opacity = 0.85f;
    float contrast = 1.0f;

    bool logarithmic = true;
    bool showContours = false;

    int contourCount = 8;
};

struct AtomicTotalDensitySettings
{
    static constexpr int FIELD_RESOLUTION = 96;
    static constexpr int RAY_SAMPLES = 96;

    static constexpr float REFERENCE_THRESHOLD =
        0.001f;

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
    AtomicDensityCrossSectionSettings crossSection;

    static constexpr int getResolution(
        AtomicTotalDensityQuality
    ) noexcept
    {
        return FIELD_RESOLUTION;
    }

    static constexpr int getRaySamples(
        AtomicTotalDensityQuality
    ) noexcept
    {
        return RAY_SAMPLES;
    }

    void resetCurrentSkin() noexcept
    {
        switch (skin)
        {
            case AtomicTotalDensitySkin::Isosurface:

                isosurface = {};
                break;

            case AtomicTotalDensitySkin::Multilayer:

                multilayer = {};
                break;

            case AtomicTotalDensitySkin::CrossSection:

                crossSection = {};
                break;
        }
    }

    void reset() noexcept
    {
        *this = AtomicTotalDensitySettings{};
    }
};