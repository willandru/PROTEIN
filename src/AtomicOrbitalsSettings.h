#pragma once

#include <glm/glm.hpp>

#include <array>
#include <vector>
#include <algorithm>
#include <cmath>

// ============================================================
// ORBITAL SKINS
// ============================================================

enum class AtomicOrbitalsSkin : int
{
    Surface   = 0,
    Outline   = 1,
    Wireframe = 2
};

// ============================================================
// COLOR MODES
// ============================================================

enum class AtomicOrbitalsColorMode : int
{
    Phase    = 0,
    Shell    = 1,
    Subshell = 2,
    CPK      = 3,
    Custom   = 4
};

// ============================================================
// ORBITAL IDENTITY
// ============================================================

struct AtomicOrbitalIdentity
{
    int n = 0;
    int l = 0;
    int index = 0;

    bool operator==(
        const AtomicOrbitalIdentity& other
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

struct AtomicOrbitalsVisibility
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

    std::vector<AtomicOrbitalIdentity> hiddenOrbitals;

    bool showOccupied = true;
    bool showVacant = false;

    bool isShellVisible(int n) const noexcept
    {
        if (n < 1 || n > MAX_LEVELS)
            return false;

        return shells[
            static_cast<std::size_t>(n - 1)
        ];
    }

    bool isSubshellVisible(int l) const noexcept
    {
        if (l < 0 || l >= MAX_LEVELS)
            return false;

        return subshells[
            static_cast<std::size_t>(l)
        ];
    }

    bool isOrbitalVisible(
        int n,
        int l,
        int index
    ) const noexcept
    {
        const AtomicOrbitalIdentity identity{
            n, l, index
        };

        return std::find(
            hiddenOrbitals.begin(),
            hiddenOrbitals.end(),
            identity
        ) == hiddenOrbitals.end();
    }

    bool accepts(
        int n,
        int l,
        int index,
        int electrons
    ) const noexcept
    {
        if (
            n < 1 ||
            l < 0 ||
            l >= n ||
            electrons < 0 ||
            electrons > 2
        )
        {
            return false;
        }

        if (!isShellVisible(n))
            return false;

        if (!isSubshellVisible(l))
            return false;

        if (!isOrbitalVisible(n, l, index))
            return false;

        if (electrons == 0)
            return showVacant;

        return showOccupied;
    }

    void setShellVisible(
        int n,
        bool visible
    ) noexcept
    {
        if (n >= 1 && n <= MAX_LEVELS)
        {
            shells[
                static_cast<std::size_t>(n - 1)
            ] = visible;
        }
    }

    void setSubshellVisible(
        int l,
        bool visible
    ) noexcept
    {
        if (l >= 0 && l < MAX_LEVELS)
        {
            subshells[
                static_cast<std::size_t>(l)
            ] = visible;
        }
    }

    void setOrbitalVisible(
        int n,
        int l,
        int index,
        bool visible
    )
    {
        const AtomicOrbitalIdentity identity{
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

        showOccupied = true;
        showVacant = true;
    }

    void hideAll() noexcept
    {
        shells.fill(false);
        subshells.fill(false);

        hiddenOrbitals.clear();
    }

    void reset() noexcept
    {
        shells.fill(true);
        subshells.fill(true);

        hiddenOrbitals.clear();

        showOccupied = true;
        showVacant = false;
    }
};

// ============================================================
// ORBITAL COLOR PALETTE
// ============================================================

struct AtomicOrbitalsPalette
{
    glm::vec3 positivePhase{
        0.18f, 0.42f, 0.95f
    };

    glm::vec3 negativePhase{
        0.95f, 0.22f, 0.20f
    };

    glm::vec3 neutralPhase{
        0.55f, 0.60f, 0.68f
    };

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
// ATOMIC ORBITALS SETTINGS
// ============================================================

struct AtomicOrbitalsSettings
{
    AtomicOrbitalsSkin skin =
        AtomicOrbitalsSkin::Surface;

    AtomicOrbitalsColorMode colorMode =
        AtomicOrbitalsColorMode::Phase;

    AtomicOrbitalsVisibility visibility;

    AtomicOrbitalsPalette palette;

    glm::vec3 color{
        0.35f, 0.65f, 0.95f
    };

    float opacity = 0.35f;

    float vacantOpacity = 0.10f;

    float lineWidth = 1.5f;

    bool lighting = true;

    void reset()
    {
        *this = AtomicOrbitalsSettings{};
    }
};