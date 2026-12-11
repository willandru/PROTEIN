#pragma once

#include "AtomicGeometry.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace AtomicNotation
{
    inline constexpr std::string_view orbitalTypes =
        "spdfghiklmnoqrtuvwxyz";

    inline int angularQuantumNumber(char type) noexcept
    {
        const auto position = orbitalTypes.find(type);

        return position == std::string_view::npos
            ? -1
            : static_cast<int>(position);
    }

    inline bool validAngularQuantumNumber(int l) noexcept
    {
        return l >= 0 &&
               static_cast<std::size_t>(l) < orbitalTypes.size();
    }

    inline std::string subshellLabel(int n, int l)
    {
        if (n <= 0 || l >= n || !validAngularQuantumNumber(l))
            return {};

        return std::to_string(n) +
               orbitalTypes[static_cast<std::size_t>(l)];
    }
}

struct AtomicRadii
{
    double mean = 0.0;
    double rms = 0.0;
    double r90 = 0.0;
    double r95 = 0.0;
    double r99 = 0.0;
};

struct AtomicOrbital
{
    int n = 0;
    int l = 0;
    int index = 0;

    std::string type;
    int electrons = 0;

    double scale = 1.0;
    AtomicRotation rotation = AtomicIdentityRotation;
    AtomicRadii radii;

    int surface_id = 0;
    int cloud_id = 0;
    int markers_id = 0;

    bool validQuantumNumbers() const noexcept
    {
        return n > 0 &&
               l < n &&
               AtomicNotation::validAngularQuantumNumber(l) &&
               index >= 0 &&
               index < 2 * l + 1;
    }

    bool isOccupied() const noexcept
    {
        return electrons > 0;
    }

    bool isEmpty() const noexcept
    {
        return electrons == 0;
    }

    bool isPaired() const noexcept
    {
        return electrons == 2;
    }

    bool isUnpaired() const noexcept
    {
        return electrons == 1;
    }

    int vacancyCount() const noexcept
    {
        return 2 - electrons;
    }
};

struct AtomicSubshell
{
    int n = 0;
    int l = 0;

    std::string type;
    int electrons = 0;

    AtomicRadii radii;
    std::vector<std::size_t> orbital_indices;

    bool validQuantumNumbers() const noexcept
    {
        return n > 0 &&
               l < n &&
               AtomicNotation::validAngularQuantumNumber(l);
    }

    int orbitalCount() const noexcept
    {
        return static_cast<int>(orbital_indices.size());
    }

    int capacity() const noexcept
    {
        return 2 * orbitalCount();
    }

    int vacancyCount() const noexcept
    {
        return capacity() - electrons;
    }

    std::string label() const
    {
        return type;
    }
};

struct AtomicShell
{
    int n = 0;
    int electrons = 0;

    AtomicRadii radii;
    std::vector<std::size_t> subshell_indices;

    int subshellCount() const noexcept
    {
        return static_cast<int>(subshell_indices.size());
    }
};