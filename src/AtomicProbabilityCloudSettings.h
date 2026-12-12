#pragma once

#include <glm/glm.hpp>

#include <array>
#include <vector>
#include <algorithm>

// ============================================================
// PROBABILITY CLOUD SKINS
// ============================================================

enum class AtomicProbabilityCloudSkin : int
{
    Quantum = 0,
    Nebula  = 1,
    Energy  = 2
};

// ============================================================
// COLOR MODES
// ============================================================

enum class AtomicProbabilityCloudColorMode : int
{
    Orbital  = 0,
    Shell    = 1,
    Subshell = 2,
    CPK      = 3,
    Custom   = 4
};

// ============================================================
// DENSITY COLOR PALETTES
// ============================================================

enum class AtomicProbabilityCloudPalette : int
{
    Thermal = 0,
    Plasma  = 1,
    Viridis = 2,
    Ocean   = 3
};

// ============================================================
// ORBITAL IDENTITY
// ============================================================

struct AtomicCloudOrbitalIdentity
{
    int n = 0;
    int l = 0;
    int index = 0;

    bool operator==(
        const AtomicCloudOrbitalIdentity& other
    ) const noexcept
    {
        return
            n == other.n &&
            l == other.l &&
            index == other.index;
    }
};

// ============================================================
// ELECTRONIC VISIBILITY
// ============================================================

struct AtomicProbabilityCloudVisibility
{
    static constexpr int MAX_LEVELS = 7;

    std::array<bool, MAX_LEVELS> shells{
        true, true, true, true,
        true, true, true
    };

    std::array<bool, MAX_LEVELS> subshells{
        true, true, true, true,
        true, true, true
    };

    std::vector<AtomicCloudOrbitalIdentity>
        hiddenOrbitals;

    bool accepts(
        int n,
        int l,
        int index,
        int electrons
    ) const noexcept
    {
        if (
            n < 1 ||
            n > MAX_LEVELS ||
            l < 0 ||
            l >= n ||
            electrons < 1 ||
            electrons > 2
        )
        {
            return false;
        }

        if (!shells[n - 1])
            return false;

        if (!subshells[l])
            return false;

        const AtomicCloudOrbitalIdentity identity{
            n, l, index
        };

        return std::find(
            hiddenOrbitals.begin(),
            hiddenOrbitals.end(),
            identity
        ) == hiddenOrbitals.end();
    }

    void setShellVisible(
        int n,
        bool visible
    ) noexcept
    {
        if (n >= 1 && n <= MAX_LEVELS)
            shells[n - 1] = visible;
    }

    void setSubshellVisible(
        int l,
        bool visible
    ) noexcept
    {
        if (l >= 0 && l < MAX_LEVELS)
            subshells[l] = visible;
    }

    void setOrbitalVisible(
        int n,
        int l,
        int index,
        bool visible
    )
    {
        const AtomicCloudOrbitalIdentity identity{
            n, l, index
        };

        const auto iterator = std::find(
            hiddenOrbitals.begin(),
            hiddenOrbitals.end(),
            identity
        );

        if (visible)
        {
            if (iterator != hiddenOrbitals.end())
                hiddenOrbitals.erase(iterator);
        }
        else
        {
            if (iterator == hiddenOrbitals.end())
                hiddenOrbitals.push_back(identity);
        }
    }

    void showAll() noexcept
    {
        shells.fill(true);
        subshells.fill(true);
        hiddenOrbitals.clear();
    }

    void hideAll() noexcept
    {
        shells.fill(false);
        subshells.fill(false);
        hiddenOrbitals.clear();
    }

    void reset() noexcept
    {
        showAll();
    }
};

// ============================================================
// GRAPHICAL COLOR PALETTE
// ============================================================

struct AtomicProbabilityCloudColors
{
    std::array<glm::vec3, 7> shellColors{{
        {0.90f, 0.68f, 0.35f},
        {0.28f, 0.80f, 0.62f},
        {0.32f, 0.55f, 0.90f},
        {0.68f, 0.42f, 0.90f},
        {0.90f, 0.42f, 0.58f},
        {0.30f, 0.80f, 0.85f},
        {0.78f, 0.84f, 0.48f}
    }};

    std::array<glm::vec3, 7> subshellColors{{
        {0.90f, 0.65f, 0.35f},
        {0.32f, 0.55f, 0.95f},
        {0.28f, 0.80f, 0.62f},
        {0.68f, 0.42f, 0.90f},
        {0.90f, 0.42f, 0.58f},
        {0.30f, 0.80f, 0.85f},
        {0.78f, 0.84f, 0.48f}
    }};
};

// ============================================================
// SKIN-SPECIFIC SETTINGS
// ============================================================

struct AtomicQuantumSettings
{
    float pointSize = 2.0f;

    float opacity = 0.25f;

    float brightness = 1.0f;

    float contrast = 1.0f;
};

struct AtomicNebulaSettings
{
    float pointSize = 3.0f;

    float opacity = 0.10f;

    float brightness = 1.20f;

    float glow = 0.65f;

    float haloSize = 3.0f;

    float contrast = 1.0f;
};

struct AtomicEnergySettings
{
    float pointSize = 2.5f;

    float opacity = 0.35f;

    float brightness = 1.0f;

    float contrast = 1.0f;

    bool logarithmic = true;

    AtomicProbabilityCloudPalette palette =
        AtomicProbabilityCloudPalette::Thermal;
};

// ============================================================
// PROBABILITY CLOUD SETTINGS
// ============================================================

struct AtomicProbabilityCloudSettings
{
    AtomicProbabilityCloudSkin skin =
        AtomicProbabilityCloudSkin::Quantum;

    AtomicProbabilityCloudColorMode colorMode =
        AtomicProbabilityCloudColorMode::Orbital;

    AtomicProbabilityCloudVisibility visibility;

    AtomicProbabilityCloudColors colors;

    glm::vec3 color{
        0.45f, 0.70f, 1.0f
    };

    // Fraction of stored samples to render.
    // Does not change their coordinates.

    float sampleFraction = 1.0f;

    AtomicQuantumSettings quantum;

    AtomicNebulaSettings nebula;

    AtomicEnergySettings energy;

    void resetCurrentSkin() noexcept
    {
        switch (skin)
        {
            case AtomicProbabilityCloudSkin::Quantum:
                quantum = AtomicQuantumSettings{};
                break;

            case AtomicProbabilityCloudSkin::Nebula:
                nebula = AtomicNebulaSettings{};
                break;

            case AtomicProbabilityCloudSkin::Energy:
                energy = AtomicEnergySettings{};
                break;
        }
    }

    void reset()
    {
        *this = AtomicProbabilityCloudSettings{};
    }
};