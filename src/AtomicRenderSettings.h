#pragma once

#include "AtomicSphereSettings.h"
#include "AtomicOrbitalsSettings.h"
#include "AtomicProbabilityCloudSettings.h"
#include "AtomicTotalDensitySettings.h"
#include "AtomicNucleusSettings.h"

#include <glm/glm.hpp>

// ============================================================
// ATOMIC REPRESENTATION MODE
// ============================================================

enum class AtomicRenderMode : int
{
    AtomicSphere     = 1,
    AtomicOrbitals   = 2,
    ProbabilityCloud = 3,
    TotalDensity     = 4
};

// ============================================================
// ATOMIC SELECTION SETTINGS
// ============================================================

struct AtomicSelectionSettings
{
    bool visible = true;

    glm::vec3 color{
        1.00f,
        0.80f,
        0.20f
    };

    float opacity = 0.85f;

    float lineWidth = 2.0f;

    float radius = 0.10f;

    void reset() noexcept
    {
        *this = AtomicSelectionSettings{};
    }
};

// ============================================================
// GLOBAL ATOMIC RENDER SETTINGS
// ============================================================

struct AtomicRenderSettings
{
    // Active electronic representation.

    AtomicRenderMode mode =
        AtomicRenderMode::AtomicSphere;

    // Independent electronic configurations.

    AtomicSphereSettings sphere;

    AtomicOrbitalsSettings orbitals;

    AtomicProbabilityCloudSettings probabilityCloud;

    AtomicTotalDensitySettings totalDensity;

    // Independent nuclear configuration.

    AtomicNucleusSettings nucleus;

    // Selection indicator configuration.

    AtomicSelectionSettings selection;

    // ========================================================
    // MODE VALIDATION
    // ========================================================

    static constexpr bool isValidMode(
        AtomicRenderMode value
    ) noexcept
    {
        switch (value)
        {
            case AtomicRenderMode::AtomicSphere:
            case AtomicRenderMode::AtomicOrbitals:
            case AtomicRenderMode::ProbabilityCloud:
            case AtomicRenderMode::TotalDensity:
                return true;
        }

        return false;
    }

    // ========================================================
    // MODE MANAGEMENT
    // ========================================================

    void setMode(
        AtomicRenderMode value
    ) noexcept
    {
        if (isValidMode(value))
            mode = value;
    }

    // ========================================================
    // RESET ACTIVE ELECTRONIC REPRESENTATION
    // ========================================================

    void resetCurrentMode()
    {
        switch (mode)
        {
            case AtomicRenderMode::AtomicSphere:
                sphere = AtomicSphereSettings{};
                break;

            case AtomicRenderMode::AtomicOrbitals:
                orbitals = AtomicOrbitalsSettings{};
                break;

            case AtomicRenderMode::ProbabilityCloud:
                probabilityCloud =
                    AtomicProbabilityCloudSettings{};
                break;

            case AtomicRenderMode::TotalDensity:
                totalDensity =
                    AtomicTotalDensitySettings{};
                break;
        }
    }

    // ========================================================
    // RESET COMPLEMENTARY COMPONENTS
    // ========================================================

    void resetNucleus() noexcept
    {
        nucleus.reset();
    }

    void resetSelection() noexcept
    {
        selection.reset();
    }

    // ========================================================
    // GLOBAL RESET
    // ========================================================

    void reset()
    {
        *this = AtomicRenderSettings{};
    }
};